import argparse
import sys

from compass_common import (
    calibrate_from_samples,
    collect_average_sample,
    open_serial,
    save_calibration,
)


def prompt_and_sample(ser, label: str, sample_count: int):
    input(f"Place the sensor with the {label} position, then press Enter to sample...")
    print(f"Collecting {sample_count} samples for {label}...")
    sample = collect_average_sample(ser, count=sample_count)
    print(
        f"{label} sample: x={sample['x']:.2f}, y={sample['y']:.2f}, z={sample['z']:.2f} "
        f"({sample['samples']} readings)"
    )
    return sample


def main():
    parser = argparse.ArgumentParser(description="Calibrate the compass from Arduino serial output.")
    parser.add_argument("--port", help="Serial port, for example COM3 or /dev/ttyUSB0")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--samples", type=int, default=25)
    parser.add_argument("--output", default="compass_calibration.json")
    args = parser.parse_args()

    port = args.port or input("Serial port (example COM3 or /dev/ttyUSB0): ").strip()
    if not port:
        print("No serial port provided.")
        sys.exit(1)

    ser = open_serial(port, baud=args.baud, timeout=1.0)
    try:
        print("Calibration will ask for 3 positions: straight, right, and left.")
        straight = prompt_and_sample(ser, "straight", args.samples)
        right = prompt_and_sample(ser, "right", args.samples)
        left = prompt_and_sample(ser, "left", args.samples)

        calibration, report = calibrate_from_samples(straight, right, left)
        save_calibration(args.output, calibration)

        print("\nCalibration saved.")
        print(f"File: {args.output}")
        print(f"Zero heading: {report['straight_heading_deg']:.2f}°")
        print(f"Right delta: {report['right_delta_deg']:.2f}°")
        print(f"Left delta: {report['left_delta_deg']:.2f}°")
        if report["right_delta_deg"] < 0:
            print("Direction was reversed, so the live view will flip automatically.")
    finally:
        ser.close()


if __name__ == "__main__":
    main()
