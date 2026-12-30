#!/usr/bin/env python3
"""Draws the controller overlay on a recorded take.

usage: overlay.py NAME                    writes NAME-overlay.mp4
       overlay.py NAME --still SECONDS... writes NAME-SECONDS.jpg, to check single frames
"""
import math
import os
import subprocess
import sys
from bisect import bisect_right
from concurrent.futures import ProcessPoolExecutor
from typing import NamedTuple

import cairo
import numpy as np
from PIL import Image

from recording import DEMO_DIR, Sample, load_log, video_path

FPS = 60
LAG = 8 / FPS  # the picture trails the input by this much; measured with sync.py
DEGREES_PER_COUNT = 360 / 3142  # Pixels Per 360 with the plugin's default settings

# Cuts off the FPS counter and the strip of desktop below the 2560x1440 window.
VIDEO_SIZE = (1920, 1080)
VIDEO_FILTER = "crop=2496:1404:32:16,scale=1920:1080:flags=lanczos"

# Sizes are in video pixels. Everything is drawn SCALE times larger, then shrunk to smooth it.
SCALE = 2
PANEL_SIZE = (640, 480)
PANEL_POSITION = (28, 24)
PAD_SIZE = (600, 390)
PAD_CENTRE = (320, 205)  # in the panel

TILT_EASE = 1.6  # seconds for the tilt to ease most of the way back to centre
TILT_GAIN = 1.35  # exaggerated a little, to be readable in a small GIF
TRAIL_SECONDS = 0.35
TRAIL_POINTS = 21
TRAIL_PIXELS_PER_DEGREE = 7

ACCENT = (1.0, 0.78, 0.25)
OUTLINE = (0.92, 0.94, 0.95)
BODY = (0.11, 0.12, 0.14)
TRIGGER = (0.13, 0.14, 0.16)
BUTTON = (0.24, 0.26, 0.28)
SMALL_BUTTON = (0.30, 0.32, 0.34)
STICK_WELL = (0.05, 0.05, 0.06)
STICK_CAP = (0.42, 0.44, 0.47)
STICK_RIM = (0.60, 0.62, 0.64)
LABEL = (0.15, 0.16, 0.18)
LABEL_TEXT = (0.62, 0.65, 0.68)
DARK_TEXT = (0.05, 0.05, 0.05)


class Tilt(NamedTuple):
    """The controller's rotation in degrees. Right and down are positive."""
    yaw: float
    pitch: float


class Frame(NamedTuple):
    """Everything the overlay shows at one moment."""
    sample: Sample
    tilt: Tilt
    trail: list[Tilt]  # oldest first
    gyro: float  # 0 to 1, how brightly the gyro shows


# What to show


class Timeline:
    """Looks up a take's input by video time."""

    def __init__(self, name):
        self.samples = [s._replace(time=s.time + LAG) for s in load_log(name)]
        self.times = [s.time for s in self.samples]
        self.tilts = tilts_from_mouse(self.samples)

    def index(self, t):
        return min(max(bisect_right(self.times, t) - 1, 0), len(self.times) - 1)

    def frame(self, t):
        now = self.index(t)
        trail_times = np.linspace(t - TRAIL_SECONDS, t, TRAIL_POINTS)
        trail = [self.tilts[self.index(when)] for when in trail_times]
        return Frame(self.samples[now], self.tilts[now], trail, self.gyro_brightness(t))

    def gyro_brightness(self, t):
        """0 while the mouse is nearly still, 1 from about 10 degrees per second."""
        interval = 0.15
        now, before = self.samples[self.index(t)], self.samples[self.index(t - interval)]
        counts = math.hypot(now.mouse_x - before.mouse_x, now.mouse_y - before.mouse_y)
        speed = counts * DEGREES_PER_COUNT / interval
        return min(1, max(0, (speed - 2.5) / 8))


