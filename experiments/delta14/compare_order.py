"""Compare the patched Aurora presentation order with the game's own queue.

Input: JSON lines from the patched queue_probe run with --classic. Each frame
holds the original buckets (emission order) and Aurora's ordered items.
Both sides are reduced to a sequence of tokens: one per scene face (tile ID
and bucket), one per sprite, silhouette or rope (texture slot and bucket,
with the console's horizontal bands merged) and one per run of scrolling
layer pieces. Tokens are not unique node or actor identities: two faces
with the same tile in the same bucket are interchangeable here. Nodes
that cover no pixel of the 4:3 view, and faces seen nearly edge-on, are
dropped on both sides first. Placement pairs each sprite or silhouette
with the nearest original band group of the same slot. HUD, panels and text are excluded because Aurora draws its
own. Prints numbers only.

    python3 experiments/delta14/compare_order.py build/delta14/out/v10.jsonl [--json out.json]
"""
import argparse
import collections
import difflib
import json
import sys

SHADOW_MODE = 0x404240
ROPE_TEXTURE = 0x10
EDGE = 8.0  # square pixels; see visible()


def visible(points):
    """Some area inside the 320x240 view. Nodes that cover no pixel cannot
    change the picture, whatever their order."""
    if any(p is None for p in points):
        return False
    xs = [p[0] for p in points]
    ys = [p[1] for p in points]
    if min(xs) >= 160 or max(xs) <= -160 or min(ys) >= 120 or max(ys) <= -120:
        return False
    area = sum(points[i][0] * points[(i + 1) % 4][1] - points[(i + 1) % 4][0] * points[i][1] for i in range(4))
    if abs(area) < 1.0:
        return False
    # Faces seen edge-on: the first corner triangle decides culling on both
    # sides, and integer and float screen points disagree on its sign.
    (ax, ay), (bx, by), (cx, cy) = points[:3]
    return abs((bx - ax) * (cy - ay) - (by - ay) * (cx - ax)) >= 2.0 * EDGE


def screen(v):
    return (v[0] * 256.0 / v[2], v[1] * 256.0 / v[2]) if v[2] > 0 else None


def node_points(n):
    if n["k"] == 2:
        (x0, y0), (x1, y1) = n["v"][0][:2], n["v"][1][:2]
        return [(x0 - 160, y0 - 120), (x1 - 160, y0 - 120), (x1 - 160, y1 - 120), (x0 - 160, y1 - 120)]
    return [screen(v) for v in n["v"]]


def rect(x, y, w, h):
    return [(x, y), (x + w, y), (x + w, y + h), (x, y + h)]


def original_tokens(frame, everything=False):
    out = []
    for n in frame["queue"]:
        v = n["v"][0]
        if not everything and n["k"] != 2 and not visible(node_points(n)):
            continue
        if n["tiles"]:
            out.append(("face", n["tex"], n["b"]))
        elif n["k"] == 2 and n["b"] >= 900:
            token = ("layers",)
        elif n["k"] != 0:
            continue
        elif n["tex"] == ROPE_TEXTURE:
            token = ("rope", n["b"])
        elif n["mode"] == SHADOW_MODE and v[5] == v[6] == v[7] == 0:
            token = ("silhouette", n["tex"], n["b"])
        else:
            token = ("sprite", n["tex"], n["b"])
        if not n["tiles"] and (not out or out[-1] != token):
            out.append(token)
    return out


def aurora_tokens(frame, everything=False):
    a = frame["aurora"]
    out = []
    for kind, index in a["order"]:
        if kind == 0:
            q = a["quads"][index]
            if everything or visible([tuple(p) for p in q["p"]]):
                out.append(("face", q["tex"], q["key"]))
            continue
        if kind in (1, 4):
            s = a["sprites"][index]
            if not everything and not visible(rect(s["x"], s["y"], max(s["w"], 1), max(s["h"], 1))):
                continue
        if kind == 2:
            s = a["silhouettes"][index]
            if not everything and not visible(rect(s["x"], s["y"], s["w"], max(s["h"], 1))):
                continue
        if kind == 1:
            key, tex = a["keys"][index]
            token = ("sprite", tex, key)
        elif kind == 2:
            # A silhouette shares its sprite's bucket; the sprite precedes
            # it in submission, so take the bucket from the next sprite token.
            token = ("silhouette", a["silhouettes"][index]["tex"], None)
        elif kind == 3:
            token = ("layers",)
        else:
            token = ("rope", a["keys"][index][0])
        if not out or out[-1] != token:
            out.append(token)
    # Fill silhouette buckets from the sprite with the same slot.
    sprites = {t[1]: t[2] for t in out if t[0] == "sprite"}
    return [("silhouette", t[1], sprites.get(t[1])) if t[0] == "silhouette" else t for t in out]


