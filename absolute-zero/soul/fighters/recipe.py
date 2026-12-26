#!/usr/bin/env python3
"""Write the parts of the fighters' templates that a machine knows best.

A template is a character package without its pictures and sounds: the JSON
files that SOUL copies into the package, and import.json, which says where in
the owner's Mortal Kombat Trilogy image each picture, sound and color lies.
The MKMSZ-Randomizer builds the same fighters in Python, from descriptions and
a compiler for special moves. This tool runs that build, watches what it does,
and writes it down: animations.json, art.json, effects.json, palettes and
import.json, and the lists of combos and help in character.json.

Files under moves/, projectiles.json, reactions.json and the rest of
character.json are written by hand; docs/soul.md describes them all. A template
holds nothing of either game: only places, names and numbers of our own.

    recipe.py REFERENCE CLEAN.z64 MKT.z64 [fighter ...]

REFERENCE is a checkout of the MKMSZ-Randomizer. Only a developer needs this.
"""

import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
CODE = 0x80640000  # where the reference links its code; nothing of it is kept
FILE_SIZE, TABLE, PALETTE = 0x459E0, 0x14AC, 0x4584C  # the player's file: its size, pictures and colors
SECOND = 0x104  # its second table of animations
FIGHTERS = {
    "sektor": {
        "sounds": {7: "teleport", 11: "panel", 12: "target", 3: "missile", 4: "homing-missile", 10: "explosion"},
        "throw": ("arm-out", "arm-throw", "arm-in"),
        "scripts": {0x36D2C: "teleport-strike", 0x36D44: "open-chest", 0x36D50: "close-chest"},
        "motions": {0x3C2E8: ("teleport-sink", 15), 0x3C3B8: ("teleport-rise", 8)},
        "art": ("missile", "homing-missile"),
        "effects": {"smoke": {"keep": True}, "explosion": {"keep": True}, "target": {"keep": True}},
    },
    "reptile": {
        "sounds": {18: "forceball-hum", 5: "forceball-hit", 8: "acid", 16: "acid-hit", 9: "invisibility"},
        "scripts": {0x2EEE0: "acid-spit", 0x2EF00: "elbow", 0x2EF1C: "invisibility"},
        "slots": {0x25: "forceball"},
        "art": ("forceball", "acid"),
        "effects": {"fire": {}},
    },
    "rayden": {
        "sounds": {2: "lightning", 5: "shock", 7: "appear", 8: "torpedo-hit", 10: "shout-1", 11: "shout-2", 12: "shout-3",
                   13: "slam"},
        "scripts": {0x385A0: "torpedo", 0x385B8: "torpedo-land", 0x385C4: "torpedo-hit", 0x385E4: "shock"},
        "slots": {0x25: "lightning"},
        "art": ("lightning", "teleport-ghost"),
        "effects": {},
    },
    "cyber-smoke": {
        "sounds": {7: "teleport", 10: "invisibility", 2: "spear", 0: "reel-1", 1: "reel-2"},
        "scripts": {0x334C0: "teleport-strike", 0x334D8: "invisibility", 0x33464: "air-reach",
                    0x33470: "air-hold", 0x3348C: "spear"},
        "motions": {0x3CDD8: ("teleport-sink", 15), 0x3CEA8: ("teleport-rise", 8)},
        "art": ("spear",),
        "effects": {"fire": {}, "smoke": {"keep": True, "drift": [0.65625, -3]}},
    },
}
PRIMARY = (
    "stance walk-forward walk-backward turn duck duck-turn duck-block duck-hit duck-punch duck-high-kick duck-low-kick "
    "uppercut block - high-punch low-punch combo high-kick low-kick knee sweep-kick roundhouse jump jump-kick flip-punch "
    "flip-kick forward-flip back-flip hit-high hit-low knockdown sweep-fall stumble getup sweep-getup throw"
).split()
SECONDARY = {1: "slide", 3: "pickup", 8: "long-fall", 9: "lying", 0x27: "run-start"}
STATES = [(0, i, n) for i, n in enumerate(PRIMARY) if n != "-"] + [(1, i, n) for i, n in SECONDARY.items()]
STATES[-1:-1] = [(0, 0x2B, "run")]
STATES += [(0, 0x2A, "death"), (0, 0x2E, "flipped")]
VOICES = ("attack", "attack", "hit", "hit", "hit", "hit", "launched", "launched", "jump", "swept", "landing", "slide")
PRESSES = {0: "high-punch", 1: "low-punch", 2: "block", 3: "high-kick", 4: "low-kick"}
STRIKES = {0: "hit", 1: "stumble", 4: "knockback", 5: "uppercut"}
WHEN = {1: "away", 4: "down"}


