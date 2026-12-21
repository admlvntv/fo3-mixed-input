# Learning path: how the plugin was worked out

A guided tour of the reverse engineering, for someone who did not do it. You
re-derive each finding in Ghidra yourself, then check your answer against the
notes. Every address here comes from `addresses.md`; the entry name in quotes
says where its evidence is.

Each step has a question, a place to look, and a hidden answer. Try the step
before you open the answer.

## What you are working toward

Fallout 3 reads the right stick or the mouse for the camera, never both. The
plugin patches one instruction where the two paths meet, so both work at once.
To follow that you need four things, which the steps below build in order:

1. How the game talks to the input hardware (steps 1 to 4).
2. How the game decides it is in gamepad mode (step 5).
3. Where the camera code picks stick or mouse, and where the paths meet
   (steps 6 and 7).
4. How the plugin takes over that spot safely (steps 8 and 9).

Step 10 is a final exercise: find the hook site from nothing but a setting name.

## Step 0: set Ghidra up so it matches the notes

1. Check the file: `sha256sum Fallout3.exe` must give the hash at the top of
   `addresses.md`. Addresses are only valid for that exact file.
2. New project, import the exe. Format PE, language `x86:LE:32:default`, compiler
   `Visual Studio`.
3. In the import dialog's options, leave the image base at `0x00400000`. The exe has
   no ASLR, so addresses in the notes are the same in Ghidra and in the running
   game.
4. Open it and run auto-analysis with the defaults. Expect a few minutes.
5. `G` jumps to an address. Use it for every address below.

Three things that will confuse you if nobody tells you:

- **The notes come from a linear disassembly (`objdump`), not from Ghidra.**
  Ghidra's decompiler is a second opinion. When the two seem to disagree, trust the
  Listing (the assembly), and use the decompiler to get the overall shape.
- **Ghidra may not have made a function where the notes say there is one.** Put
  the cursor on the first instruction and press `F` (create function). `D`
  disassembles bytes Ghidra left as data.
- **This exe starts with a loader stub** (an extra `.code q` section whose only
  job is to load FOSE, then jump to the real entry point). Ignore it. It is
  described at the top of `addresses.md`.

Habits that pay off quickly: `L` renames a label, `;` adds a comment, `Ctrl+Shift+F`
shows references to the thing under the cursor, and the Symbol Tree lists imports by
name. Rename as you learn, so the next screen is readable.

---

## Part 1: how the game reaches the input hardware

### Step 1: DirectInput, the one import with a name

**Question.** The game uses DirectInput for keyboard and mouse. Find where it
starts it up. How many places call `DirectInput8Create`, and which function is the
caller in?

**Look.** Symbol Tree, Imports, `DINPUT8.dll`, `DirectInput8Create`. Then
references to it, and references to the thunk you land on.

<details><summary>Answer</summary>

One import slot at `0x00D9B02C`, used only by a one-line thunk at `0x00C21CB0`
(`jmp [0x00D9B02C]`). The thunk has a single caller, `0x00BE9EDA`, inside the
function that starts at `0x00BE9E80`. See "DirectInput8Create IAT slot",
"DirectInput8Create thunk" and "DirectInput8Create call site".

A thunk is a function that only jumps somewhere else. Imports always go through
one, so when you "find references to" an import you first land on its thunk.

</details>

**Check yourself.** Just before the call the code pushes five arguments. Match
them to the `DirectInput8Create` declaration (the notes quote the order). One of
them is the address `0x00EB9A44`. What is stored there?

<details><summary>Answer</summary>

16 bytes that spell the GUID of `IID_IDirectInput8A`. The game is asking for the
ANSI version of the DirectInput 8 interface. That is the first time you see a
pattern the whole project uses: **data you cannot name yet can often be
identified by comparing it to a public header.**

</details>

### Step 2: XInput, the gamepad side

