#!/usr/bin/env python3
"""Write the recipes that the native fighter importer follows.

The MKMSZ-Randomizer builds a fighter in Python, from descriptions, a compiler
for special moves and the two games. This tool runs that build and records
what it did: which donor frame goes where, with which padding and colors;
which records of sounds are copied; the words of its own that it wrote. The
importer (donor.c, body.c, fighter.c, icons.c) repeats that from the owner's
two images, and a recipe carries the sum of what it has to arrive at.

A recipe holds nothing of either game: every run of bytes that one of them has
too becomes a copy, and `check_own` refuses what is left over.

    recipe.py [--images FOLDER] REFERENCE CLEAN.z64 MKT.z64 [fighter ...]

--images also writes what the reference made, to compare the importer with.
Those files hold both games, so keep them to yourself. REFERENCE is a checkout
of the MKMSZ-Randomizer. Only a developer needs this, and NumPy.
"""

import sys
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
CODE = 0x80640000  # where the fighter's code runs: beyond the console's 4 MiB, free in the engine
FIGHTERS = ("sektor", "reptile", "rayden", "cyber-smoke")
FILE, FILE_SIZE = 0x748920, 0x459E0  # the player's file in the cartridge
TABLE, FILE_END = 0x14AC, 0x41684  # the part of it for pictures
SCRATCH, SAMPLES = 0xF10000, 0xF20000  # the reference's places in its own image
SHARED = 12  # a copy is worth it from here on, in bytes
OWN = 16  # no run as long as this may be in either game


def be32(data, at):
    return int.from_bytes(data[at : at + 4], "big")


