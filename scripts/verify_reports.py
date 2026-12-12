"""Check the contract of a short Release run against its JSON and CSV exports."""

import csv
import json
import math
import sys
from pathlib import Path


def check_reports(folder: Path, expected_version: str) -> None:
    paths = {}
    for suffix in ("json", "csv", "html", "md"):
        matches = list(folder.glob(f"cachescope_*.{suffix}"))
        assert len(matches) == 1, f"Expected one .{suffix} report in {folder}"
        assert matches[0].stat().st_size > 100, f"Empty .{suffix} report"
        paths[suffix] = matches[0]

    report = json.loads(paths["json"].read_text(encoding="utf-8"))
    assert report["schema"] == "cachescope-result-v2"
    assert report["version"] == expected_version
    assert not report["cancelled"]
    with paths["csv"].open(newline="", encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))

    groups = {}
    for row in rows:
        groups.setdefault(row["probe"], []).append(row)
        assert row["version"] == expected_version
        metric = "median_gib_s" if row["y_axis"] == "gib_per_second" else "median_ns_per_access"
        value = float(row[metric])
        assert math.isfinite(value) and value > 0
        assert int(row["sample_count"]) >= 3

    assert len(rows) == sum(len(series["points"]) for series in report["series"])
    sweeps = ("dependent_latency", "sequential_read", "sequential_write", "copy")
    anchors = [int(row["x_value"]) for row in groups[sweeps[0]]]
    assert len(anchors) >= 3 and anchors == sorted(set(anchors))
    for probe in sweeps[1:]:
        assert [int(row["x_value"]) for row in groups[probe]] == anchors, probe
    for probe in ("line_pair", "stride", "tlb", "assoc_4096"):
        assert groups.get(probe), f"Missing enabled probe {probe}"
    assert "<svg" in paths["html"].read_text(encoding="utf-8")
    print(f"Verified {len(rows)} measurement rows and four report formats")


if __name__ == "__main__":
    check_reports(Path(sys.argv[1]), sys.argv[2])
