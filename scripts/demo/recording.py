"""Where a take's files are, and how its input log is read and written."""
import json
import os
from pathlib import Path
from typing import NamedTuple

REPO = Path(__file__).resolve().parents[2]
DEMO_DIR = Path(os.environ.get("DEMO_DIR", REPO / "build" / "demo"))


class Sample(NamedTuple):
    """The input at one moment. Sticks are -1 to 1 (down is positive), triggers 0 to 1."""
    time: float  # seconds
    lx: float
    ly: float
    rx: float
    ry: float
    lt: float
    rt: float
    mouse_x: int  # counts since the start of the take
    mouse_y: int


def video_path(name):
    return DEMO_DIR / f"{name}.mp4"


def log_path(name):
    return DEMO_DIR / f"{name}.json"


def save_log(name, samples):
    log_path(name).write_text(json.dumps({"columns": Sample._fields, "rows": samples}))


def load_log(name):
    """The take's samples, with times in seconds from the video's first frame."""
    # gpu-screen-recorder writes a header line, then the first frame's clocks in microseconds.
    clocks = Path(f"{video_path(name)}.ts").read_text().splitlines()[1]
    first_frame = int(clocks.split()[0]) / 1e6
    rows = json.loads(log_path(name).read_text())["rows"]
    samples = [Sample(*row) for row in rows]
    return [s._replace(time=s.time - first_frame) for s in samples]