class Finder:
    """Where the first eight bytes of many short runs are in the two games."""

    KEY = 8

    def __init__(self, sources):
        self.sources = sources  # {name: bytes}
        self.places = {}

    @staticmethod
    def keys(data):
        import numpy as np

        # Every offset, so eight views that start one byte later each.
        parts = [np.frombuffer(data[i : i + (len(data) - i) // 8 * 8], ">u8").astype(np.uint64) for i in range(8)]
        out = np.empty(sum(map(len, parts)), np.uint64)
        for i, part in enumerate(parts):
            out[i::8][: len(part)] = part
        return out

    def ask(self, runs):
        """Look all of them up at once, which is what makes it fast."""

        import numpy as np

        wanted = {int.from_bytes(r[: self.KEY], "big") for r in runs if len(set(r[: self.KEY])) > 1}
        wanted = np.array(sorted(wanted - self.places.keys()), np.uint64)
        if not len(wanted):
            return
        for key in wanted:
            self.places[int(key)] = []
        for name, data in self.sources.items():
            if len(data) < 16:
                continue
            keys = self.keys(data)
            at = np.minimum(np.searchsorted(wanted, keys), len(wanted) - 1)
            for i in np.flatnonzero(wanted[at] == keys):
                self.places[int(keys[i])].append((name, int(i)))

    def find(self, run):
        for name, at in self.places.get(int.from_bytes(run[: self.KEY], "big"), ()):
            if self.sources[name][at : at + len(run)] == run:
                yield name, at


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
        seen = {"helper": {}, "merge": 0, "sources": {}, "palettes": {}, "shapes": []}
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
            return out

        self.watch_icons()
        with (
            Watch(bb, align_type5_frames=aligned, merge_patterns=merged, encode=encoded, helper_composite=helper,
                  build_body=body),
            Watch(lp, _frame=frame),
            Watch(effects, mkt_frame=shared, heap_descriptor_frame=part, mkt_palette=palette, layout_shapes=shapes),
        ):
            # The reference's code runs uncached and takes this from the address of
            # a strike, which the game accepts only as a cached one. CODE is that.
            lp.KSEG1_TO_KSEG0 = 0
            self.made = fighter_build.full_build(self.clean, self.mkt, self.name, link_va=CODE)
            self.pictures_used = dict(seen["sources"])
            self.build_icons()
        self.file = self.made.file87
        if len(self.file) != FILE_SIZE:
            raise SystemExit(f"{self.name}: his file has another size")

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

    def pictures(self, known):
        from mkmszr.fighter_import import effects

        for offset, compressed, frames in self.seen["shapes"]:
            for frame in frames:
                pixels = effects.encode_type4(frame.indices) if compressed else bytes(4) + frame.indices
                at = self.file.find(pixels, offset)
                if at < 0:
                    raise SystemExit(f"{self.name}: a picture is not in his file")
                if not any(frame.indices):
                    continue
                kind, rel, dictionary, shift, mirror = self.source(frame)
                row = [at, kind, rel, dictionary, shift, int(mirror), int(compressed)]
                if row not in self.art:
                    self.art.append(row)
                known[at : at + len(pixels)] = b"\1" * len(pixels)

    def palettes(self, known):
        """Colors of the donor in the player's file, two bytes each."""

        for va, colors in self.seen["palettes"].items():
            data = b"".join(c.to_bytes(2, "big") for c in colors[1:])
            if len(data) < 8:
                continue
            at = self.file.find(data, TABLE)
            while at >= 0:
                if not all(known[at : at + len(data)]):
                    self.colors.append([at, va, len(colors) - 1])
                    known[at : at + len(data)] = b"\1" * len(data)
                at = self.file.find(data, at + 2)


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

    # ---- Copies and words ----------------------------------------------------
    def target(self):
        """The reference's whole image, with his file and code in it."""

        from mkmszr.fighter_import import fighter_build

        out = bytearray(self.made.rom[: len(self.clean)])
        out[FILE : FILE + FILE_SIZE] = self.file
        self.tiers = [(at, old) for at, (old, _) in fighter_build.tier_edits(self.clean, self.description.tiers).items()]
        for at, old in self.tiers:  # the player's order of powers decides
            out[at : at + 4] = old.to_bytes(4, "big")
        return bytes(out)

    def rest(self, known):
        """Whatever the pictures and colors don't explain."""

        from mkmszr.fighter_import import sound

        out, clean = self.target(), self.clean
        bank = sound.MktSoundBank(self.mkt)
        sources = {("GAME", 0): clean, ("DONOR", 0): self.mkt, ("SOUNDS", 0): bank.ctl}
        for number in range(len(bank.defs) // 16):  # the notes of each event are packed by themselves
            try:
                sources["TRACK", number] = b"".join(row.track for row in bank.tracks(number))
            except (ValueError, zlib.error):
                continue
        self.finder = finder = Finder(sources)
        skip = bytearray(len(clean))
        skip[FILE : FILE + FILE_SIZE] = known
        skip[FILE + TABLE : FILE + self.body_end] = b"\1" * (self.body_end - TABLE)
        # The part for pictures is blank before anything goes into it.
        blank = range(FILE + self.body_end, FILE + FILE_END)
        changed = [i for i in range(len(clean))
                   if (out[i] != 0xFF if i in blank else out[i] != clean[i]) and not skip[i]]
        finder.ask([bytes(out[i : i + SHARED]) for i in changed])
        words = set()
        i = 0
        while i < len(changed):
            at = changed[i]
            best = (0, None, 0)
            here = bytes(out[at : at + SHARED])
            for name, p in finder.find(here):
                data, n = sources[name], SHARED
                while p + n < len(data) and at + n < len(out) and out[at + n] == data[p + n] and not skip[at + n]:
                    n += 1
                if n > best[0]:
                    best = (n, name, p)
            if best[0]:
                n, (kind, number), p = best
                self.copies.append([at, kind, number << 16 | p if kind == "TRACK" else p, n])
                while i < len(changed) and changed[i] < at + n:
                    i += 1
            else:
                words.add(at & ~3)
                i += 1
        run = None
        for at in sorted(words):
            if run and at == run[0] + 4 * len(run[1]) and len(run[1]) < 0xFFFF:
                run[1].append(be32(out, at))
            else:
                run = (at, [be32(out, at)])
                self.words.append(run)
        self.out = out

    def check_own(self):
        """No word run holds what one of the two games has."""

        runs = []
        for at, words in self.words:
            data = b"".join(w.to_bytes(4, "big") for w in words)
            runs += [(at + i, data[i : i + OWN]) for i in range(len(data) - OWN + 1)]
        self.finder.ask([run for _, run in runs])
        for at, run in runs:
            if len(set(run)) > 2 and any(self.finder.find(run)):
                raise SystemExit(f"{self.name}: words at 0x{at:X} are the games' own: {run.hex()}")

    # ---- C -------------------------------------------------------------------
    def text(self):
        import hashlib

        from mkmszr.fighter_import import fighter_build

        d, name = self.description, self.name.replace("-", "_")
        out = [f"/* {d.display_name}. Written by recipe.py; see there. */"]

        def table(kind, label, rows, line):
            out.append(f"static const {kind} {name}_{label}[] = {{")
            for row in rows:
                out.append("    " + line(row) + ",")
            out.append("};")

        def numbers(kind, label, values, per, form="{:#x}"):
            out.append(f"static const {kind} {name}_{label}[] = {{")
            for i in range(0, len(values), per):
                out.append("    " + ", ".join(form.format(v) for v in values[i : i + per]) + ",")
            out.append("};")

        table("FighterMap", "maps", self.maps, lambda m: "{{" + ", ".join(map(str, m)) + "}}")
        table("FighterFrame", "frames", self.frames, lambda f: "{" + ", ".join(
            [hex(f[0]), hex(f[1])] + [str(v) for v in f[2:]]) + "}")
        numbers("uint8_t", "order", self.seen["order"], 24, "{}")
        table("FighterArt", "art", sorted(self.art), lambda a: "{" + ", ".join(
            [hex(FILE + a[0]), "ART_" + a[1], hex(a[2]), hex(a[3])] + [str(v) for v in a[4:]]) + "}")
        table("FighterColors", "colors", sorted(self.colors), lambda c: f"{{{FILE + c[0]:#x}, {c[1]:#x}, {c[2]}}}")
        table("FighterCopy", "copies", self.copies, lambda c: f"{{{c[0]:#x}, COPY_{c[1]}, {c[2]:#x}, {c[3]:#x}}}")
        stream = []
        for at, words in self.words:
            stream += [at, len(words), *words]
        numbers("uint32_t", "words", stream + [0], 10)
        layers, icons = [], []
        for look, note, outline in self.icons:
            if note is None:
                icons.append(f"{{.look = {look}}}")
                continue
            cx, cy, r, inner, outer = note["glow"]
            first = len(layers)
            for layer in note["layers"]:
                kind, rel, dictionary, flip = self.icon_source(layer["frame"])
                layers.append(f"{{ART_{kind}, {flip}, {layer['outline']}, {layer['skip']}, {rel:#x}, {dictionary:#x}, "
                              f"{self.icon_palette(layer['palette']):#x}, {layer['x']}, {layer['y']}, {layer['shade']!r}}}")
            rgb = lambda c: c[0] << 16 | c[1] << 8 | c[2]
            icons.append(f"{{{look}, {first}, {len(layers) - first}, {{{note['size'][0]}, {note['size'][1]}}}, "
                         f"{float(cx)}, {float(cy)}, {float(r)}, {rgb(inner):#x}, {rgb(outer):#x}, "
                         f"{{{note['crop'][0]}, {note['crop'][1]}, {note['crop'][2]}}}, "
                         f"{'NO_OUTLINE' if outline is None else hex(outline)}}}")
        table("IconLayer", "layers", layers, str)
        table("IconPlan", "icons", icons, str)
        help_rows = []
        for slot in self.powers():
            spec = d.help[slot]
            stock = self.stock_help()
            groups = stock[len(help_rows)] if spec == "stock" else () if spec == "empty" else tuple(map(tuple, spec))
            lines = [line for group in groups for line in group]
            same = [i for i, own in enumerate(stock) if lines == [line for group in own for line in group]]
            if same:  # the game's own text: the number of its power, then the lines in each group
                help_rows.append(f'"={same[0]}{"".join(str(len(g)) for g in groups)}"')
            elif spec == "empty":
                help_rows.append('"--"')
            else:
                help_rows.append('"' + "|".join("/".join(group) for group in spec) + '"')
        table("char *const", "help", help_rows, str)
        entries = [int(str(e), 0) for e in d.outfit["entries"]]
        digest = hashlib.sha256(bytes(self.out[FILE : FILE + FILE_SIZE])).digest()[:8]
        tier = [(at, fighter_build.lower_special.GATES[slot] - fighter_build.VA_TO_ROM)
                for (at, _), slot in zip(self.tiers, d.tiers.values(), strict=True)] or [(0, 0)]
        assert len(tier) == 1
        out += [
            f"static const Fighter {name} = {{",
            f"    .title = \"{d.display_name}\", .donor = {d.donor_fighter_id}, .merge = {self.seen['merge']},",
            f"    .groups = {len(self.seen['groups'])}, .body = {FILE + self.body_at:#x}, .body_end = {FILE + self.body_end:#x},",
            f"    .code_size = {len(self.made.payload):#x},",
            f"    .sum = {int.from_bytes(digest, 'big'):#x}, .tier = {{{tier[0][0]:#x}, {tier[0][1]:#x}}},",
            f"    .clothes = {{{{{', '.join(map(hex, entries))}}}, {len(entries)}, OWN_{d.outfit['own'].upper()}}},",
        ]
        for label in ("maps", "frames", "art", "colors", "copies"):
            out.append(f"    .{label} = {name}_{label}, .{label}_count = "
                       f"sizeof {name}_{label} / sizeof *{name}_{label},")
        out += [f"    .order = {name}_order, .words = {name}_words, .layers = {name}_layers, .icons = {name}_icons,",
                f"    .help = {name}_help}};", ""]
        return "\n".join(out)

    def stock_help(self):
        from mkmszr.fighter_import.power_help import read_help

        return read_help(self.clean)

    def product(self):
        """The whole image as the reference leaves it, with icons, help and tiers: for a comparison."""

        from mkmszr.fighter_import import fighter_build, fighter_help

        out, d = bytearray(self.out), self.description
        for at, (_, now) in fighter_build.tier_edits(self.clean, d.tiers).items():
            out[at : at + 4] = now.to_bytes(4, "big")
        for at, data in fighter_help.edits(bytes(out), self.clean, d.help).items():
            out[at : at + len(data)] = data
        for i in range(len(out)):
            if self.iconed[i] != self.clean[i]:
                out[i] = self.iconed[i]
        return bytes(out)

    def powers(self):
        from mkmszr.patches.power_order import POWER_NAMES

        return POWER_NAMES


def voices(clean, mkt, folder):
    """The clean image with "Toasty!" and each voice of Temple's opening."""
    from mkmszr.donors import extract_temple_intro_audio_assets, extract_toasty_assets
    from mkmszr.patches import toasty_constants as t
    from mkmszr.patches.base import PatchContext
    from mkmszr.patches.temple_intro_audio import AUDIO1_POOL, AUDIO2_POOL, TempleIntroAudioPatch, select_temple_intro_audio
    from mkmszr.rom import RomImage

    heard, opening = extract_toasty_assets(mkt), extract_temple_intro_audio_assets(mkt)
    pool, left, number = AUDIO1_POOL + AUDIO2_POOL, set(range(11)), 0
    while left:
        seed = f"{number:016X}"
        number += 1
        voice = pool.index(select_temple_intro_audio(seed)[1])
        if voice not in left:
            continue
        left.remove(voice)
        rom = RomImage.from_bytes(clean)
        part, wave = bytearray(heard.audio_subpatch), bytearray(heard.audio_wave)
        part[10:12] = (533).to_bytes(2, "big")
        wave[:4] = (t.TOASTY_AUDIO_ROM - 0x9B0650).to_bytes(4, "big")
        for at, data in ((t.SUBPATCH_608_ROM, part), (t.WAVE_533_ROM, wave), (t.PRED_533_ROM, heard.audio_predictor),
                         (t.EVENT_52_PATCH_ROM, t.TOASTY_EVENT_52_PATCH), (t.TOASTY_AUDIO_ROM, heard.audio_sample)):
            rom.write_bytes(at, bytes(data))
        TempleIntroAudioPatch(opening).apply(rom, PatchContext(seed))
        (Path(folder) / f"voice-{voice}.z64").write_bytes(bytes(rom.data))
        print(f"voice {voice}: seed {seed}")


def main():
    args, images = sys.argv[1:], None
    if args[0] == "--images":
        images, args = args[1], args[2:]
    reference, clean, mkt, *names = args
    sys.path.insert(0, str(Path(reference) / "src"))
    clean, mkt = Path(clean).read_bytes(), Path(mkt).read_bytes()
    for name in names or FIGHTERS:
        r = Recipe(clean, mkt, name)
        r.build()
        r.body()
        known = bytearray(FILE_SIZE)
        r.pictures(known)
        r.palettes(known)
        r.rest(known)
        r.check_own()
        text = r.text()
        (HERE / f"{name.replace('-', '_')}.inc").write_text(text)
        if images:
            (Path(images) / f"{name}.z64").write_bytes(r.product())
        print(f"{name}: {len(r.frames)} frames, {len(r.art)} pictures, {len(r.copies)} copies, "
              f"{sum(len(w) for _, w in r.words)} words, {len(text)} characters")
    if images:
        voices(clean, mkt, images)


if __name__ == "__main__":
    main()
