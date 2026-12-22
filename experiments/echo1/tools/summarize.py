#!/usr/bin/env python3
"""Echo I: turn every <outdir>/<group>/<run>/metrics.json into markdown tables.
usage: python3 -I tools/summarize.py <outdir>"""
import glob
import json
import os
import sys

ORDER = ["immediate", "push", "stamped_fixed", "stamped_anchor", "stamped_clock"]


def fmt(v, nd=1):
    if v is None:
        return "-"
    if isinstance(v, float):
        return f"{v:.{nd}f}"
    return str(v)


def main(out):
    groups = {}
    for p in sorted(glob.glob(os.path.join(out, "*", "*", "metrics.json"))):
        g = os.path.basename(os.path.dirname(os.path.dirname(p)))
        groups.setdefault(g, []).append(json.load(open(p)))
    for g, runs in groups.items():
        runs.sort(key=lambda m: (ORDER.index(m["strategy"]), m["fps"]))
        print(f"### {g}\n")
        print(f"Source: {runs[0]['source']}\n")
        print("| strategy | FPS | events | lost | dup | steady spacing err max / rms (ms, device time) "
              "| all events max (ms) | same-tick split | latency median [min, max] (ms) "
              "| latency by segment (ms) | drift last segment (ms/min) | late | device rate (frames/s) | probe pitch (Hz) |")
        print("|" + "---|" * 14)
        for m in runs:
            s = m["pair_spacing_steady_device_time"] or {}
            a = m["pair_spacing_all"] or {}
            lat = m["latency_ms"]
            seg = " / ".join(f"{v:.1f}" for v in lat["per_segment_median"].values())
            print(f"| {m['strategy']} | {m['fps']} | {m['expected']} | {m['lost']}"
                  f"{' (' + str(m['lost_still_queued_at_exit']) + ' queued at exit)' if m['lost'] else ''} | {m['duplicated']} "
                  f"| {fmt(s.get('max_ms'), 2)} / {fmt(s.get('rms_ms'), 2)} | {fmt(a.get('max_ms'), 1)} "
                  f"| {m['same_tick_split']} | {fmt(lat['median'])} [{fmt(lat['min'])}, {fmt(lat['max'])}] "
                  f"| {seg} | {fmt(m['drift_ms_per_min_last_segment'], 2)} | {fmt(m['late_count'])} "
                  f"| {fmt(m['device_rate_fps'], 0)} | {', '.join(f'{p:.2f}' for p in m['pitch_hz'])} |")
        print()


if __name__ == "__main__":
    main(sys.argv[1])
