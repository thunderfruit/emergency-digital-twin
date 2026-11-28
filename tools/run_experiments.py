#!/usr/bin/env python3
"""Repeatable experiments: every scenario with fixed seeds, plus A* against Dijkstra.

Usage: python3 tools/run_experiments.py <build folder>
Writes data/experiments/summary.csv, planners.csv and routing.csv.
"""
import csv
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path

DATA = Path(__file__).resolve().parent.parent / "data" / "experiments"
SCENARIOS = ("alarma", "incendio", "sismo", "congestion")
AGENTS = (20, 40, 80)
SEEDS = (1, 2, 3, 4, 5)


def run(program, scenario, agents, seed, *flags):
    """One run in its own folder: returns the raw agents file."""
    with tempfile.TemporaryDirectory() as folder:
        subprocess.run([program, scenario, str(agents), str(seed), folder, *flags], check=True, capture_output=True)
        return next(Path(folder).glob("*_agents.csv")).read_text()


def measure(text):
    rows = list(csv.DictReader(text.splitlines()))
    out = [r for r in rows if r["evacuated"] == "1"]
    times = [float(r["evacuation_s"]) for r in out]
    return {
        "evacuated": len(out),
        "last_out_s": max(times, default=0.0),
        "mean_out_s": statistics.fmean(times) if times else 0.0,
        "mean_distance_m": statistics.fmean(float(r["distance_m"]) for r in rows),
        "congested_s": sum(float(r["congested_s"]) for r in rows),
        "smoke_s": sum(float(r["smoke_s"]) for r in rows),
        # Trapped people stand in the smoke until the run ends and drown out everybody else.
        "smoke_out_s": sum(float(r["smoke_s"]) for r in out),
        # Each contact is written on both agents.
        "collisions": sum(int(r["collisions"]) for r in rows) // 2,
    }


# Waypoints of the corridor where the fire of the routing experiment starts, west to east.
ORIGINS = {"oeste": 0, "central": 3, "medio": 6, "este": 11}


def write(name, rows):
    with open(DATA / name, "w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=rows[0])
        writer.writeheader()
        writer.writerows(rows)


def average(row, runs):
    for key in runs[0]:
        row[key] = round(statistics.fmean(r[key] for r in runs), 1)
    print(row)
    return row


def compare_routing(program):
    """The original contribution: shortest path against risk-aware routing, same fires and seeds."""
    rows = []
    for origin, node in ORIGINS.items():
        for agents in (40, 80):
            for routing, flags in (("corta", ()), ("riesgo", ("--riesgo",))):
                runs = [measure(run(program, "incendio", agents, seed, "--origen", str(node), *flags)) for seed in SEEDS]
                rows.append(average({"origin": origin, "agents": agents, "routing": routing, "seeds": len(SEEDS)}, runs))
    write("routing.csv", rows)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    program = Path(sys.argv[1]).resolve() / ("twin_experiment.exe" if sys.platform == "win32" else "twin_experiment")
    DATA.mkdir(parents=True, exist_ok=True)
    assert run(program, "incendio", 40, 1) == run(program, "incendio", 40, 1), "the same seed gave another result"

    rows = []
    for scenario in SCENARIOS:
        for agents in AGENTS:
            runs = [measure(run(program, scenario, agents, seed)) for seed in SEEDS]
            rows.append(average({"scenario": scenario, "agents": agents, "seeds": len(SEEDS)}, runs))
    write("summary.csv", rows)
    compare_routing(program)
    subprocess.run([program, "rutas", str(DATA)], check=True)


if __name__ == "__main__":
    main()