def tilts_from_mouse(samples):
    """No gyro is recorded, so the tilt follows the mouse and eases back to centre."""
    tilts = [Tilt(0, 0)]
    for before, now in zip(samples, samples[1:]):
        keep = math.exp(-(now.time - before.time) / TILT_EASE)
        tilts.append(Tilt(
            tilts[-1].yaw * keep + (now.mouse_x - before.mouse_x) * DEGREES_PER_COUNT,
            tilts[-1].pitch * keep + (now.mouse_y - before.mouse_y) * DEGREES_PER_COUNT))
    return tilts


# Drawing helpers


def new_canvas(size):
    surface = cairo.ImageSurface(cairo.FORMAT_ARGB32, size[0] * SCALE, size[1] * SCALE)
    context = cairo.Context(surface)
    context.scale(SCALE, SCALE)
    return surface, context


def to_image(surface):
    size = (surface.get_width(), surface.get_height())
    # "BGRa" is cairo's layout: colours already multiplied by their opacity.
    return Image.frombuffer("RGBA", size, bytes(surface.get_data()), "raw", "BGRa", 0, 1)


def blend(start, end, amount):
    return tuple(a + (b - a) * amount for a, b in zip(start, end))


def rounded_rectangle(context, x, y, width, height, radius):
    corners = [
        (x + width - radius, y + radius, -90),
        (x + width - radius, y + height - radius, 0),
        (x + radius, y + height - radius, 90),
        (x + radius, y + radius, 180),
    ]
    context.new_sub_path()
    for centre_x, centre_y, angle in corners:
        context.arc(centre_x, centre_y, radius, math.radians(angle), math.radians(angle + 90))
    context.close_path()


def circle(context, x, y, radius):
    context.new_sub_path()
    context.arc(x, y, radius, 0, 2 * math.pi)


def fill(context, colour):
    context.set_source_rgb(*colour)
    context.fill()


def fill_and_outline(context, colour, outline, width):
    context.set_source_rgb(*colour)
    context.fill_preserve()
    context.set_source_rgb(*outline)
    context.set_line_width(width)
    context.stroke()


def centred_text(context, text, x, y, size, colour):
    context.select_font_face("Noto Sans", cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD)
    context.set_font_size(size)
    box = context.text_extents(text)
    context.move_to(x - box.width / 2 - box.x_bearing, y - box.height / 2 - box.y_bearing)
    context.set_source_rgb(*colour)
    context.show_text(text)


# The controller


def draw_controller(sample):
    surface, context = new_canvas(PAD_SIZE)
    draw_trigger(context, 112, "LT", sample.lt)
    draw_trigger(context, 408, "RT", sample.rt)
    for x in (100, 396):  # bumpers
        rounded_rectangle(context, x, 50, 104, 20, 9)
        fill_and_outline(context, BUTTON, OUTLINE, 2.5)
    draw_body(context)
    draw_buttons(context)
    draw_stick(context, 138, 142, sample.lx, sample.ly)
    draw_stick(context, 385, 222, sample.rx, sample.ry)
    return to_image(surface)


def draw_trigger(context, x, name, pressed):
    y, width, height, radius = 8, 80, 46, 14
    rounded_rectangle(context, x, y, width, height, radius)
    context.set_source_rgb(*TRIGGER)
    context.fill_preserve()

    context.save()
    context.clip()
    context.rectangle(x, y + height * (1 - pressed), width, height * pressed)
    fill(context, ACCENT)
    context.restore()

    rounded_rectangle(context, x, y, width, height, radius)
    context.set_source_rgb(*OUTLINE)
    context.set_line_width(3)
    context.stroke()
    centred_text(context, name, x + width / 2, 30, 20, DARK_TEXT if pressed > 0.6 else OUTLINE)