**Question.** Games read an Xbox-style pad with `XInputGetState`. Find it. It is
imported by ordinal rather than by name. How do you know ordinal 2 is
`XInputGetState`? How many places call it, and which one is the main per-frame
poll?

**Look.** Imports, `XINPUT1_3.dll`. Follow references as in step 1.

<details><summary>Answer</summary>

Ordinal 2 is `XInputGetState` and 3 is `XInputSetState`, read from the export table
of Wine's `xinput1_3.dll` (the game runs under Proton). `XInputGetState` goes
through the thunk at `0x007F3746` and has five call sites. The one in the input
poll is `0x00BE9007`; two others set the "pad connected" byte (step 5). See "XInput
imports" and "XInputGetState callers".

</details>

### Step 3: the input object

**Question.** Both calls above sit in functions with a `this` pointer. Somewhere
there is a global pointer to one big object that holds every input device. Find
it, find the function that creates it, and find how big it is.

**Look.** Start from the constructor you reached in step 1 (`0x00BE9E80`) and
press `Ctrl+Shift+F` on it. The creator calls it right after an allocation.

<details><summary>Answer</summary>

The global is `g_OSInputGlobals` at `0x011795C4`. The creator at `0x006E4F40` frees
any old object, allocates `0x1C04` bytes, runs the constructor, and stores the
pointer. The size is the argument to the allocator, which is the way to get a
struct's size out of a binary. See "g_OSInputGlobals" and "OSInputGlobals
constructor".

</details>

**Exercise.** In Ghidra's Data Type Manager, create a struct `OSInputGlobals`
of size `0x1C04`. As you work through steps 3 and 4, add the fields that the
notes give ("OSInputGlobals device fields", "OSInputGlobals mouse state"), then
apply it as the type of `this` in the constructor and the poll. The decompiler output will
change from `*(int *)(this + 0x30)` to names, which is why people do this.

### Step 4: the poll, and a surprise

**Question.** Read the function at `0x00BE8FD0`. In what order does it read the
devices? Then the real question: does it skip the mouse when the game is in
gamepad mode?

**Look.** Listing view, from `0x00BE8FD0`. Spot `GetDeviceState` calls through a
vtable (`call edx`, `call eax`), and notice the sizes pushed before them: `0x100`
is a keyboard's 256 bytes, `0x14` is a `DIMOUSESTATE2`.

<details><summary>Answer</summary>

Order: XInput pad 0, each DirectInput joystick, the keyboard, the mouse. It does
**not** skip the mouse: the mouse branch only tests that the device exists. So the
game reads the mouse every frame in every mode, and the code that *ignores* it
in gamepad mode is somewhere else. That is the finding the whole plugin depends
on: the mouse data is already there in memory.

The mouse state lives at `OSInputGlobals + 0x1B24` (`lX`; `lY` is at `+0x1B28`).
They are *deltas* since the last frame, not positions: the data format uses
`DIDF_RELAXIS`, and a runtime log line shows small per-frame values like
`(-2, 3)`. See "OSInputGlobals poll" and "OSInputGlobals mouse state".

</details>

---

## Part 2: how the game picks a control mode

### Step 5: IsGamepadMode

**Question.** The game must have one place that answers "is a pad in use?". It is
a very small function called from many places. Find it from the poll's data.

**Look.** Two of the `XInputGetState` callers from step 2 (`0x00627691` and
`0x00629B2C`) set the pad-connected byte. Follow that byte to a function that
tests it.

<details><summary>Answer</summary>

`0x00477B00`, `bool __cdecl IsGamepadMode()`. It returns true when the
pad-connected byte (`0x01075B28`) is non-zero and the controller-off byte
(`0x01075CAC`) is zero. Eight instructions. It has 48 callers, which is why the
plugin does *not* patch it: that would switch menus to keyboard and mouse too.
The plugin calls it, and patches one of its callers instead. See "IsGamepadMode",
"Pad connected byte" and "360 Controller option".

</details>

---

## Part 3: the camera look code