def signed(data, at):
    return int.from_bytes(data[at : at + 2], "big", signed=True)


def be32(data, at):
    return int.from_bytes(data[at : at + 4], "big")


def text(value, indent=0, width=118):
    """JSON with short lists and objects on one line."""

    flat = json.dumps(value, ensure_ascii=False)
    if len(flat) + indent <= width or not isinstance(value, (list, dict)) or not value:
        return flat
    pad = " " * (indent + 2)
    if isinstance(value, dict):
        rows = [pad + json.dumps(k) + ": " + text(v, indent + 2, width - len(json.dumps(k)) - 2) for k, v in value.items()]
        return "{\n" + ",\n".join(rows) + "\n" + " " * indent + "}"
    parts = [json.dumps(v, ensure_ascii=False) for v in value]
    if max(map(len, parts)) < 36:
        rows, row = [], pad
        for i, part in enumerate(parts):
            part += ", " if i + 1 < len(parts) else ""
            if len(row) + len(part) > width:
                rows.append(row.rstrip())
                row = pad
            row += part
        return "[\n" + "\n".join([*rows, row]) + "\n" + " " * indent + "]"
    return "[\n" + ",\n".join(pad + text(v, indent + 2, width) for v in value) + "\n" + " " * indent + "]"


class Watch:
    """The reference's functions, with a note of what they were given."""

    def __init__(self, module, **names):
        self.module, self.old = module, {}
        for name, call in names.items():
            old = getattr(module, name)
            self.old[name] = old
            setattr(module, name, lambda *a, _old=old, _call=call, **k: _call(_old, *a, **k))

    def __enter__(self):
        return self

    def __exit__(self, *_):
        for name, old in self.old.items():
            setattr(self.module, name, old)


