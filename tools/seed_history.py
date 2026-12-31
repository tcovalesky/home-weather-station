#!/usr/bin/env python3
"""Generate fake history in data/history, to test retention on a real board.

Usage: python3 tools/seed_history.py [--days 95]
Then:  pio run -t uploadfs   (this erases the history stored on the board)
Delete data/history afterwards so it is not uploaded again.
"""
import argparse
import math
import time
from pathlib import Path

DAY = 86400
OUTPUT = Path(__file__).resolve().parent.parent / "data" / "history"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--days", type=int, default=95)
    days = parser.parse_args().days

    if OUTPUT.exists():
        raise SystemExit(f"{OUTPUT} already exists. Delete it first.")
    OUTPUT.mkdir()

    now = int(time.time())
    today = now // DAY

    for day in range(today - days, today + 1):
        start = day * DAY
        with open(OUTPUT / f"{day}.csv", "w", newline="\n") as file:
            for ts in range(start, min(start + DAY, now), 60):
                pressure = 1013.25 + 6 * math.sin(ts / (5 * DAY))
                temperature = 22 + 5 * math.sin(2 * math.pi * ts / DAY)
                file.write(f"{ts},{pressure:.2f},{temperature:.2f}\n")

    total = sum(f.stat().st_size for f in OUTPUT.iterdir())
    print(f"{days + 1} files, {total / 1e6:.1f} MB in {OUTPUT}")


if __name__ == "__main__":
    main()
