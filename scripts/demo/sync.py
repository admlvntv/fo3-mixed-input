#!/usr/bin/env python3
"""Measures how many frames the picture trails the input.

usage: sync.py NAME
Compares the logged mouse movement with how far the scenery moves between frames.
"""
import subprocess
import sys

import numpy as np

from recording import load_log, video_path

FPS = 60
# A stretch of the take where only the mouse turns the camera, from its start in seconds.
START, LENGTH = 3.1, 5
# The strip of scenery to compare: clear of the weapon and the HUD.
WIDTH, HEIGHT = 640, 150
STRIP = f"crop=1500:352:900:500,scale={WIDTH}:{HEIGHT},format=gray"
MAX_VERTICAL_SHIFT = 5


def read_frames(name, start):
    command = ["ffmpeg", "-v", "error", "-ss", f"{start:.4f}", "-t", str(LENGTH),
               "-i", video_path(name), "-vf", STRIP, "-f", "rawvideo", "-"]
    raw = subprocess.run(command, capture_output=True, check=True).stdout
    return np.frombuffer(raw, np.uint8).reshape(-1, HEIGHT, WIDTH).astype(float)


def horizontal_shift(before, after):
    """How many pixels the picture moved sideways, by phase correlation."""
    window = np.hanning(WIDTH) * np.hanning(HEIGHT)[:, None]
    a = np.fft.fft2((before - before.mean()) * window)
    b = np.fft.fft2((after - after.mean()) * window)
    product = a * np.conj(b)
    correlation = np.fft.ifft2(product / (abs(product) + 1e-3)).real
    rows = np.arange(-MAX_VERTICAL_SHIFT, MAX_VERTICAL_SHIFT + 1)
    best_per_column = np.roll(correlation, WIDTH // 2, axis=1)[rows].max(axis=0)
    return best_per_column.argmax() - WIDTH // 2


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    name = sys.argv[1]
    samples = load_log(name)
    times = [s.time for s in samples]
    mouse = [s.mouse_x for s in samples]
    start = times[0] + START

    frames = read_frames(name, start)
    camera = np.array([horizontal_shift(a, b) for a, b in zip(frames, frames[1:])], float)

    results = []
    for lag in range(-5, 13):
        frame_times = start + (np.arange(len(frames)) - lag) / FPS
        mouse_steps = np.diff(np.interp(frame_times, times, mouse))
        results.append((np.corrcoef(mouse_steps, camera)[0, 1], lag))
    for correlation, lag in sorted(results, reverse=True)[:4]:
        print(f"{lag:3} frames behind: correlation {correlation:.3f}")


if __name__ == "__main__":
    main()