### Step 6: find the switch between stick and mouse

**Question.** Among the 48 callers of `IsGamepadMode`, one picks the camera's
input source. It reads the right stick in one branch and `GetMouseAxis` in the
other. Find it.

**Look.** Candidates are the callers with calls to `0x00BE8170` (the mouse axis
getter, which takes 1, 2 or 3) close by. `0x0077BFE8` is the answer; open it and
read it in Listing.

<details><summary>Answer</summary>

The function at `0x0077B3A0` is the player look handler. It switches on the VATS
mode (the dword `0x0108D0A0`); case 0, no VATS, is the look code for first and
third person. At `0x0077BFE8` it calls `IsGamepadMode`, and then:

- gamepad: the stick via `0x00BE7EE0` (axis 9 is `sThumbRX`, axis 10 is
  `sThumbRY`), scaled by the `Xenon...LookSpeed` and `...LookAccel` settings;
- otherwise: `GetMouseAxis` 1, 2, 3 at `0x0077C24D`, `0x0077C25C`, `0x0077C269`.

The stick axes work because the stick getter reads `0x011795AC` and `0x011795AE`,
and `0x011795A0` is the `XINPUT_STATE`: `+0xC` and `+0xE` are
`Gamepad.sThumbRX` and `sThumbRY` in `Xinput.h`. See "Look input source switch".

</details>

**Check yourself.** The notes say the check `je 0x77c24b` skips the stick code and
goes to the mouse code. Which instruction would you change to make the game *always* use
the mouse? Why would that be a bad idea? (Hint: see the last paragraph of
"IsGamepadMode".)

### Step 7: where the two paths meet

**Question.** After the switch the code does `X * fMouseSensitivity` and calls
the rotate functions. Before that, both branches arrive at one instruction.
Find it. Why is that instruction a good place to add the mouse?

**Look.** Follow the end of the mouse branch (`0x0077C24B`-`0x0077C272`) and the
end of the stick branch. Look at what jumps to `0x0077C276`.

<details><summary>Answer</summary>

`0x0077C276`: `cmp byte ptr [0x107bcd0], 0`, the `bInvertYValues` check, 7
bytes, followed by `je` at `0x0077C27D`. It is good because:

- every path arrives there (three jumps from the stick code, a jump to `0x0077C272` that falls through, and the mouse path falling through);
- the stick's X and Y are already worked out, as are the mouse's. In gamepad mode the
  mouse's are just ignored;
- X is in both `edi` and `[esp+0x18]`, Y in both `esi` and `[esp+0x14]`. The code
  after the site uses *both* copies (registers to decide whether to turn, the stack
  slot for the amount), so the hook has to write both;
- it is one instruction of 7 bytes, with nothing else jumping into the middle
  of it, so overwriting it breaks no other jump. That is the thing the notes
  check by grepping every jump target in `.text`.

After the site the game multiplies by `fMouseSensitivity` (at `0x0107BCE0`) and
calls `0x00765400` (turn left/right: heading) and `0x007654D0` (up/down: pitch).
That is why the plugin adds to the stick value and lets the game finish the
job: invert-Y and sensitivity apply to the sum for free. See "Look hook site"
and "Look rotation apply".

</details>

---

## Part 4: the plugin takes over

Now read the plugin. Keep `src/look_hook.cpp` open next to Ghidra.

### Step 8: the patch

**Question.** `InstallLookHook` overwrites 7 bytes at `0x0077C276`. What does it
write, and why does it check the bytes first?

**Look.** `src/look_hook.cpp`, `InstallLookHook`, and `kLookHookOriginal` in
`src/game.h`. In Ghidra, view the bytes at `0x0077C276`.

<details><summary>Answer</summary>

