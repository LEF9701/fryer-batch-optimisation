"""Summarise equally weighted shifts and paired differences from immediate dispatch."""
import csv
import math
import statistics as stats
import sys
from collections import defaultdict

groups = defaultdict(dict)
with open(sys.argv[1], newline="") as source:
    for row in csv.DictReader(source):
        key = int(row["tickets_h"]), row["policy"], int(row["wait_s"])
        groups[key][int(row["run"])] = row

out = csv.writer(sys.stdout, lineterminator="\n")
metrics = ["mean_s", "p95_s", "late_pct", "cycles", "fill_pct"]
out.writerow(["tickets_h", "policy", "wait_s", "runs", *metrics,
              "delta_mean_s", "low95_s", "high95_s", "delta_late_pp", "delta_cycles"])
for key, rows in sorted(groups.items()):
    base = groups[key[0], "immediate", 0]
    if rows.keys() != base.keys() or len(rows) < 2:
        raise ValueError("Need at least two matched shifts per policy")

    def differences(metric):
        return [float(row[metric]) - float(base[i][metric]) for i, row in rows.items()]

    delta = differences("mean_s")
    center = stats.mean(delta)
    half = 1.96 * stats.stdev(delta) / math.sqrt(len(delta))
    values = [stats.mean(float(r[m]) for r in rows.values()) for m in metrics]
    values.extend([center, center-half, center+half,
                   stats.mean(differences("late_pct")), stats.mean(differences("cycles"))])
    out.writerow([*key, len(rows), *(f"{v:.4f}" for v in values)])
