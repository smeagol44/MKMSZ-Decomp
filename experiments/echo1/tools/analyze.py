#!/usr/bin/env python3
"""Echo I analysis: compares expected and observed voice start positions.

usage: python3 -I tools/analyze.py <run_dir> [<run_dir> ...]
Writes <run_dir>/metrics.json and prints one summary line per run.

Ground truth is the marker lanes in out.f32 (the device-side buffers for the
SDL harness, the modelled device output for the model harness). The mixer's
own play log is not used to judge itself.
"""
import csv
import json
import math
import os
import sys

import numpy as np

SPT = 1600
LANE0 = 2


def read_csv(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f))


def zero_cross_freq(x, rate):
    n = len(x)
    a, b = int(n * 0.2), int(n * 0.8)
    seg = x[a:b]
    s = np.signbit(seg)
    idx = np.nonzero(s[:-1] & ~s[1:])[0]  # negative -> positive crossings
    if len(idx) < 3:
        return None
    t = idx + seg[idx] / (seg[idx] - seg[idx + 1])  # linear interpolation
    return (len(t) - 1) / ((t[-1] - t[0]) / rate)


def analyze(run):
    meta = json.load(open(os.path.join(run, "meta.json")))
    rate, ch = meta["rate"], meta["channels"]
    ev = read_csv(os.path.join(run, "events.csv"))
    wall = read_csv(os.path.join(run, "wallmap.csv"))
    raw = np.fromfile(os.path.join(run, "out.f32"), dtype=np.float32)
    raw = raw[: len(raw) - len(raw) % ch].reshape(-1, ch)

    # --- observed starts from marker lanes
    obs = {}
    lanes = raw[:, LANE0:]
    fr, ln = np.nonzero(lanes)
    for f, l in zip(fr, ln):
        eid = int(round(float(lanes[f, l]) * 4096.0)) - 1
        obs.setdefault(eid, []).append(int(f))

    expected = {int(e["id"]): e for e in ev}
    lost = [i for i in expected if i not in obs]
    dup = [i for i, p in obs.items() if len(p) > 1]
    unknown = [i for i in obs if i not in expected]

    # --- wall clock of an output frame (device buffer start + offset in buffer)
    wf = np.array([int(w["frame"]) for w in wall], dtype=np.int64)
    ww = np.array([int(w["wall_ns"]) for w in wall], dtype=np.int64)

    # device clock: straight-line fit of wall time against output frame. The
    # post-mix timestamps jitter by a fraction of a buffer; the fit averages it.
    slope, icept = np.polyfit(wf.astype(np.float64), ww.astype(np.float64), 1)
    dev_rate = 1e9 / slope

    def wall_of(frame):
        return icept + slope * frame

    rows = []
    for i in sorted(expected):
        e = expected[i]
        if i not in obs:
            continue
        o = obs[i][0]
        rows.append(dict(id=i, tick=int(e["tick"]), seg=int(e["segment"]),
                         catchup=int(e["catchup"]), obs=o,
                         lat_ms=(wall_of(o) - int(e["ideal_wall_ns"])) / 1e6))

    # --- spacing error between consecutive events of the same sim segment
    pair_err, pair_err_steady, same_tick_bad = [], [], 0
    pair_dev_steady = []   # same, measured in device time (frames / fitted device rate)
    by_seg = {}
    for r in rows:
        by_seg.setdefault(r["seg"], []).append(r)
    for seg_rows in by_seg.values():
        seg_rows.sort(key=lambda r: (r["tick"], r["id"]))
        for a, b in zip(seg_rows, seg_rows[1:]):
            err = (b["obs"] - a["obs"]) - (b["tick"] - a["tick"]) * SPT
            pair_err.append(err)
            if not a["catchup"] and not b["catchup"]:
                pair_err_steady.append(err)
                pair_dev_steady.append(((b["obs"] - a["obs"]) / dev_rate
                                        - (b["tick"] - a["tick"]) / 30.0) * rate)
            if a["tick"] == b["tick"] and err != 0:
                same_tick_bad += 1

    # a "lost" event whose due time (at the latency seen at the end of the run)
    # falls after the last output frame was still queued when the program
    # stopped; count it apart from events that were really dropped
    end_wall = wall_of(len(raw))
    tail_lat = np.median([r["lat_ms"] for r in rows[-5:]]) if rows else 0.0
    unplayed = [i for i in lost
                if int(expected[i]["ideal_wall_ns"]) + tail_lat * 1e6 > end_wall]

    steady_lat = [r["lat_ms"] for r in rows if not r["catchup"]]
    seg_lat = {s: float(np.median([r["lat_ms"] for r in v if not r["catchup"]] or [float("nan")]))
               for s, v in sorted(by_seg.items())}

    # drift: latency slope over steady events after the scripted disturbances (> 5.5 s)
    late_rows = [r for r in rows if not r["catchup"] and r["tick"] * 1e3 / 30 > 0
                 and r["seg"] == max(by_seg)]
    drift = None
    if len(late_rows) > 10:
        t = np.array([r["tick"] / 30.0 for r in late_rows])
        y = np.array([r["lat_ms"] for r in late_rows])
        drift = float(np.polyfit(t, y, 1)[0]) * 60.0  # ms per minute

    # --- pitch probes (isolated on ch1)
    probe = raw[:, 1]
    nz = np.nonzero(probe)[0]
    pitches = []
    if len(nz):
        splits = np.nonzero(np.diff(nz) > rate // 10)[0]
        starts = np.concatenate(([0], splits + 1))
        ends = np.concatenate((splits, [len(nz) - 1]))
        for s, e in zip(starts, ends):
            f = zero_cross_freq(probe[nz[s]: nz[e] + 1].astype(np.float64), rate)
            if f:
                pitches.append(round(float(f), 3))

    def stats(v):
        if not v:
            return None
        a = np.abs(np.array(v, dtype=np.float64))
        return dict(max_frames=int(a.max()), max_ms=round(float(a.max()) * 1e3 / rate, 3),
                    rms_ms=round(float(np.sqrt(np.mean(a ** 2))) * 1e3 / rate, 3),
                    nonzero=int(np.count_nonzero(a)), n=len(v))

    m = dict(
        run=os.path.basename(run.rstrip("/")),
        harness=meta.get("harness"), source=meta.get("source"),
        strategy=meta["strategy"], fps=meta["fps"],
        expected=len(expected), observed=len(rows), lost=len(lost),
        lost_still_queued_at_exit=len(unplayed), duplicated=len(dup),
        unknown=len(unknown),
        pair_spacing_all=stats(pair_err), pair_spacing_steady=stats(pair_err_steady),
        pair_spacing_steady_device_time=stats(pair_dev_steady),
        device_rate_fps=round(float(dev_rate), 2), clock_model_rate_fps=meta.get("clock_rate_fps"),
        late_frames_max=meta.get("late_frames_max"),
        same_tick_split=same_tick_bad,
        latency_ms=dict(median=round(float(np.median(steady_lat)), 2) if steady_lat else None,
                        min=round(min(steady_lat), 2) if steady_lat else None,
                        max=round(max(steady_lat), 2) if steady_lat else None,
                        per_segment_median={str(k): round(v, 2) for k, v in seg_lat.items()}),
        drift_ms_per_min_last_segment=None if drift is None else round(drift, 3),
        pitch_hz=pitches,
        late_count=meta.get("late_count"), anchors=meta.get("anchors"),
        underrun_frames=meta.get("underrun_frames"),
        dropped_sim_ms=round(meta.get("dropped_sim_ns", 0) / 1e6, 1),
        frames_rendered=meta.get("frames_rendered"),
        output_seconds=round(len(raw) / rate, 3),
    )
    json.dump(m, open(os.path.join(run, "metrics.json"), "w"), indent=2)
    return m


def main():
    for run in sys.argv[1:]:
        m = analyze(run)
        ps = m["pair_spacing_steady_device_time"] or {}
        pa = m["pair_spacing_all"] or {}
        print(f'{m["run"]:<34} lost={m["lost"]} dup={m["duplicated"]} '
              f'steady_max={ps.get("max_ms")}ms all_max={pa.get("max_ms")}ms '
              f'same_tick_split={m["same_tick_split"]} lat_med={m["latency_ms"]["median"]}ms '
              f'lat=[{m["latency_ms"]["min"]},{m["latency_ms"]["max"]}] '
              f'drift={m["drift_ms_per_min_last_segment"]}ms/min dev_rate={m["device_rate_fps"]} pitch={m["pitch_hz"]}')


if __name__ == "__main__":
    main()