class Recipe:
    def __init__(self, clean, mkt, name):
        self.clean, self.mkt, self.name = clean, mkt, name
        self.maps, self.frames, self.art, self.colors, self.copies = [], [], [], [], []
        self.words, self.icons = [], []

    # ---- What the reference did ---------------------------------------------
    def build(self):
        from mkmszr.fighter_import import body_build as bb
        from mkmszr.fighter_import import description, effects, fighter_build
        from mkmszr.fighter_import import lower_projectile as lp

        self.description = description.load(self.name)
        self.donor = bb.Donor(self.mkt, self.description.donor_fighter_id)
        seen = {"helper": {}, "merge": 0, "sources": {}, "palettes": {}, "shapes": [], "placed": []}
        self.seen = seen

        def aligned(old, frames):
            seen["before"] = frames
            seen["after"] = old(frames)
            return seen["after"]

        def merged(old, frames, rgb, distance):
            seen["merge"] = distance
            seen.setdefault("before", frames)
            seen.setdefault("after", frames)
            return old(frames, rgb, distance)

        def encoded(old, frames, groups, order):
            seen["groups"], seen["order"] = groups, order
            seen.setdefault("before", frames)
            seen.setdefault("after", frames)
            return old(frames, groups, order)

        def helper(old, owner, part, owner_map, helper_map):
            out = old(owner, part, owner_map, helper_map)
            seen["helper"][out["padded"], out["x"], out["y"]] = (list(owner_map), list(helper_map))
            return out

        def body(old, *a, **k):
            seen["body"] = old(*a, **k)
            return seen["body"]

        def frame(old, donor, rel, shift, mirror_at=None):
            out = old(donor, rel, shift, mirror_at)
            seen["sources"][out.indices, out.width, out.height] = ("FRAME", rel, 0, shift, mirror_at is not None)
            return out

        def shared(old, mkt, descriptor, dictionary):
            out = old(mkt, descriptor, dictionary)
            at = mkt.find(dictionary)
            seen["sources"][out.indices, out.width, out.height] = ("SHARED", descriptor, at, 0, False)
            return out

        def part(old, heap, descriptor, dictionary):
            out = old(heap, descriptor, dictionary)
            seen["sources"][out.indices, out.width, out.height] = ("PART", descriptor, 0, 0, False)
            return out

        def palette(old, mkt, va):
            out = old(mkt, va)
            seen["palettes"][va] = out
            return out

        def shapes(old, frames, offset, compressed=False):
            out = old(frames, offset, compressed)
            seen["shapes"].append((offset, compressed, list(frames)))
            seen["placed"].append(out[1])
            return out

        def placed(old, *a, **k):
            out = old(*a, **k)
            if out.palette_record not in [l.palette_record for l in self.layouts]:
                self.layouts.append(out)
            return out

        def described(old, a, label, layout, art, steps, reserve):
            self.effects_seen.append((layout, steps, reserve))
            return old(a, label, layout, art, steps, reserve)

        self.layouts, self.effects_seen = [], []
        self.watch_icons()
        with (
            Watch(bb, align_type5_frames=aligned, merge_patterns=merged, encode=encoded, helper_composite=helper,
                  build_body=body),
            Watch(lp, _frame=frame, place_art=placed),
            Watch(effects, mkt_frame=shared, heap_descriptor_frame=part, mkt_palette=palette, layout_shapes=shapes,
                  emit_descriptor=described),
        ):
            # The reference's code runs uncached and takes this from the address of
            # a strike, which the game accepts only as a cached one. CODE is that.
            lp.KSEG1_TO_KSEG0 = 0
            self.made = fighter_build.full_build(self.clean, self.mkt, self.name, link_va=CODE)
            self.pictures_used = dict(seen["sources"])
            self.build_icons()
        self.file = self.made.file87
        if len(self.file) != FILE_SIZE:
            raise SystemExit(f"{self.name}: the file has another size")

    # ---- Body frames ---------------------------------------------------------
    def map_id(self, colors):
        colors = tuple(colors)
        if colors not in self.maps:
            self.maps.append(colors)
        return self.maps.index(colors)

    def body(self):
        """The frames in file order, each one after the other from the table on."""

        seen, body = self.seen, self.seen["body"]
        where = {id_: g for g, keys in enumerate(seen["groups"]) for id_ in map(repr, keys)}
        at = None
        index_maps = {}
        for key in body.all_keys:
            before, after = seen["before"][key], seen["after"][key]
            left, top = after["x"] - before["x"], after["y"] - before["y"]
            assert 0 <= left < 4 and 0 <= top < 2
            helper = 0
            if isinstance(key, int):
                frame = self.donor.frame(key)
                rel, owner_map, helper_map = key, {}, 0
                for old, new in zip(frame["padded"], before["padded"], strict=True):
                    if owner_map.setdefault(old, new) != new:
                        raise SystemExit(f"{self.name}: frame 0x{key:X} has no color map")
                shift = before["x"] - frame["x"]
                assert before["y"] == frame["y"]
                index_maps.setdefault(frame.get("own_palette"), {}).update(owner_map)
                mapped = frame.get("own_palette")
            elif key[0] == "helper":
                _, rel, helper, _va = key
                owner_map, helper_map = seen["helper"][before["padded"], before["x"], before["y"]]
                helper_map = self.map_id(helper_map)
                shift, mapped = 0, None
            else:
                raise SystemExit(f"{self.name}: no rule for frame {key}")
            shape = body.shape_map[key]
            if at is not None and shape != at:
                raise SystemExit(f"{self.name}: frames do not follow each other")
            size = 32 + len(body.encoded.streams[key])
            at = shape + size
            self.frames.append([rel, helper, where[repr(key)], left, top, shift, mapped, helper_map])
        for row in self.frames:
            own = index_maps[row[6]] if row[6] in index_maps else {}
            colors = [own.get(i, 0) for i in range(max(own) + 1)]
            row[6] = self.map_id(colors)
        self.body_at = body.shape_map[body.all_keys[0]]
        self.body_end = at

    # ---- Pictures of moves ---------------------------------------------------
    def source(self, frame):
        found = self.seen["sources"].get((frame.indices, frame.width, frame.height))
        if found:
            return found
        raise SystemExit(f"{self.name}: a picture of {frame.width}x{frame.height} with no source")

    # ---- Icons ---------------------------------------------------------------
    def watch_icons(self):
        """Note each canvas: its background, what is drawn on it, and the crop."""

        from mkmszr.fighter_import import fighter_icons, power_icons

        recipe, plain = self, power_icons._Canvas

        def radial(cx, cy, r, inner, outer, call):
            call.glow = (cx, cy, r, inner, outer)
            return call

        old_square, old_free = fighter_icons._radial, power_icons._radial
        steel = ((205, 215, 230), (22, 28, 44))

        class Canvas(plain):
            def __init__(self, width, height, background):
                super().__init__(width, height, background)
                self.note = None
                if hasattr(background, "glow"):
                    self.note = {"size": (width, height), "glow": background.glow, "layers": [], "crop": None}
                    recipe.drawn = self.note

            def put(self, fr, pal, x0, y0, shade=1.0, skip=()):
                super().put(fr, pal, x0, y0, shade, skip)
                if self.note is None:  # the outline's own canvas: the last layer counts for it
                    recipe.drawn["layers"][-1]["outline"] = 1
                    return
                assert len(skip) < 2
                self.note["layers"].append({"frame": fr, "palette": tuple(pal), "x": x0, "y": y0, "shade": shade,
                                            "skip": skip[0] if skip else 0, "outline": 0})

            def icon(self, x0, y0, size):
                out = super().icon(x0, y0, size)
                if self.note is not None:
                    self.note["crop"] = (x0, y0, size)
                    recipe.by_pixels[tuple(out)] = self.note
                return out

        self.by_pixels, self.mirrored = {}, {}
        old_mirror = fighter_icons._mirrored

        def mirrored(frame):
            out = old_mirror(frame)
            self.mirrored[out.indices, out.width, out.height] = frame
            return out

        self.icon_hooks = [
            (fighter_icons, "_radial", lambda size, inner, outer: radial(size / 2, size / 2, size / 2, inner, outer,
                                                                         old_square(size, inner, outer))),
            (power_icons, "_radial", lambda cx, cy, r: radial(cx, cy, r, *steel, old_free(cx, cy, r))),
            (fighter_icons, "_Canvas", Canvas), (power_icons, "_Canvas", Canvas),
            (fighter_icons, "_mirrored", mirrored),
        ]

    def build_icons(self):
        from mkmszr.fighter_import import fighter_icons, power_icons
        from mkmszr.patches.power_order import POWER_NAMES
        from mkmszr.resource_materialization import decompress_resource_package

        old = [(m, n, getattr(m, n)) for m, n, _ in self.icon_hooks]
        for module, name, value in self.icon_hooks:
            setattr(module, name, value)
        made = {}
        sektor, compose = power_icons._sektor_icons, fighter_icons.compose

        def all_of(donor):
            made.update(sektor(donor))
            return dict(made)

        def one(donor, spec, palette, background):
            out = compose(donor, spec, palette, background)
            made[id(spec)] = out
            made[id(spec), "note"] = self.drawn
            return out

        power_icons._sektor_icons, fighter_icons.compose = all_of, one
        d = self.description
        self.iconed = bytearray(self.clean)
        self.icon_span = fighter_icons.apply(self.iconed, self.mkt, d.donor_fighter_id, d.icons)
        power_icons._sektor_icons, fighter_icons.compose = sektor, compose
        for module, name, value in old:
            setattr(module, name, value)
        for name in POWER_NAMES:
            if d.icons == "sektor":
                look = "ICON_STOCK" if name in power_icons.KEEP_STOCK else "ICON_DRAWN"
                note = self.by_pixels.get(tuple(made.get(name, ())))
                if look == "ICON_DRAWN" and note is None:
                    look = "ICON_EMPTY"
                outline = None
            else:
                spec = d.icons["slots"][name]
                look = {"stock": "ICON_STOCK", "empty": "ICON_EMPTY"}.get(spec if isinstance(spec, str) else "", "ICON_DRAWN")
                note = made[id(spec), "note"] if look == "ICON_DRAWN" else None
                outline = int(spec["outline"], 16) if look == "ICON_DRAWN" and "outline" in spec else None
            self.icons.append((look, note if look == "ICON_DRAWN" else None, outline))

    def icon_source(self, frame):
        key = (frame.indices, frame.width, frame.height)
        flip = 0
        if key in self.mirrored:
            frame, flip = self.mirrored[key], 1
        kind, rel, dictionary, shift, mirror = self.source(frame)
        assert not shift and not mirror
        return kind, rel, dictionary, flip

    def icon_palette(self, colors):
        from mkmszr.fighter_import.power_icons import bgr555_to_rgb

        for va, own in self.seen["palettes"].items():
            if tuple(bgr555_to_rgb(c) for c in own) == colors:
                return va
        raise SystemExit(f"{self.name}: an icon has unknown colors")

    # ---- Names ---------------------------------------------------------------
    def entries(self):
        return [(t, i, be32(self.file, 4 * i + SECOND * t)) for t, n in ((0, 0x41), (1, 0x2B)) for i in range(n)]

    def tokens(self, at, end):
        """The items of a script: frames, and the game's commands with what follows them."""

        size = {0: 0, 1: 1, 2: 0, 3: 1, 4: 1, 5: 1, 10: 1, 11: 1, 16: 2}
        out = []
        while at < end:
            word = be32(self.file, at)
            if word >= TABLE:
                out.append((at, "frame", (word,)))
                at += 4
                continue
            n = 2 if word == 6 and be32(self.file, at + 4) in (1, 2) else 1 if word == 6 else size[word]
            out.append((at, word, tuple(be32(self.file, at + 4 + 4 * i) for i in range(n))))
            at += 4 + 4 * n
        return out

    def animations(self):
        spec = FIGHTERS[self.name]
        tables = {(t, i): v for t, i, v in self.entries()}
        wanted = [(name, tables[t, i]) for t, i, name in STATES] + [(n, tables[1, i]) for i, n in spec.get("slots", {}).items()]
        wanted += [(name, at) for at, name in spec["scripts"].items()]
        motions = {at: name for at, (name, _) in spec.get("motions", {}).items()}
        wanted += [(name, at) for at, name in motions.items()]
        stops = sorted({v for v in tables.values() if v} | {at for _, at in wanted})
        lengths = {at: at + 4 * n for at, n in map(tuple, self.made.report["body_scripts"].values())}
        lengths |= {at: at + 4 * n + 8 for at, (_, n) in spec.get("motions", {}).items()}
        body = self.seen["body"]
        frames = {body.shape_map[key]: row for key, row in zip(body.all_keys, self.frames, strict=True)}
        decoded, places, names, out = {}, {}, {}, {}
        for name, at in wanted:
            end = lengths.get(at) or next((s for s in stops if s > at), at + 0x100)
            phases, phase = [], []
            for token in self.tokens(at, min(end, at + 0x200)):
                if token[1] == 0:
                    phases.append(phase)
                    phase = []
                else:
                    places.setdefault(token[0], (name, len(phases), len(phase)))
                    phase.append(token)
            if phase:
                phases.append(phase)
            # Behind a jump, and in phases that the fighter has no use for, the
            # game's own script goes on with the first frame of the stance.
            phases = [p[: next((i + 1 for i, k in enumerate(p) if k[1] == 1), len(p))] for p in phases]
            first = be32(self.file, tables[0, 0])
            while len(phases) > 1 and all(k[2][0] == first for k in phases[-1] if k[1] == "frame"):
                phases.pop()
            decoded[name] = phases

        images = {self.file[be32(self.file, at):][:10]: at for at in frames}

        def sprite(at, name):
            if at not in frames:  # the same picture farther down
                record = be32(self.file, at)
                real = images[self.file[record:][:10]]
                down = signed(self.file, be32(self.file, real) + 10) - signed(self.file, record + 10)
                return {"show": sprite(real, name), "down": down}
            if at not in names:
                count = sum(n.rsplit("-", 1)[0] == name for n in names.values())
                names[at] = f"{name}-{count + 1}"
            return names[at]

        for name, at in wanted:
            twin = next((n for n, a in wanted if a == at), name)
            if twin != name:
                out[name] = twin
                continue
            here = []
            for p, phase in enumerate(decoded[name]):
                row = []
                for _, kind, args in phase:
                    if kind == "frame":
                        row.append(sprite(args[0], name))
                    elif kind == 1:
                        to = places[args[0]]
                        row.append({"loop": to[2]} if to[:2] == (name, p) else {"go": list(to)})
                    elif kind == 2:
                        row.append({"do": "flip"})
                    elif kind == 3:
                        if args[0]:
                            row.append({"move": args[0]})  # the Trilogy counts here in what Mythologies counts by halves
                    elif kind == 5:
                        row.append({"quick": sprite(args[0], name)})
                    elif kind == 6 and args[0] == 1 and args[1] >= TABLE:
                        row.append(sprite(args[1], name))  # the reference took a frame for a rate here
                    elif kind == 6 and args[0] == 1:
                        row.append({"rate": args[1]})
                    elif kind == 6 and args[0] == 2:
                        row.append({"sound": spec["sounds"][self.description.body.script_sounds[0x21]]})
                    else:
                        raise SystemExit(f"{self.name}: {name} has token {kind} {args}")
                here.append(row)
            out[name] = here
        self.sprites = {}
        for at, name in names.items():
            rel, over, _, _, _, shift, colors, over_colors = frames[at]
            row = {"frame": hex(rel)}
            if colors != 1:
                row["map"] = colors
            if over:
                row |= {"over": hex(over), "over_map": over_colors}
            if shift:
                row["shift"] = shift
            self.sprites[name] = row
        return out

    # ---- Pictures of moves ---------------------------------------------------
    def shapes(self):
        """What each picture record of the file shows."""

        out = {}
        for (_, _, frames), places in zip(self.seen["shapes"], self.seen["placed"], strict=True):
            out |= dict(zip(places, frames, strict=True))
        return out

    def palette(self, colors):
        colors = tuple(colors)
        while colors and not colors[-1]:
            colors = colors[:-1]
        for va, own in self.seen["palettes"].items():
            have = tuple(own)
            while have and not have[-1]:
                have = have[:-1]
            if have == colors:
                return va
        raise SystemExit(f"{self.name}: unknown colors")

    def list_of(self, at, split):
        """A script of pictures: runs of the same one, and where it goes on."""

        words = []
        while be32(self.file, at + 4 * len(words)) > 1:
            words.append(be32(self.file, at + 4 * len(words)))
        loop = (be32(self.file, at + 4 * len(words) + 4) - at) // 4 if be32(self.file, at + 4 * len(words)) else None
        rows, starts = [], []
        for i, word in enumerate(words):
            if rows and rows[-1][0] == word and (i != loop or not split):
                rows[-1][1] += 1
            else:
                rows.append([word, 1])
                starts.append(i)
        return rows, starts.index(loop) if loop in starts else None

    def pictures(self):
        spec, shapes = FIGHTERS[self.name], self.shapes()
        self.pictures_from, self.colors = {}, {}
        art, effects, made = {}, {}, {}

        def picture(word, name):
            frame = shapes[word]
            kind, rel, dictionary, shift, mirror = self.source(frame)
            natural = self.natural(kind, rel, dictionary)
            key = (kind, rel, dictionary, mirror, frame.anchor_x)
            if key not in made:
                count = sum(n.rsplit("-", 1)[0] == name for n in made.values())
                made[key] = f"{name}-{count + 1}"
                row = {kind.lower(): hex(rel & 0xFFFFFF)}
                if dictionary:
                    row["pairs"] = hex(dictionary)
                if mirror:
                    row["mirror"] = True
                if (frame.anchor_x, frame.anchor_y) != natural:
                    row["origin"] = [frame.anchor_x, frame.anchor_y]
                self.pictures_from[made[key]] = row
                self.first[made[key]] = frame.anchor_y
            down = frame.anchor_y - self.first[made[key]]
            return made[key], -down

        def rows(at, name, split=False):
            out, loop = self.list_of(at, split)
            listed = []
            for word, steps in out:
                shown, down = picture(word, name)
                listed.append([shown, steps] + ([down] if down else []))
            return listed, loop

        self.first = {}
        for name, layout in zip(spec["art"], self.layouts, strict=True):
            count = be32(self.file, layout.palette_record)
            half = [int.from_bytes(self.file[layout.palette_record + 4 + 2 * i :][:2], "big") for i in range(count)]
            row = {"palette": name}
            self.colors[name] = self.palette(half[:32])
            flight, loop = rows(layout.flight_at, name, True)
            row["flight"] = flight
            if loop:
                row["loop"] = loop
            if layout.direction_at:
                row["directions"] = [rows(at, name)[0] for at in layout.direction_at]
            if layout.helper_at:
                row["held"] = [r[0] for r in rows(layout.helper_at, name + "-held")[0] for _ in range(r[1])]
            if layout.tension_at:
                row["tension"] = rows(layout.tension_at, name + "-taut")[0]
            if layout.impact_ticks:
                row["impact_palette"] = name + "-hit"
                self.colors[name + "-hit"] = self.palette(half[32:])
                row["impact"] = rows(layout.impact_at, name + "-hit")[0]
            art[name] = row
        for (name, more), (layout, steps, reserve) in zip(spec["effects"].items(), self.effects_seen, strict=True):
            count = be32(self.file, layout.palette - 4)
            colors = [int.from_bytes(self.file[layout.palette + 2 * i :][:2], "big") for i in range(count)]
            self.colors[name] = self.palette(colors)
            frames, at = [], layout.script
            while word := be32(self.file, at):
                frames.append(picture(word, name)[0])
                at += 4
            effects[name] = {"palette": name, "frames": frames, "steps": steps, "reserve": reserve} | more
        return art, effects

    def natural(self, kind, rel, dictionary):
        """The origin that the donor's own record has."""

        if kind == "FRAME":
            f = self.donor.frame(rel)
            return f["x"], f["y"]
        at = rel & 0xFFFFFF if kind == "SHARED" else self.donor.base + rel
        return tuple(int.from_bytes(self.mkt[at + 8 + 2 * i :][:2], "big", signed=True) for i in range(2))

    # ---- Sounds --------------------------------------------------------------
    def sounds(self):
        from mkmszr.fighter_import import sound, throw_sounds, voices

        spec, bank = FIGHTERS[self.name], sound.MktSoundBank(self.mkt)
        fighter = self.description.donor_fighter_id
        out, waves, by_event = {}, {}, {}

        def add(name, event):
            layers = []
            for i, one in enumerate(bank.tracks(event)):
                wave = int.from_bytes(one.subpatch[10:12], "big")
                file = name if i == 0 else f"{name}-{i + 1}"
                waves[file] = wave
                assert one.subpatch[:1] + one.subpatch[2:10] + one.subpatch[12:] == bytes.fromhex(
                    "6440003c00007f0000" + "00027d00000a7f7f")
                row = {"wave": f"sounds/{file}.wav", "level": one.subpatch[1]}
                notes, volume, rate, pitch = self.notes(one.track)
                if volume != 127:
                    row["volume"] = volume
                if pitch:
                    row["pitch"] = pitch
                if len(bank.tracks(event)) > 1 or len(notes) > 1:
                    row["plays"] = [[round(a / rate, 3), round(n / rate, 3)] for a, n in notes]  # start, length
                else:
                    row["length"] = round(notes[0][1] / rate, 3)
                layers.append(row)
            by_event.setdefault(event, name)
            out[name] = layers[0] if len(layers) == 1 else {"layers": layers}

        for index, name in spec["sounds"].items():
            add(name, bank.fighter_event(fighter, index))
        throw = {}
        if "throw" in spec:
            found = throw_sounds.read(self.mkt, fighter)
            for stage, name, key in zip(throw_sounds.STAGES, spec["throw"], ("reach", "throw", "release"), strict=True):
                add(name, bank.fighter_event(fighter, found[stage][0]))
                throw[key] = name
        category, said = voices.voice_set(self.mkt, fighter).category, {}
        for i, group in enumerate(VOICES):
            event = category[i]
            if event is None:
                continue
            if event not in by_event:
                add(f"voice-{group}-{sum(n.startswith(f'voice-{group}') for n in out) + 1}", event)
            said.setdefault(group, []).append(by_event[event])
        said = {g: v[0] if len(set(v)) == 1 else v[:2] if v == v[:2] * (len(v) // 2) else v for g, v in said.items()}
        return out, waves, throw, said

    @staticmethod
    def notes(track):
        """When a track's notes start and how long they last, in its own ticks; and their pitch in half tones."""

        ticks = int.from_bytes(track[10:12], "big") * int.from_bytes(track[12:14], "big") / 60
        args = {0x07: 2, 0x0C: 1, 0x0D: 1, 0x11: 2, 0x12: 1, 0x22: 0}
        at, now, volume, on, out, pitch = 0x14, 0, 127, None, [], 0
        while True:
            delta = 0
            while True:
                delta = delta << 7 | track[at] & 0x7F
                at += 1
                if not track[at - 1] & 0x80:
                    break
            now += delta
            op = track[at]
            if op == 0x0C:
                volume = track[at + 1]
            elif op == 0x11:
                assert track[at + 2] == 0x7F and (not out or track[at + 1] - 0x3C == pitch)
                pitch = track[at + 1] - 0x3C
                on = now
            elif op == 0x12 and on is not None:
                out.append((on, now - on))
                on = None
            elif op == 0x22:
                return out, volume, ticks, pitch
            at += 1 + args[op]

    # ---- Combos --------------------------------------------------------------
    def combos(self):
        from mkmszr.fighter_import import combos

        graph = combos.donor_graph(self.mkt, self.description.donor_fighter_id)
        slots = {i: n for t, i, n in STATES if t == 0}

        def state(value):
            high, phase = value >> 8, value & 0xFF
            name = "combo" if high & 0x80 else slots[high]
            return [name, phase]

        def options(head):
            whole = next(r for r in graph.lists if head in r)
            out = []
            for va in whole[whole.index(head) :]:
                r = graph.records[va]
                strike = combos.STRIKE_MAP[r[8]]
                row = {"press": PRESSES[r[5] & 15], "within": r[1], "hit": state(int.from_bytes(r[2:4], "big")), "rate": r[4],
                       "recover": state(int.from_bytes(r[6:8], "big")), "strike": STRIKES.get(strike, strike)}
                if r[9]:
                    row["when"] = WHEN[r[9]]
                after = be32(r, 12)
                if after >= 0x80000000:
                    row["then"] = options(after)
                else:
                    row["wait"] = after
                out.append(row)
            return out

        strikes = {combos.STRIKE_MAP[r[8]] for r in graph.records.values()}
        out = {"high-punch": options(graph.roots[0]), "high-kick": options(graph.roots[1])}
        if 4 in strikes:
            out["knockback_damage"] = combos.KNOCKBACK_DAMAGE
        return out

    # ---- Icons and help ------------------------------------------------------
    def icons_of(self):
        rgb = lambda c: "#%02x%02x%02x" % tuple(c)
        plans, powers = {}, {}
        for power, (look, note, outline) in zip(self.powers(), self.icons, strict=True):
            help_ = self.description.help[power]
            powers[power] = {"icon": "stock" if look == "ICON_STOCK" else "empty"} | {"help": help_}
            if note is None:
                continue
            powers[power]["icon"] = f"icons/{power}.png"
            cx, cy, r, inner, outer = note["glow"]
            plan = {"size": list(note["size"]), "glow": {"at": [cx, cy], "radius": r, "inner": rgb(inner), "outer": rgb(outer)},
                    "crop": list(note["crop"]), "layers": []}
            if outline is not None:
                plan["outline"] = "#%06x" % outline
            for layer in note["layers"]:
                kind, rel, dictionary, flip = self.icon_source(layer["frame"])
                row = {kind.lower(): hex(rel & 0xFFFFFF)}
                if dictionary:
                    row["pairs"] = hex(dictionary)
                row |= {"palette": hex(self.icon_palette(layer["palette"]) & 0xFFFFFF), "at": [layer["x"], layer["y"]]}
                if flip:
                    row["mirror"] = True
                if layer["skip"]:
                    row["skip"] = layer["skip"]
                if layer["shade"] != 1.0:
                    row["shade"] = layer["shade"]
                if layer["outline"]:
                    row["outline"] = True
                plan["layers"].append(row)
            plans[power] = plan
        return plans, powers

    def powers(self):
        from mkmszr.patches.power_order import POWER_NAMES

        return POWER_NAMES

    # ---- All of it -----------------------------------------------------------
    def write(self):
        d, folder = self.description, HERE / self.name
        folder.mkdir(exist_ok=True)
        animations = self.animations()
        art, effects = self.pictures()
        sounds, waves, throw, said = self.sounds()
        plans, powers = self.icons_of()
        body = [int.from_bytes(self.file[PALETTE + 2 * i :][:2], "big") for i in range(16)]
        wide = lambda c: "#%02x%02x%02x" % tuple((((c >> s) & 31) * 255 + 15) // 31 for s in (0, 5, 10))
        colors = {"body": {"colors": [wide(c) for c in body[1:]]}}
        colors |= {name: {"from": hex(va & 0xFFFFFF)} for name, va in self.colors.items()}

        def save(name, value):
            (folder / name).write_text(text(value) + "\n")

        save("animations.json", animations)
        save("art.json", art)
        save("effects.json", effects)
        save("sounds.json", sounds)
        save("import.json", {
            "fighter": d.donor_fighter_id, "maps": [list(m) for m in self.maps], "sprites": self.sprites,
            "art": self.pictures_from, "palettes": colors, "sounds": waves, "icons": plans})
        kept = folder / "character.json"
        whole = json.loads(kept.read_text()) if kept.exists() else {}
        whole |= {"powers": powers, "voices": said, "throw_sounds": throw, "combos": self.combos(),
                "outfit": {"entries": [int(str(e), 0) for e in d.outfit["entries"]], "own": d.outfit["own"]}}
        if not whole["throw_sounds"]:
            del whole["throw_sounds"]
        save("character.json", whole)


def main():
    reference, clean, mkt, *names = sys.argv[1:]
    sys.path.insert(0, str(Path(reference) / "src"))
    clean, mkt = Path(clean).read_bytes(), Path(mkt).read_bytes()
    for name in names or FIGHTERS:
        r = Recipe(clean, mkt, name)
        r.build()
        r.body()
        r.write()
        print(f"{name}: {len(r.sprites)} sprites, {len(r.pictures_from)} pictures")


if __name__ == "__main__":
    main()