def draw_body(context):
    context.move_to(150, 64)
    context.curve_to(220, 54, 380, 54, 450, 64)  # top edge
    context.curve_to(530, 72, 556, 150, 574, 262)  # right side
    context.curve_to(590, 360, 528, 392, 478, 338)  # right grip
    context.curve_to(440, 292, 420, 284, 380, 284)
    context.line_to(220, 284)  # bottom edge
    context.curve_to(180, 284, 160, 292, 122, 338)
    context.curve_to(72, 392, 10, 360, 26, 262)  # left grip
    context.curve_to(44, 150, 70, 72, 150, 64)  # left side
    context.close_path()
    fill_and_outline(context, BODY, OUTLINE, 4)


def draw_buttons(context):
    """The take presses none of these, so they never light up."""
    for dx, dy in ((0, -22), (0, 22), (-22, 0), (22, 0)):  # d-pad
        rounded_rectangle(context, 215 + dx - 11, 222 + dy - 11, 22, 22, 4)
        fill(context, SMALL_BUTTON)
    for name, dx, dy in (("Y", 0, -34), ("A", 0, 34), ("X", -34, 0), ("B", 34, 0)):
        circle(context, 462 + dx, 142 + dy, 17)
        fill(context, BUTTON)
        centred_text(context, name, 462 + dx, 142 + dy, 17, OUTLINE)
    for x in (264, 336):  # back and start
        rounded_rectangle(context, x - 14, 132, 28, 14, 7)
        fill(context, SMALL_BUTTON)


def draw_stick(context, x, y, push_x, push_y):
    brightness = min(1, math.hypot(push_x, push_y) * 1.6)
    circle(context, x, y, 45)
    fill_and_outline(context, STICK_WELL, blend(STICK_RIM, ACCENT, brightness), 3)
    circle(context, x + push_x * 24, y + push_y * 24, 28)
    fill_and_outline(context, blend(STICK_CAP, ACCENT, brightness), OUTLINE, 3)


def tilt_image(image, tilt):
    """Turns the flat controller in 3D and places it on a panel-sized canvas.

    Turning right brings its right side closer; tilting up brings its top closer.
    """
    yaw = math.radians(tilt.yaw * TILT_GAIN)
    pitch = math.radians(tilt.pitch * TILT_GAIN)
    camera_distance = 750 * SCALE
    size = 0.92
    width, height = image.size
    corners = [(0, 0), (width, 0), (width, height), (0, height)]

    # PIL wants the transform from the canvas back to the image: 8 unknowns, 2 equations a corner.
    equations, values = [], []
    for u, v in corners:
        x, y = u - width / 2, v - height / 2
        towards_camera = x * math.sin(yaw) + y * math.sin(pitch) * math.cos(yaw)
        zoom = size * camera_distance / (camera_distance - towards_camera)
        canvas_x = PAD_CENTRE[0] * SCALE + x * math.cos(yaw) * zoom
        canvas_y = PAD_CENTRE[1] * SCALE + y * math.cos(pitch) * zoom
        equations.append([canvas_x, canvas_y, 1, 0, 0, 0, -u * canvas_x, -u * canvas_y])
        equations.append([0, 0, 0, canvas_x, canvas_y, 1, -v * canvas_x, -v * canvas_y])
        values += [u, v]
    transform = np.linalg.solve(equations, values)
    canvas_size = (PANEL_SIZE[0] * SCALE, PANEL_SIZE[1] * SCALE)
    return image.transform(canvas_size, Image.PERSPECTIVE, transform, Image.BICUBIC)


# The panel around it


def draw_background(sample, gyro):
    surface, context = new_canvas(PANEL_SIZE)
    rounded_rectangle(context, 0, 0, *PANEL_SIZE, 26)
    context.set_source_rgba(0.03, 0.04, 0.05, 0.62)
    context.fill()

    left_stick = min(1, math.hypot(sample.lx, sample.ly) * 2)
    right_stick = min(1, math.hypot(sample.rx, sample.ry) * 2.5)
    draw_label(context, 16, 170, "MOVE", left_stick)
    draw_label(context, 196, 248, "RIGHT STICK", right_stick)
    draw_label(context, 454, 170, "GYRO", gyro)
    return to_image(surface)


