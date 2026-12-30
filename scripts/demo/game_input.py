"""Sends input to Fallout 3 through Steam's virtual gamepad and the controller's mouse.

Every write first checks that the game has focus, so a take can't type into another window.
"""
import subprocess
import threading
import time
from pathlib import Path

import evdev
from evdev import ecodes

GAME_WINDOW = "steam_app_22370"
KWIN_SCRIPTS = Path(__file__).resolve().parent

# Our name for each axis: its evdev code and its value when fully pushed.
AXES = {
    "lx": (ecodes.ABS_X, 32767),
    "ly": (ecodes.ABS_Y, 32767),
    "rx": (ecodes.ABS_RX, 32767),
    "ry": (ecodes.ABS_RY, 32767),
    "lt": (ecodes.ABS_Z, 255),
    "rt": (ecodes.ABS_RZ, 255),
}


class LostFocus(Exception):
    """The game is not the focused window."""


def kwin(path, *args):
    command = ["qdbus6", "org.kde.KWin", path, *args]
    return subprocess.run(command, capture_output=True, text=True).stdout.strip()


def unload_kwin_script(name):
    kwin("/Scripting", "org.kde.kwin.Scripting.unloadScript", name)


def run_kwin_script(name):
    unload_kwin_script(name)
    script = str(KWIN_SCRIPTS / f"{name}.js")
    number = kwin("/Scripting", "org.kde.kwin.Scripting.loadScript", script, name)
    kwin(f"/Scripting/Script{number}", "org.kde.kwin.Script.run")


def find_device(name, event_type):
    for path in evdev.list_devices():
        device = evdev.InputDevice(path)
        if name in device.name and event_type in device.capabilities():
            return device
    raise SystemExit(f"No input device named '{name}'. Is the controller switched on?")


class GameInput:
    """Use as a context manager: leaving it releases every stick and trigger."""

    def __init__(self):
        self.focused_window = None
        self.gamepad = find_device("X-Box 360 pad", ecodes.EV_ABS)
        self.mouse = find_device("Steam Controller Puck", ecodes.EV_REL)

    def __enter__(self):
        self.journal = subprocess.Popen(
            ["journalctl", "--user", "--follow", "--lines=0", "--output=cat"],
            stdout=subprocess.PIPE, text=True)
        threading.Thread(target=self._follow_focus, daemon=True).start()
        time.sleep(0.4)  # let journalctl start before the script reports
        run_kwin_script("report_focus")
        return self

    def __exit__(self, *_):
        self._release_all()
        unload_kwin_script("report_focus")
        self.journal.terminate()

    def _follow_focus(self):
        for line in self.journal.stdout:
            if "FO3FOCUS|" in line:
                self.focused_window = line.strip().split("|")[-1]

    def focus_game(self, timeout=5):
        run_kwin_script("focus_game")
        deadline = time.monotonic() + timeout
        while self.focused_window != GAME_WINDOW:
            if time.monotonic() > deadline:
                raise LostFocus(self.focused_window)
            time.sleep(0.05)
        unload_kwin_script("focus_game")
        time.sleep(2)  # let the game settle after the switch

    def set_axes(self, **positions):
        """Moves sticks and triggers, for example set_axes(lx=-1, rt=0.5)."""
        self._check_focus()
        for name, position in positions.items():
            code, full = AXES[name]
            self.gamepad.write(ecodes.EV_ABS, code, round(position * full))
        self.gamepad.syn()

    def move_mouse(self, dx, dy):
        if dx == 0 and dy == 0:
            return
        self._check_focus()
        self.mouse.write(ecodes.EV_REL, ecodes.REL_X, dx)
        self.mouse.write(ecodes.EV_REL, ecodes.REL_Y, dy)
        self.mouse.syn()

    def _check_focus(self):
        if self.focused_window != GAME_WINDOW:
            raise LostFocus(self.focused_window)

    def _release_all(self):
        for code, _ in AXES.values():
            self.gamepad.write(ecodes.EV_ABS, code, 0)
        self.gamepad.syn()
