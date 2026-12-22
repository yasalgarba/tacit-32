"""Analyse a TACIT-32 serial log.   Usage: python tools/analyze.py data/lab_E1_run01.log [results/]
Lines used:  DATA,ms,tempC,humidity,fan,auto,threshold,free_heap   |   OUT,ms,name,state"""
import os
import sys

log = sys.argv[1]
out = sys.argv[2] if len(sys.argv) > 2 else "results"
rows, switches = [], []
for line in open(log, errors="ignore"):
    p = line.strip().split(",")
    try:
        if p[0] == "DATA":
            rows.append([float(x) for x in p[1:8]])
        elif p[0] == "OUT" and p[2] == "FAN":
            switches.append((int(p[1]), int(p[3])))
    except (IndexError, ValueError):
        continue
if not rows:
    sys.exit("No DATA lines found.")

temps = [r[1] for r in rows]
heap = [r[6] for r in rows]
print(f"Samples            : {len(rows)}")
print(f"Temperature (C)    : min {min(temps):.1f} | mean {sum(temps)/len(temps):.1f} | max {max(temps):.1f}")
print(f"Fan on (samples)   : {100 * sum(r[3] for r in rows) / len(rows):.1f} %")
print(f"Fan switch events  : {len(switches)}")
print(f"Lowest free heap   : {min(heap)/1024:.0f} KB")

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    minutes = [(r[0] - rows[0][0]) / 60000 for r in rows]
    plt.plot(minutes, temps, label="Temperature (C)")
    plt.step(minutes, [r[5] for r in rows], linestyle="--", label="Fan threshold (C)")
    plt.xlabel("Time (min)")
    plt.legend()
    os.makedirs(out, exist_ok=True)
    name = os.path.splitext(os.path.basename(log))[0] + "_temperature.png"
    plt.savefig(os.path.join(out, name), dpi=150)
    print("Saved", name)
except ImportError:
    print("(pip install matplotlib to get the plot)")
