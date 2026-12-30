#!/usr/bin/env python3
"""Plays the scripted take in the running game and records the screen.

usage: take.py NAME
Writes NAME.mp4, NAME.mp4.ts (the first frame's clock) and NAME.json (the input log).
"""
import math
import os
import signal
import subprocess
import sys
import time
from typing import NamedTuple

from game_input import GameInput, LostFocus
from recording import DEMO_DIR, Sample, save_log, video_path

MONITOR = os.environ.get("DEMO_MONITOR", "DP-1")
DURATION = 12.6  # seconds
TICKS_PER_SECOND = 120


class Turn(NamedTuple):
    """A mouse movement in counts; 3142 counts are a full circle. Right and down are positive."""
    start: float
    end: float
    x: int
    y: int


# The take, in seconds from its start.
TURNS = [
    Turn(3.2, 3.9, 91, -12),  # to the yield sign
    Turn(4.7, 5.7, -300, 12),  # to the metal sign on the left
    Turn(6.5, 7.4, 151, -104),  # up to the transformer on the pole
    Turn(9.0, 10.0, 60, 40),  # while the right stick turns too
    Turn(10.3, 10.9, -30, 10),  # small correction before the last shots
]
AIMING = [(2.8, 8.3), (10.1, 12.0)]
FIRING = [(4.15, 4.5), (5.95, 6.3), (7.6, 8.0), (11.1, 11.6)]


def ease(progress):
    """Goes from 0 to 1 the way a hand moves: slow at both ends."""
    p = min(1, max(0, progress))
    return p ** 3 * (10 - 15 * p + 6 * p ** 2)


def hold(t, start, end, ramp=0.18):
    """1 between start and end, 0 outside, easing in and out over `ramp` seconds."""
    return ease((t - start) / ramp) * ease((end - t) / ramp)


def axes_at(t):
    return {
        "lx": 0.18 * hold(t, 1.2, 2.2, 0.3),
        "ly": -hold(t, 0.3, 2.7, 0.25),
        "rx": 0.42 * hold(t, 0.7, 1.4) - 0.42 * hold(t, 1.6, 2.3) + 0.75 * hold(t, 8.5, 9.7, 0.25),
        "ry": 0,
        "lt": max(hold(t, start, end, 0.12) for start, end in AIMING),
        "rt": max(hold(t, start, end, 0.07) for start, end in FIRING),
    }


def mouse_at(t):
    """The mouse position in counts, relative to the start of the take."""
    x = y = 0
    for turn in TURNS:
        done = ease((t - turn.start) / (turn.end - turn.start))
        x += turn.x * done
        y += turn.y * done
    if 3.2 < t < 8.3 or t > 9.0:  # the slight shake of a hand
        x += 1.6 * math.sin(5.1 * t) + 0.9 * math.sin(11.3 * t)
        y += 1.2 * math.sin(6.3 * t + 1)
    return round(x), round(y)


def clock():
    """The clock gpu-screen-recorder stamps the first frame with."""
    return time.clock_gettime(time.CLOCK_MONOTONIC)


def start_recorder(name):
    video = video_path(name)
    command = ["gpu-screen-recorder", "-w", MONITOR, "-f", "60", "-fm", "cfr", "-cursor", "no",
               "-q", "ultra", "-k", "h264", "-write-first-frame-ts", "yes", "-o", str(video)]
    with open(f"{video}.log", "w") as log:
        return subprocess.Popen(command, stdout=subprocess.DEVNULL, stderr=log)


def play(game):
    """Plays the take and returns a Sample for every tick."""
    samples = []
    sent_axes = {}
    mouse_x = mouse_y = 0
    start = clock()
    while (t := clock() - start) < DURATION:
        axes = {name: round(value, 3) for name, value in axes_at(t).items()}
        changed = {name: value for name, value in axes.items() if sent_axes.get(name) != value}
        if changed:
            game.set_axes(**changed)
            sent_axes = axes

        x, y = mouse_at(t)
        game.move_mouse(x - mouse_x, y - mouse_y)
        mouse_x, mouse_y = x, y

        samples.append(Sample(clock(), **axes, mouse_x=x, mouse_y=y))
        next_tick = start + len(samples) / TICKS_PER_SECOND
        time.sleep(max(0, next_tick - clock()))
    return samples


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    name = sys.argv[1]
    DEMO_DIR.mkdir(parents=True, exist_ok=True)

    with GameInput() as game:
        try:
            game.focus_game()
            recorder = start_recorder(name)
            try:
                time.sleep(1.5)  # let the recorder start
                samples = play(game)
                time.sleep(0.4)
            finally:
                recorder.send_signal(signal.SIGINT)
                recorder.wait(20)
        except LostFocus as window:
            sys.exit(f"Stopped: the game lost focus to '{window}'.")
    save_log(name, samples)
    print(f"Recorded {video_path(name)}")


if __name__ == "__main__":
    main()