It writes `E9 <4-byte distance>` (a `jmp` to the plugin's stub) and two `90`
(`nop`) bytes, which make up the other 2 of the 7 bytes. The distance is counted from
the end of the 5-byte `jmp`. Before writing, it compares the 7 bytes to
`80 3D D0 BC 07 01 00` and refuses to patch if they differ, which is what protects a
user whose exe is a different build: the plugin logs why and the game is left as it
was. `VirtualProtect` makes the code writable for the moment of the write;
`FlushInstructionCache` makes the CPU see the change.

</details>

### Step 9: the stub

**Question.** `LookHookStub` is hand-written assembly. Read it line by line and
explain: what does it save, what does it call, and why is the replaced `cmp` last?

**Look.** `src/look_hook.cpp`, `LookHookStub` and `AddMouseToLook`.

<details><summary>Answer</summary>

- `pushad` saves the general registers. It pushes 8 registers, `0x20` bytes. The
  `[esp + ...]` offsets are the game's own stack slots plus what the stub has pushed
  so far, which is why they are written as sums.
- It pushes three arguments for `AddMouseToLook`: `ebp` (the look handler's
  `this`), then the addresses of Y and X in the game's stack slots. It calls it
  `__cdecl` and drops the 12 bytes of arguments after.
- `popad` restores the registers. Then it reloads `edi` and `esi` from the
  stack slots, so the registers get the changed X and Y too (step 7: both copies).
- The replaced `cmp` comes last because the `je` that follows the hook site
  tests the flags the `cmp` sets. `jmp` leaves flags alone, so the original
  instruction runs and then control returns to `0x0077C27D`.
- The function is `naked` so the compiler adds no code of its own, which would move
  `esp` before the stub has saved anything.

`AddMouseToLook` does nothing outside gamepad mode (the game already reads the
mouse there). Otherwise it reads the mouse deltas from `OSInputGlobals`, scales
them, carries the fractional rest to the next frame, and adds to X and Y. Why not
floating-point registers? See "Look hook floating-point state": the look code keeps
nothing in them at that spot.

</details>

---

## Part 5: finish on your own

### Step 10: find the hook site starting from a setting name

This is the exercise the notes' method makes possible. You know only that the
mouse sensitivity setting exists and is named `fMouseSensitivity`. Get from there to
`0x0077C276` without being told the address.

1. Search strings (`Search > For Strings`) for `fMouseSensitivity:Controls`.
2. Find the static initialiser that constructs that `Setting` (a `push <name
   string>` then `mov ecx, <setting object>`, then a constructor call). That
   gives you the setting object. The notes say its value is at object `+0x4`.
3. Find references to that value address. One of them is in the look handler.
4. From there, scroll up to the point where the stick and mouse paths meet.

<details><summary>Answer key</summary>

Name string `0x00E18C20` is pushed at `0x00CF8E5A`, and the setting object is
`0x0107BCDC`, so its value is at `0x0107BCE0`: the address in `src/game.h`
(`kMouseSensitivityValue`). The multiply by it is at `0x0077C4DB` (X) and
`0x0077C627` (Y) in the look handler. Scroll up in the Listing to `0x0077C276`.

The general method behind it, which the notes call out in "Camera look": static
initialisers tie a setting's *name* to its *address*, and settings are named
well, so a name search is the cheapest way into unfamiliar code.

</details>

---

## Where to go next

- **The zoom factor.** Why the plugin divides the mouse part by a zoom factor, and why
  seated is different: "Look turn scale", "Field of view settings", "SceneGraph
  current field of view", "Seated heading".
- **The things that were left alone on purpose.** "Hold-to-orbit look flags" and
  "Auto vanity mode".
- **How the findings were made.** `status.md` ("Tooling that worked") has the
  `objdump` and `pefile` commands. A linear disassembly you can `grep` is often faster
  than Ghidra for questions like "who jumps to this address?".
- **Making a finding of your own.** The rules in `CLAUDE.md` apply: nothing goes
  into `src/` without an entry in `addresses.md` that quotes its evidence, and
  values from the FOSE and xNVSE sources (`xnvse-input-headers.md`) are leads
  until the exe agrees.
