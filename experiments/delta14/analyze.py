"""Compare Aurora IV's Temple presentation with the original draw queue.

Reads the JSON lines written by queue_probe and prints a summary of
numbers only: which pixels of each sprite end up owned by scene geometry
under the original bucket order and under Aurora's painter, how far
Aurora's sprite rectangles are from the original projected quads, and when
the original draws shadows and scrolling layers.

Coverage and placement are measured on pairs: each Aurora sprite rectangle
is paired with an original group of the same size (nodes merged by texture
slot) at the nearest position. Unpaired rectangles are not counted; the
summary gives both totals and the number of pairs. Rectangles include
transparent margins, and the grid covers the 320x240 view only, so a
widescreen run is measured inside the 4:3 view. Coordinates are 4:3 screen
units with the origin at the centre (x in -160..160, y in -120..120).

    python3 experiments/delta14/analyze.py build/delta14/out/q10.jsonl [--json out.json]
"""
import argparse
import collections
import json
import statistics
import sys

import numpy as np

W, H = 320, 240
FRONT = 4 * 490  # Aurora IV paints quads with a smaller depth sum after sprites
SHADOW_MODE = 0x404240


def raster(points, out_mask=None):
    """Coverage of a convex quad, pixel centres, either winding."""
    xs = [p[0] for p in points]
    ys = [p[1] for p in points]
    x0 = max(int(np.floor(min(xs))) + W // 2, 0)
    x1 = min(int(np.ceil(max(xs))) + W // 2, W)
    y0 = max(int(np.floor(min(ys))) + H // 2, 0)
    y1 = min(int(np.ceil(max(ys))) + H // 2, H)
    if x0 >= x1 or y0 >= y1:
        return None
    gy, gx = np.mgrid[y0:y1, x0:x1].astype(np.float64)
    gx += 0.5 - W // 2
    gy += 0.5 - H // 2
    area = sum(points[i][0] * points[(i + 1) % 4][1] - points[(i + 1) % 4][0] * points[i][1] for i in range(4))
    if area == 0:
        return None
    sign = 1 if area > 0 else -1
    m = np.ones(gx.shape, bool)
    for i in range(4):
        ax, ay = points[i]
        bx, by = points[(i + 1) % 4]
        m &= sign * ((bx - ax) * (gy - ay) - (by - ay) * (gx - ax)) >= 0
    return (slice(y0, y1), slice(x0, x1)), m


def screen(v):
    return (v[0] * 256.0 / v[2], v[1] * 256.0 / v[2]) if v[2] > 0 else None


def classify(node):
    if node["tiles"]:
        return "geometry"
    v = node["v"][0]
    if node["k"] == 2:
        return "layer" if node["b"] >= 900 else "hud"
    if node["k"] == 1:
        return "panel"
    if node["mode"] == SHADOW_MODE and v[5] == v[6] == v[7] == 0:
        return "shadow"
    return "sprite"


def original_groups(frame):
    """Sprite nodes grouped by texture slot, in emission order."""
    groups = collections.OrderedDict()
    for i, n in enumerate(frame["queue"]):
        kind = classify(n)
        if kind in ("sprite", "shadow"):
            g = groups.setdefault((kind, n["tex"]), {"nodes": [], "bucket": n["b"]})
            g["nodes"].append(i)
    return groups


def bbox(points):
    xs = [p[0] for p in points]
    ys = [p[1] for p in points]
    return min(xs), min(ys), max(xs), max(ys)


def paint_original(frame):
    """Owner of each pixel after the original emission order."""
    owner = np.full((H, W), -1, np.int32)
    for i, n in enumerate(frame["queue"]):
        if classify(n) in ("hud", "panel", "layer") or n["k"] != 0:
            continue
        pts = [screen(v) for v in n["v"]]
        if None in pts:
            continue
        r = raster(pts)
        if r:
            (sl, m) = r
            owner[sl][m] = i
    return owner


def sprite_loss_original(frame, owner):
    out = []
    for (kind, tex), g in original_groups(frame).items():
        if kind != "sprite":
            continue
        pts = []
        for i in g["nodes"]:
            pts += [screen(v) for v in frame["queue"][i]["v"]]
        if None in pts:
            continue
        x0, y0, x1, y1 = bbox(pts)
        r = raster([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])
        if not r:
            continue
        sl, m = r
        total = int(m.sum())
        owned = owner[sl][m]
        geometry = sum(1 for k in owned if k >= 0 and frame["queue"][k]["tiles"])
        out.append({"tex": tex, "rect": (x0, y0, x1, y1), "bucket": g["bucket"], "pixels": total,
                    "geometry": geometry})
    return out


def sprite_loss_aurora(frame):
    a = frame["aurora"]
    geometry = np.zeros((H, W), bool)
    for q in a["quads"]:
        if q["d"] < FRONT:
            r = raster([tuple(p) for p in q["p"]])
            if r:
                sl, m = r
                geometry[sl] |= m
    out = []
    for s in a["sprites"]:
        if s["rope"]:
            continue
        x0, y0 = s["x"], s["y"]
        x1, y1 = x0 + s["w"], y0 + s["h"]
        r = raster([(x0, y0), (x1, y0), (x1, y1), (x0, y1)])
        if not r:
            continue
        sl, m = r
        total = int(m.sum())
        out.append({"wh": s["wh"], "rect": (x0, y0, x1, y1), "pixels": total,
                    "geometry": int(geometry[sl][m].sum()), "shadow": s["shadow"]})
    return out


def sprite_loss_ordered(frame):
    """The patched build's presentation order (aurora-v.patch), if present."""
    a = frame["aurora"]
    if "order" not in a:
        return None
    owner = np.full((H, W), -1, np.int32)
    rects = {}
    for kind, index in a["order"]:
        if kind == 0:
            pts = [tuple(p) for p in a["quads"][index]["p"]]
            tag = 1
        elif kind == 1 and not a["sprites"][index]["rope"]:
            s = a["sprites"][index]
            pts = [(s["x"], s["y"]), (s["x"] + s["w"], s["y"]), (s["x"] + s["w"], s["y"] + s["h"]),
                   (s["x"], s["y"] + s["h"])]
            tag = 2
        else:
            continue
        r = raster(pts)
        if not r:
            continue
        sl, m = r
        owner[sl][m] = tag
        if tag == 2:
            rects[index] = (sl, m)
    out = []
    for index, (sl, m) in rects.items():
        s = a["sprites"][index]
        out.append({"wh": s["wh"], "rect": (s["x"], s["y"], s["x"] + s["w"], s["y"] + s["h"]),
                    "pixels": int(m.sum()), "geometry": int((owner[sl][m] == 1).sum())})
    return out


def shape(w, h):
    if h >= 60:
        return "fighter"
    if w > h:
        return "lying"
    return "small"


def match(aurora, original):
    """Pair rectangles of equal size, nearest first."""
    pairs = []
    used = set()
    for s in aurora:
        w = s["rect"][2] - s["rect"][0]
        h = s["rect"][3] - s["rect"][1]
        best = None
        for j, o in enumerate(original):
            if j in used:
                continue
            ow = o["rect"][2] - o["rect"][0]
            oh = o["rect"][3] - o["rect"][1]
            if abs(ow - w) > 1.5 or abs(oh - h) > 1.5:
                continue
            d = abs(o["rect"][0] - s["rect"][0]) + abs(o["rect"][1] - s["rect"][1])
            if best is None or d < best[0]:
                best = (d, j)
        if best and best[0] < 64:
            used.add(best[1])
            pairs.append((s, original[best[1]]))
    return pairs


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("frames")
    ap.add_argument("--json")
    args = ap.parse_args()
    loss = collections.defaultdict(lambda: {"aurora": [0, 0, 0], "original": [0, 0, 0]})
    offsets = collections.defaultdict(list)
    worst = []
    layer_frames = layer_off = shadow_frames = 0
    keys = collections.Counter()
    frames = 0
    counts = collections.Counter()
    for line in open(args.frames):
        f = json.loads(line)
        frames += 1
        owner = paint_original(f)
        orig = sprite_loss_original(f, owner)
        aur = sprite_loss_ordered(f) or sprite_loss_aurora(f)
        pairs = match(aur, orig)
        counts["aurora_rectangles"] += len(aur)
        counts["original_groups"] += len(orig)
        counts["matched_pairs"] += len(pairs)
        for s, o in pairs:
            cls = shape(*s["wh"])
            for name, item in (("aurora", s), ("original", o)):
                acc = loss[cls][name]
                acc[0] += item["pixels"]
                acc[1] += item["geometry"]
                acc[2] += item["geometry"] > 0.02 * item["pixels"]
            offsets["dx"].append(s["rect"][0] - o["rect"][0])
            offsets["dy_top"].append(s["rect"][1] - o["rect"][1])
            offsets["dy_bottom"].append(s["rect"][3] - o["rect"][3])
            share = s["geometry"] / max(1, s["pixels"])
            worst.append((round(share, 3), f["step"], cls, s["wh"], round(o["geometry"] / max(1, o["pixels"]), 3)))
        kinds = collections.Counter(classify(n) for n in f["queue"])
        layer_frames += kinds["layer"] > 0
        layer_off += f["layers_off"] != 0
        shadow_frames += kinds["shadow"] > 0
        for n in f["queue"]:
            k = classify(n)
            if k == "geometry":
                mz = sum(v[2] for v in n["v"]) // 4
                keys[("geometry_layer", (n["b"] - (mz >> 6)) >> 5)] += 1
            elif k == "sprite":
                keys[("sprite_bucket", n["b"])] += 1
    summary = {
        "frames": frames,
        "grid": f"{W}x{H} centred, the 4:3 view only",
        "sprite_rectangles": dict(counts),
        "sprite_pixels_owned_by_geometry": {
            cls: {name: {"pixels": v[0], "geometry": v[1], "share": round(v[1] / max(1, v[0]), 4),
                         "sprites_over_2pct": v[2]} for name, v in d.items()}
            for cls, d in sorted(loss.items())},
        "placement": {k: {"median": statistics.median(v), "mean": round(statistics.fmean(v), 3),
                          "max_abs": round(max(abs(x) for x in v), 3), "n": len(v)} for k, v in offsets.items()},
        "worst_aurora": sorted(worst, reverse=True)[:12],
        "frames_with_original_layers": layer_frames,
        "frames_with_layers_disabled": layer_off,
        "frames_with_original_shadows": shadow_frames,
        "geometry_layers": {str(k[1]): v for k, v in sorted(keys.items()) if k[0] == "geometry_layer"},
        "sprite_buckets": {str(k[1]): v for k, v in sorted(keys.items()) if k[0] == "sprite_bucket"},
    }
    json.dump(summary, sys.stdout, indent=1)
    print()
    if args.json:
        with open(args.json, "w") as out:
            json.dump(summary, out, indent=1)


if __name__ == "__main__":
    main()
