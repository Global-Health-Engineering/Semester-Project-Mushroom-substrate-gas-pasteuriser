"""Read serial data from Arduino and log it to CSV + terminal."""

import serial
import csv
import logging
import sys
from datetime import datetime
from pathlib import Path

# --- Config ---
PORT = "/dev/cu.usbmodem1101"  # change to match your port (e.g. "COM3" on Windows)
BAUD = 115200
OUTPUT_DIR = Path(__file__).resolve().parent.parent / "data" / "raw_data"

# --- Logging setup ---
logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s  %(message)s",
    datefmt="%H:%M:%S",
    handlers=[logging.StreamHandler(sys.stdout)],
)
log = logging.getLogger("serial_logger")

CSV_HEADER = ["time_s", "TC1_C", "TC2_C", "PT_substrate_C", "PT_chamber_C", "P_bar"]


def main():
    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)
    csv_path = OUTPUT_DIR / f"log_{datetime.now():%Y%m%d_%H%M%S}.csv"

    log.info("Opening %s at %d baud", PORT, BAUD)
    log.info("Saving to %s", csv_path)

    with serial.Serial(PORT, BAUD, timeout=2) as ser, open(csv_path, "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(CSV_HEADER)

        while True:
            raw = ser.readline().decode("utf-8", errors="replace").strip()
            if not raw:
                continue

            # Skip the Arduino header line and alarm messages
            if raw.startswith("time_s") or raw.startswith("***"):
                log.warning(raw) if raw.startswith("***") else log.info(raw)
                continue

            parts = raw.split(",")
            if len(parts) == len(CSV_HEADER):
                writer.writerow(parts)
                f.flush()
                log.info(raw)
            else:
                log.debug("Skipped: %s", raw)


if __name__ == "__main__":
    try:
        main()
    except serial.SerialException as e:
        log.error("Serial error: %s", e)
        sys.exit(1)
    except KeyboardInterrupt:
        log.info("Stopped by user.")
