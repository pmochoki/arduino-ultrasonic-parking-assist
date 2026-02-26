"""
Simple serial distance monitor and live plot for the
`arduino-ultrasonic-parking-assist` project.

Expects lines like:
    distance_cm:<integer>
from the Arduino over a serial port.
"""

import argparse
import re
import sys
import time

from collections import deque

import matplotlib.pyplot as plt
import matplotlib.animation as animation
import serial


LINE_RE = re.compile(r"distance_cm:(-?\d+)")


def parse_args() -> argparse.Namespace:
  parser = argparse.ArgumentParser(
      description="Serial distance monitor and live plot.",
      formatter_class=argparse.ArgumentDefaultsHelpFormatter,
  )
  parser.add_argument(
      "--port",
      required=True,
      help="Serial port name (e.g. COM3 on Windows, /dev/ttyUSB0 or /dev/ttyACM0 on Linux, /dev/tty.usbmodem* on macOS).",
  )
  parser.add_argument(
      "--baud",
      type=int,
      default=9600,
      help="Baud rate. Must match Serial.begin() in the Arduino sketch.",
  )
  parser.add_argument(
      "--window",
      type=int,
      default=300,
      help="Number of recent samples to keep in the plot window.",
  )
  parser.add_argument(
      "--interval-ms",
      type=int,
      default=100,
      help="Plot update interval in milliseconds.",
  )
  parser.add_argument(
      "--csv",
      metavar="FILE",
      default=None,
      help="If set, append timestamp and distance to a CSV file for post-processing (columns: time_s, distance_cm).",
  )
  return parser.parse_args()


def open_serial(port: str, baud: int) -> serial.Serial:
  try:
    ser = serial.Serial(port=port, baudrate=baud, timeout=1.0)
    # Small delay so Arduino can reset and start sending data
    time.sleep(2.0)
    # Clear any junk data in the buffer
    ser.reset_input_buffer()
    return ser
  except Exception as exc:  # noqa: BLE001
    print(f"Failed to open serial port {port}: {exc}", file=sys.stderr)
    sys.exit(1)


def main() -> None:
  args = parse_args()
  ser = open_serial(args.port, args.baud)

  csv_file = None
  if args.csv:
    csv_file = open(args.csv, "a", newline="", encoding="utf-8")
    # Write header only if file is new/empty
    csv_file.seek(0, 2)
    if csv_file.tell() == 0:
      csv_file.write("time_s,distance_cm\n")
    csv_file.flush()

  times = deque(maxlen=args.window)
  distances = deque(maxlen=args.window)

  start_time = time.time()

  fig, ax = plt.subplots()
  line, = ax.plot([], [], lw=2)
  ax.set_xlabel("Time [s]")
  ax.set_ylabel("Distance [cm]")
  ax.set_title("Ultrasonic Distance Over Time")
  ax.grid(True)

  def update_frame(_frame_index: int):
    """Read any available serial lines and update the plot."""
    updated = False
    while ser.in_waiting:
      raw = ser.readline().decode(errors="ignore").strip()
      match = LINE_RE.search(raw)
      if not match:
        continue

      dist_cm = int(match.group(1))
      # Ignore invalid / out-of-range readings
      if dist_cm < 0:
        continue

      t = time.time() - start_time
      times.append(t)
      distances.append(dist_cm)
      if csv_file is not None:
        csv_file.write(f"{t:.3f},{dist_cm}\n")
        csv_file.flush()
      updated = True

    if not updated or not times:
      return line,

    line.set_data(list(times), list(distances))

    ax.set_xlim(max(0.0, times[0]), times[-1] + 0.5)
    # Auto-scale Y with simple margins
    ymin = min(distances)
    ymax = max(distances)
    if ymin == ymax:
      ymin -= 1
      ymax += 1
    margin = (ymax - ymin) * 0.1
    ax.set_ylim(ymin - margin, ymax + margin)

    return line,

  ani = animation.FuncAnimation(
      fig,
      update_frame,
      interval=args.interval_ms,
      blit=True,
  )

  try:
    plt.show()
  finally:
    ser.close()
    if csv_file is not None:
      csv_file.close()


if __name__ == "__main__":
  main()