def placement(frame):
    """Largest corner distance between each Aurora sprite or silhouette and
    the original nodes of the same role and slot. The console splits a
    sprite into horizontal bands with identical left and right edges, so
    bands are merged by slot and edges; several actors can share a slot."""
    boxes = collections.defaultdict(list)
    merged = {}
    for n in frame["queue"]:
        if n["tiles"] or n["k"] != 0 or n["tex"] == ROPE_TEXTURE:
            continue
        v = n["v"][0]
        role = "silhouette" if n["mode"] == SHADOW_MODE and v[5] == v[6] == v[7] == 0 else "sprite"
        pts = [screen(v) for v in n["v"]]
        if None in pts:
            continue
        xs = [p[0] for p in pts]
        ys = [p[1] for p in pts]
        key = (role, n["tex"], round(min(xs), 2), round(max(xs), 2))
        box = merged.get(key)
        if box is None:
            box = merged[key] = [min(xs), min(ys), max(xs), max(ys)]
            boxes[(role, n["tex"])].append(box)
        box[1], box[3] = min(box[1], min(ys)), max(box[3], max(ys))
    a = frame["aurora"]
    errors = []
    for role, items, textures in (("sprite", a["sprites"], [k[1] for k in a["keys"]]),
                                  ("silhouette", a["silhouettes"], [h["tex"] for h in a["silhouettes"]])):
        for item, tex in zip(items, textures):
            if item.get("rope") or not boxes.get((role, tex)):
                continue
            if not visible(rect(item["x"], item["y"], item["w"], max(item["h"], 1))):
                continue
            mine = (item["x"], item["y"], item["x"] + item["w"], item["y"] + item["h"])
            errors.append((role, min(max(abs(m - o) for m, o in zip(mine, box)) for box in boxes[(role, tex)])))
    return errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("frames")
    ap.add_argument("--json")
    ap.add_argument("--everything", action="store_true", help="keep nodes that cover no visible pixel")
    args = ap.parse_args()
    frames = exact = 0
    tokens = collections.Counter()
    theirs = collections.Counter()
    differences = collections.Counter()
    examples = []
    corners = collections.defaultdict(list)
    for line in open(args.frames):
        f = json.loads(line)
        frames += 1
        for role, error in placement(f):
            corners[role].append(error)
        a, b = original_tokens(f, args.everything), aurora_tokens(f, args.everything)
        for t in a:
            tokens[t[0]] += 1
        for t in b:
            theirs[t[0]] += 1
        if a == b:
            exact += 1
            continue
        sm = difflib.SequenceMatcher(None, a, b, autojunk=False)
        for op, i1, i2, j1, j2 in sm.get_opcodes():
            if op == "equal":
                continue
            for t in a[i1:i2]:
                differences[(op, "original", t[0])] += 1
            for t in b[j1:j2]:
                differences[(op, "aurora", t[0])] += 1
            if len(examples) < 8:
                examples.append({"step": f["step"], "op": op, "original": a[i1:i2][:6], "aurora": b[j1:j2][:6]})
    summary = {
        "frames": frames,
        "identical_order": exact,
        "original_tokens": dict(tokens),
        "aurora_tokens": dict(theirs),
        "differences": {" ".join(k): v for k, v in sorted(differences.items())},
        "examples": examples,
        "placement": {role: {"n": len(v), "within_half_pixel": sum(e <= 0.5 for e in v),
                             "within_one_pixel": sum(e <= 1.0 for e in v), "max": round(max(v), 3)}
                      for role, v in corners.items()},
    }
    json.dump(summary, sys.stdout, indent=1)
    print()
    if args.json:
        with open(args.json, "w") as out:
            json.dump(summary, out, indent=1)


if __name__ == "__main__":
    main()
