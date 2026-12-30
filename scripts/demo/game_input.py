"""Sends input to Fallout 3 through Steam's virtual gamepad and the controller's mouse.

Every write first checks that the game has focus, so a take can't type into another window.
"""
import subprocess
import threading
import time

import evdev
from evdev import ecodes

GAME_WINDOW = "steam_app_22370"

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


def window_class(window_id):
    command = ["xprop", "-id", window_id, "WM_CLASS"]
    output = subprocess.run(command, capture_output=True, text=True).stdout
    names = output.split('"')[1::2]  # WM_CLASS(STRING) = "instance", "class"
    return names[-1] if names else None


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
        # Prints a line now and each time another window becomes active. The game is an X11
        # window; while a Wayland window is active, X11 reports one that isn't the game.
        self.active_window = subprocess.Popen(
            ["xprop", "-spy", "-root", "_NET_ACTIVE_WINDOW"], stdout=subprocess.PIPE, text=True)
        threading.Thread(target=self._follow_focus, daemon=True).start()
        return self

    def __exit__(self, *_):
        self._release_all()
        self.active_window.terminate()

    def _follow_focus(self):
        for line in self.active_window.stdout:
            self.focused_window = None  # unknown until its class is read
            self.focused_window = window_class(line.split()[-1])
        self.focused_window = None  # xprop stopped, so nothing is known any more

    def wait_for_focus(self, timeout=30):
        if self.focused_window != GAME_WINDOW:
            print("Click on the game window to start.")
        deadline = time.monotonic() + timeout
        while self.focused_window != GAME_WINDOW:
            if time.monotonic() > deadline:
                raise LostFocus
            time.sleep(0.05)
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
            raise LostFocus

    def _release_all(self):
        for code, _ in AXES.values():
            self.gamepad.write(ecodes.EV_ABS, code, 0)
        self.gamepad.syn()