def draw_label(context, x, width, text, brightness):
    rounded_rectangle(context, x, 414, width, 52, 26)
    fill(context, blend(LABEL, ACCENT, brightness))
    text_colour = DARK_TEXT if brightness > 0.5 else LABEL_TEXT
    centred_text(context, text, x + width / 2, 440, 27, text_colour)


def draw_trail(trail, gyro):
    """A dot that follows the tilt, with a tail that fades out behind it."""
    surface, context = new_canvas(PANEL_SIZE)
    context.set_line_cap(cairo.LINE_CAP_ROUND)
    points = [(PAD_CENTRE[0] + tilt.yaw * TRAIL_PIXELS_PER_DEGREE,
               PAD_CENTRE[1] + tilt.pitch * TRAIL_PIXELS_PER_DEGREE) for tilt in trail]
    for i in range(1, len(points)):
        newness = i / len(points)
        context.set_line_width(3 + 9 * newness)
        context.set_source_rgba(*ACCENT, newness * gyro)
        context.move_to(*points[i - 1])
        context.line_to(*points[i])
        context.stroke()
    circle(context, *points[-1], 11)
    context.set_source_rgba(1, 1, 1, gyro)
    context.fill()
    return to_image(surface)


def draw_panel(frame):
    panel = draw_background(frame.sample, frame.gyro)
    panel.alpha_composite(tilt_image(draw_controller(frame.sample), frame.tilt))
    if frame.gyro > 0.02:
        panel.alpha_composite(draw_trail(frame.trail, frame.gyro))
    return panel.resize(PANEL_SIZE, Image.LANCZOS)


def draw_panel_bytes(frame):
    return draw_panel(frame).tobytes()


# Output


def write_still(name, timeline, seconds):
    command = ["ffmpeg", "-v", "error", "-ss", seconds, "-i", video_path(name), "-frames:v", "1",
               "-vf", VIDEO_FILTER, "-f", "rawvideo", "-pix_fmt", "rgba", "-"]
    raw = subprocess.run(command, capture_output=True, check=True).stdout
    picture = Image.frombytes("RGBA", VIDEO_SIZE, raw)
    picture.alpha_composite(draw_panel(timeline.frame(float(seconds))), PANEL_POSITION)
    picture.convert("RGB").save(DEMO_DIR / f"{name}-{seconds}.jpg")


def write_video(name, timeline):
    start, end = timeline.times[0], timeline.times[-1]
    frames = (timeline.frame(start + i / FPS) for i in range(int((end - start) * FPS)))
    x, y = PANEL_POSITION
    width, height = PANEL_SIZE
    command = [
        "ffmpeg", "-v", "error", "-y",
        "-ss", f"{start:.4f}", "-i", video_path(name),
        "-f", "rawvideo", "-pix_fmt", "rgba", "-s", f"{width}x{height}", "-r", str(FPS), "-i", "-",
        "-filter_complex",
        f"[0:v]{VIDEO_FILTER}[game];[game][1:v]overlay={x}:{y}:shortest=1,format=yuv420p",
        "-an", "-c:v", "libx264", "-crf", "18", "-preset", "fast", "-movflags", "+faststart",
        DEMO_DIR / f"{name}-overlay.mp4",
    ]
    ffmpeg = subprocess.Popen(command, stdin=subprocess.PIPE)
    with ProcessPoolExecutor(max(2, os.cpu_count() // 2)) as workers:
        for panel in workers.map(draw_panel_bytes, frames, chunksize=8):
            ffmpeg.stdin.write(panel)
    ffmpeg.stdin.close()
    if ffmpeg.wait() != 0:
        sys.exit("ffmpeg failed")


def main():
    match sys.argv[1:]:
        case [name]:
            write_video(name, Timeline(name))
        case [name, "--still", *times] if times:
            timeline = Timeline(name)
            for seconds in times:
                write_still(name, timeline, seconds)
        case _:
            sys.exit(__doc__)


if __name__ == "__main__":
    main()
