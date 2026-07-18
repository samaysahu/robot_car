import argparse
from collections import deque

import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation

from compass_common import (
    heading_from_xy,
    load_calibration,
    open_serial,
    read_sensor_sample,
    relative_heading_deg,
)


def heading_to_xy(angle_deg: float):
    import math

    rad = math.radians(angle_deg)
    return math.sin(rad), math.cos(rad)


def direction_text(relative_deg: float):
    if abs(relative_deg) < 7.5:
        return "Straight"
    if relative_deg > 0:
        return f"{relative_deg:.1f}° Right"
    return f"{abs(relative_deg):.1f}° Left"


def main():
    parser = argparse.ArgumentParser(description="Live compass view from Arduino serial output.")
    parser.add_argument("--port", help="Serial port, for example COM3 or /dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--calibration", default="compass_calibration.json")
    args = parser.parse_args()

    port = args.port or input("Serial port (example COM3 or /dev/ttyUSB0): ").strip()
    if not port:
        raise SystemExit("No serial port provided.")

    calibration = load_calibration(args.calibration)
    ser = open_serial(port, baud=args.baud, timeout=0.2)
    ser.reset_input_buffer()

    fig, ax = plt.subplots(figsize=(6, 6))
    fig.canvas.manager.set_window_title("Live Compass")
    ax.set_aspect("equal")
    ax.set_xlim(-1.2, 1.2)
    ax.set_ylim(-1.7, 1.2)
    ax.axis("off")

    circle = plt.Circle((0, 0), 1.0, fill=False, linewidth=2)
    ax.add_patch(circle)
    ax.text(0, 1.08, "Straight", ha="center", va="bottom", fontsize=12, fontweight="bold")
    ax.text(1.08, 0, "Right", ha="left", va="center", fontsize=12, fontweight="bold")
    ax.text(0, -1.08, "Back", ha="center", va="top", fontsize=12, fontweight="bold")
    ax.text(-1.08, 0, "Left", ha="right", va="center", fontsize=12, fontweight="bold")

    arrow = ax.plot([0, 0], [0, 1], linewidth=4)[0]
    status_text = ax.text(0, -1.35, "", ha="center", va="top", fontsize=13, clip_on=False)
    raw_text = ax.text(0, -1.55, "", ha="center", va="top", fontsize=10, clip_on=False)
    trace = deque(maxlen=5)

    def update(_frame):
        try:
            x, y, z = read_sensor_sample(ser, timeout_sec=0.2)
        except TimeoutError:
            return arrow, status_text, raw_text

        raw_heading = heading_from_xy(x, y)
        relative_heading = relative_heading_deg(raw_heading, calibration)
        trace.append(relative_heading)

        avg_relative = sum(trace) / len(trace)
        end_x, end_y = heading_to_xy(avg_relative)
        arrow.set_data([0, end_x], [0, end_y])
        status_text.set_text(f"{direction_text(avg_relative)}")
        raw_text.set_text(
            f"Raw: {raw_heading:.1f}°   Calibrated: {avg_relative:.1f}°   Z: {z:.1f}"
        )
        return arrow, status_text, raw_text

    anim = FuncAnimation(fig, update, interval=80, blit=True, cache_frame_data=False)
    plt.show()


if __name__ == "__main__":
    main()
