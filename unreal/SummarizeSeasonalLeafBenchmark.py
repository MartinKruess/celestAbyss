"""Pair Unreal CSV captures with their benchmark cases and optional host telemetry."""

import argparse
import csv
from datetime import datetime, timezone
import json
from pathlib import Path
import shutil
from statistics import median, quantiles


def captures_in(log):
    label = None
    captures = {}
    for line in log.read_text(encoding="utf-8", errors="replace").splitlines():
        if "LEAF_TRIAL_CSV_START " in line:
            label = line.split("LEAF_TRIAL_CSV_START ", 1)[1].strip()
            started = log_time(line)
        if label and "Capture Ended. Writing CSV to file" in line:
            file = Path(line.rsplit("file :", 1)[1].strip()).name
            captures[label] = (file, started, log_time(line))
            label = None
    return captures


def log_time(line):
    return datetime.strptime(line[1:24], "%Y.%m.%d-%H.%M.%S:%f").replace(tzinfo=timezone.utc)


def numbers(rows, key):
    return [float(row[key]) for row in rows if row.get(key) not in (None, "")]


def midpoint(values):
    return round(median(values), 3) if values else None


def summarize(output, log, csv_directory):
    captures = captures_in(log)
    cases = json.loads((output / "benchmark-cases.json").read_text())
    telemetry = output / "hardware-samples.csv"
    samples = list(csv.DictReader(telemetry.read_text().splitlines())) if telemetry.is_file() else []
    raw = output / "csv"
    raw.mkdir(exist_ok=True)
    for case in cases:
        filename, from_time, to_time = captures[case["capture"]]
        source = csv_directory / filename
        shutil.copyfile(source, raw / f'{case["capture"]}.csv')
        # Unreal appends metadata after the frame rows.
        rows = [r for r in csv.DictReader(source.read_text(encoding="utf-8-sig").splitlines())
                if (r.get("FrameTime") or "").replace(".", "", 1).isdigit()]
        times = numbers(rows, "FrameTime")[5:]
        assert times and min(times) > 0
        case.update({
            "frames": len(times), "frame_ms": midpoint(times),
            "frame_p95_ms": round(quantiles(times, n=20, method="inclusive")[18], 3),
            "fps_at_median": round(1000 / median(times), 2),
            "game_ms": midpoint(numbers(rows[5:], "GameThreadTime")),
            "gpu_ms": midpoint(numbers(rows[5:], "GPUTime")),
            "draw_calls": midpoint(numbers(rows[5:], "RHI/DrawCalls")),
            "system_free_mib": midpoint(numbers(rows[5:], "MemoryFreeMB")),
        })
        measured = [row for row in samples if from_time <= datetime.fromisoformat(row["utc"]) <= to_time]
        case["hardware_samples"] = len(measured)
        for key in ("process_working_mib", "process_private_mib", "process_cpu_pct", "gpu_board_mib", "gpu_board_pct"):
            case[key] = midpoint(numbers(measured, key))
    (output / "benchmark-summary.json").write_text(json.dumps(cases, indent=2))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("editor_log", type=Path)
    parser.add_argument("unreal_csv", type=Path)
    args = parser.parse_args()
    summarize(args.output, args.editor_log, args.unreal_csv)
