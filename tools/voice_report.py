#!/usr/bin/env python3
"""Scores the voice trials with volunteers.

Usage: python3 tools/voice_report.py <trials.csv>      or --check (self-test)
Columns: speaker,noise,said,transcript,expected,obtained,latency_ms
`expected` is the intent that should come out; `unknown` for orders that must be rejected.
"""
import csv
import statistics
import sys
from collections import Counter, defaultdict


def score(rows):
    right = lambda r: r["expected"].strip() == r["obtained"].strip()
    groups = defaultdict(list)
    for r in rows:
        groups[("todos", "")].append(r)
        groups[("ruido", r["noise"])].append(r)
        groups[("hablante", r["speaker"])].append(r)
    table = {}
    for key, group in groups.items():
        valid = [r for r in group if r["expected"] != "unknown"]
        invalid = [r for r in group if r["expected"] == "unknown"]
        times = [float(r["latency_ms"]) for r in group if r["latency_ms"]]
        table[key] = {
            "trials": len(group),
            "intent_ok": sum(map(right, valid)) / len(valid) if valid else None,
            "rejected_ok": sum(map(right, invalid)) / len(invalid) if invalid else None,
            "median_ms": statistics.median(times) if times else None,
        }
    return table, Counter((r["expected"], r["obtained"]) for r in rows)


def show(table, confusion):
    percent = lambda v: "-" if v is None else f"{100 * v:.0f}%"
    print("grupo                    pruebas  intencion  rechazo  latencia mediana (ms)")
    for (kind, name), row in table.items():
        print(f"{kind + ' ' + name:24} {row['trials']:7}  {percent(row['intent_ok']):>9}  "
              f"{percent(row['rejected_ok']):>7}  {row['median_ms'] or '-'}")
    labels = sorted({label for pair in confusion for label in pair})
    print("\nmatriz de confusion (filas: esperada; columnas: obtenida)")
    print("," + ",".join(labels))
    for expected in labels:
        print(expected + "," + ",".join(str(confusion[(expected, obtained)]) for obtained in labels))


def check():
    rows = [
        dict(speaker="a", noise="silencio", expected="move", obtained="move", latency_ms="100"),
        dict(speaker="a", noise="fuerte", expected="stop", obtained="move", latency_ms="300"),
        dict(speaker="b", noise="fuerte", expected="unknown", obtained="unknown", latency_ms=""),
    ]
    table, confusion = score(rows)
    assert table[("todos", "")] == {"trials": 3, "intent_ok": 0.5, "rejected_ok": 1.0, "median_ms": 200.0}
    assert table[("ruido", "fuerte")]["intent_ok"] == 0.0
    assert confusion[("stop", "move")] == 1
    print("ok")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    if sys.argv[1] == "--check":
        check()
    else:
        with open(sys.argv[1], newline="", encoding="utf-8") as file:
            show(*score(list(csv.DictReader(file))))
