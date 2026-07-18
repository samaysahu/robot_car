import json
import math
import re
import time
from dataclasses import dataclass
from pathlib import Path

import serial


SENSOR_LINE_RE = re.compile(
    r"Smoothed X:\s*(-?\d+(?:\.\d+)?)\s+Y:\s*(-?\d+(?:\.\d+)?)\s+Z:\s*(-?\d+(?:\.\d+)?)",
    re.IGNORECASE,
)


@dataclass
class CompassCalibration:
    zero_heading_deg: float
    direction_sign: int
    straight_sample: dict
    right_sample: dict
    left_sample: dict
    created_at: str

    def to_dict(self):
        return {
            "zero_heading_deg": self.zero_heading_deg,
            "direction_sign": self.direction_sign,
            "straight_sample": self.straight_sample,
            "right_sample": self.right_sample,
            "left_sample": self.left_sample,
            "created_at": self.created_at,
        }

    @staticmethod
    def from_dict(data):
        return CompassCalibration(
            zero_heading_deg=float(data["zero_heading_deg"]),
            direction_sign=int(data["direction_sign"]),
            straight_sample=dict(data.get("straight_sample", {})),
            right_sample=dict(data.get("right_sample", {})),
            left_sample=dict(data.get("left_sample", {})),
            created_at=str(data.get("created_at", "")),
        )


def open_serial(port: str, baud: int = 115200, timeout: float = 1.0):
    return serial.Serial(port=port, baudrate=baud, timeout=timeout)


def parse_sensor_line(line: str):
    match = SENSOR_LINE_RE.search(line)
    if not match:
        return None
    return tuple(float(match.group(i)) for i in range(1, 4))


def read_sensor_sample(ser, timeout_sec: float = 2.0):
    deadline = time.time() + timeout_sec
    while time.time() < deadline:
        raw = ser.readline().decode("utf-8", errors="ignore").strip()
        sample = parse_sensor_line(raw)
        if sample is not None:
            return sample
    raise TimeoutError("Timed out waiting for sensor data.")


def collect_average_sample(ser, count: int = 20, timeout_sec: float = 8.0):
    deadline = time.time() + timeout_sec
    samples = []
    while len(samples) < count and time.time() < deadline:
        try:
            samples.append(read_sensor_sample(ser, timeout_sec=max(0.5, deadline - time.time())))
        except TimeoutError:
            break
    if not samples:
        raise TimeoutError("No sensor samples received.")

    xs = [s[0] for s in samples]
    ys = [s[1] for s in samples]
    zs = [s[2] for s in samples]
    return {
        "x": sum(xs) / len(xs),
        "y": sum(ys) / len(ys),
        "z": sum(zs) / len(zs),
        "samples": len(samples),
    }


def heading_from_xy(x: float, y: float) -> float:
    angle = math.degrees(math.atan2(y, x))
    return angle % 360.0


def shortest_signed_angle_deg(angle: float) -> float:
    return ((angle + 180.0) % 360.0) - 180.0


def calibrate_from_samples(straight, right, left):
    straight_heading = heading_from_xy(straight["x"], straight["y"])
    right_heading = heading_from_xy(right["x"], right["y"])
    left_heading = heading_from_xy(left["x"], left["y"])

    right_delta = shortest_signed_angle_deg(right_heading - straight_heading)
    left_delta = shortest_signed_angle_deg(left_heading - straight_heading)

    direction_sign = 1 if right_delta >= 0 else -1

    return CompassCalibration(
        zero_heading_deg=straight_heading,
        direction_sign=direction_sign,
        straight_sample=straight,
        right_sample=right,
        left_sample=left,
        created_at=time.strftime("%Y-%m-%d %H:%M:%S"),
    ), {
        "straight_heading_deg": straight_heading,
        "right_heading_deg": right_heading,
        "left_heading_deg": left_heading,
        "right_delta_deg": right_delta,
        "left_delta_deg": left_delta,
    }


def relative_heading_deg(raw_heading_deg: float, calibration: CompassCalibration) -> float:
    adjusted = calibration.direction_sign * (raw_heading_deg - calibration.zero_heading_deg)
    return shortest_signed_angle_deg(adjusted)


def save_calibration(path: str | Path, calibration: CompassCalibration):
    path = Path(path)
    path.write_text(json.dumps(calibration.to_dict(), indent=2), encoding="utf-8")


def load_calibration(path: str | Path):
    path = Path(path)
    return CompassCalibration.from_dict(json.loads(path.read_text(encoding="utf-8")))
