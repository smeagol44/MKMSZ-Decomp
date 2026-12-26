#!/usr/bin/env python3
"""Write the mechanical part of a fighter's template from a plan.

The Trilogy image keeps every fighter in the same form: a table of 0x4B states
that all of them have, a second table for what only he does, his pictures, his
colors, his combos and his sounds. A plan (plans/ID.json) says what a machine
can't know: which of his scripts belong to which move, what the numbers of his
sounds mean, and how a move is to be described. From both this tool writes
animations.json, art.json, effects.json, sounds.json, import.json, and the
powers, combos, voices and outfit in character.json. Moves, projectiles and
reactions are written by hand, as docs/soul.md describes.

    roster.py REFERENCE CLEAN.z64 MKT.z64 [fighter ...]

REFERENCE is a checkout of the MKMSZ-Randomizer, whose readers of the image are
used here. Only a developer needs this; a template holds nothing of either game.

A plan names scripts like this: "1:9/4" is phase 4 of entry 9 of his second
table, "1:9" all of its phases. "0+1" joins phases, "~" behind one reverses it,
"!" takes what is drawn over him, "[1:3]" a part, and "@2" behind everything loops to picture 2.
"recolor" lists, by palette, those that the donor shows in other colors than his.
"^1:9/0,2" keeps what the donor draws over him, with "#0x1234" for its colors.
"clothes" are the first and the last of the body's colors that an outfit changes.
"0x1234" in place of "1:9" is a script by its place, "fx:4" one of the effects
that all fighters share.
"""

import json
import re
import sys
from pathlib import Path

from recipe import HERE, PRESSES, PRIMARY, VOICES, Recipe, be32, text

PLANS = HERE / "plans"
STANCE, DUCK, DUCK_TURN, DUCK_LOW_KICK, HIGH_PUNCH, LOW_PUNCH, COMBO, FALL, THROW = 0, 4, 5, 10, 14, 15, 16, 30, 35
FLIPPED, RUN = 0x47, 0x4A
SPECIAL = {HIGH_PUNCH, LOW_PUNCH, COMBO, FALL, THROW}
# Words of a script: how many follow, and what they are here.
FOLLOW = {0: 0, 1: 1, 2: 0, 3: 1, 4: 1, 5: 1, 6: 1, 7: 1, 8: 2, 9: 0, 10: 1, 11: 1, 12: 0, 13: 0, 14: 0, 15: 2}
ANOTHERS = 8
# Strikes of a combo by meaning; the numbers are the same in both games but for these.
STRIKES = {0: "hit", 1: "stumble", 2: "knockback", 4: "knockback", 5: "uppercut", 0xB: "stumble", 0xD: "uppercut",
           0x12: "knockback", 0xC: 7}
WHEN = {1: "away", 3: "toward", 4: "down", 6: "up"}
NEVER, KNOCKBACK_DAMAGE = 7, 10
ROOTS = {"high-punch": 0x800A8EB0, "high-kick": 0x800A8F28}
RAM = 0x80000000
GROUNDS = 0xA3620
POWERS = ("ice-blast", "slide", "directional-ice", "air-ice-blast", "ice-clone", "ice-shatter", "super-slide",
          "freeze-on-contact", "polar-blast")
MOST_COMBOS = 4  # as many states has the game room for


def rgb(color):
    return tuple(((color >> s & 31) * 255 + 15) // 31 for s in (0, 5, 10))


def hexed(c):
    return "#%02x%02x%02x" % tuple(int(v) for v in c)


class Fighter:
    def __init__(self, clean, mkt, name):
        from mkmszr.fighter_import import body_build, effects
        from mkmszr.fighter_import.mkt_fighter import MktRom

        self.clean, self.mkt, self.name = clean, mkt, name
        self.plan = json.loads((PLANS / f"{name}.json").read_text())
        self.id = self.plan["fighter"]
        self.donor = body_build.Donor(mkt, self.id)
        self.table = [self.donor.table0, MktRom(mkt).table1(self.id)]
        self.palette_at = be32(mkt, 0xA3660 + 4 * self.plan.get("palette_of", self.id))
        self.colors = effects.mkt_palette(mkt, self.palette_at)
        self.sprites, self.names, self.maps, self.shift = {}, {}, [], {}
        self.pictures, self.palettes, self.recolor = {}, {}, None

    def word(self, at):
        return self.donor.m32(at)

    # ---- Scripts ---------------------------------------------------------------
    def read(self, at, most=8):
        """A script as phases. A phase is a list of (place, kind, value)."""

        starts = set(self.donor.table0)
        phases, phase, held = [], [], False
        inlined = False
        for _ in range(400):
            v = self.word(at)
            if v >= 0x10 or v < 0:
                phase.append((at, "helper" if held else "frame", v))
                held = False
                at += 4
            elif v == 0:
                phases.append(phase)
                phase = []
                at += 4
                if at in starts or len(phases) >= most:
                    break
            else:
                n = self.word(at + 4)
                if v == 1:
                    seen = {p for ph in [*phases, phase] for p, *_ in ph}
                    if n not in seen and not inlined:  # goes on in a script of another state
                        at, inlined = n, True
                        continue
                    phase.append((at, "go", n))
                    phases.append(phase)
                    phase = []
                    break
                if v == 2:
                    phase.append((at, "flip", 0))
                elif v in (3, 4):
                    n = n >> 16 if v == 4 else n & 0xFFFF
                    phase.append((at, "move", (n ^ 0x8000) - 0x8000))
                elif v == 5:
                    phase.append((at, "quick", n))
                elif v == ANOTHERS and n == self.id:
                    at = self.word(at + 8)
                    continue
                elif v == 11:
                    phase.append((at, "create", n))
                held |= v in (12, 14)
                at += 4 + 4 * FOLLOW.get(v, 0)
        if phase:
            phases.append(phase)
        return phases

    def sprite(self, rel, name, over=None):
        """The name of a picture of him; the first state to show it names it."""

        low = self.plan.get("lower", {}).get(name, 0)
        key = (rel, over, low) if low else (rel, over)
        if key in self.names:
            return self.names[key]
        frame = self.donor.frame(rel)
        count = sum(n.rsplit("-", 1)[0] == name for n in self.names.values())
        self.names[key] = f"{name}-{count + 1}"
        row = {"frame": hex(rel)}
        if self.recolor is None:
            self.recolor = {r: int(at, 16) for at, refs in self.plan.get("recolor", {}).items() for ref in refs for p in self.reference(ref)[0] for r in p}
        if rel in self.recolor:
            row["map"] = self.nearest(self.recolor[rel])
        elif frame.get("own_palette"):
            row["map"] = self.nearest(frame["own_palette"])
        if over is not None:
            row |= {"over": hex(over[0]), "over_map": self.nearest(over[1])}
        if rel in self.shift:
            row["shift"] = self.shift[rel]
        if low:
            row["lower"] = low
        self.sprites[self.names[key]] = row
        return self.names[key]

    def nearest(self, palette):
        """Another palette in his body's colors, as the number of a map."""

        from mkmszr.fighter_import import effects

        far = lambda a, b: sum((x - y) ** 2 for x, y in zip(rgb(a), rgb(b), strict=True))
        own = range(1, len(self.colors))
        row = [0] + [min(own, key=lambda i: far(self.colors[i], c)) for c in effects.mkt_palette(self.mkt, palette)[1:]]
        if row not in self.maps:
            self.maps.append(row)
        return self.maps.index(row)

    def state(self, name, phases):
        """What a state shows, with the game's own commands."""

        spots = {p: (i, k) for i, ph in enumerate(phases) for k, (p, *_) in enumerate(ph)}
        kept = [[t for t in ph if t[1] not in ("helper", "create")] for ph in phases]
        spots = {p: (i, k) for i, ph in enumerate(kept) for k, (p, *_) in enumerate(ph)}
        out = []
        for i, phase in enumerate(kept):
            row = []
            for _, kind, v in phase:
                if kind == "frame":
                    row.append(self.sprite(v, name))
                elif kind == "quick":
                    row.append({"quick": self.sprite(v, name)})
                elif kind == "go":
                    p, k = spots.get(v, (i, 0))
                    row.append({"loop": k} if p == i else {"go": [name, p, k]})
                elif kind == "flip":
                    row.append({"do": "flip"})
                elif v:
                    row.append({"move": v})  # the Trilogy counts here in what Mythologies counts by halves
            if row:
                out.append(row)
        return out

    def shown(self, script):
        """Only the pictures of a script, by phase, as (picture, picture on top)."""

        out, over = [], None
        for phase in self.read(script):
            row = []
            for _, kind, v in phase:
                if kind in ("frame", "quick"):
                    row.append((v, over))
                elif kind == "create":  # its colors are those of the first picture
                    over = (v, self.donor.frame(v)["own_palette"] or self.palette_at)
                elif kind == "helper":
                    over = (v, over[1])
                    if row or out:
                        row.append((row[-1][0] if row else out[-1][-1][0], over))
            out.append(row)
        return [p for p in out if p]

    def reference(self, ref):
        """Pictures by phase of what a plan names, and where it loops."""

        whole, _, loop = ref.partition("@")
        where, _, phases = whole.partition("/")
        if where.startswith("fx:"):
            return [self.effect_list(int(where[3:]))], None
        if where.startswith("0x"):
            at, bounded = int(where, 16), True
        else:
            table, index = where.split(":")
            at, bounded = self.table[int(table)][int(index, 0)], False
        got, rows = self.frames_of(at), []
        for part in phases.split(",") if phases else [str(i) for i in range(len(got) if not bounded else 1)]:
            row = []
            for one in part.split("+"):
                n, over, back, a, b = re.fullmatch(r"(\d+)(!?)(~?)(?:\[(\d*):(\d*)\])?", one).groups()
                frames = [v for _, kind, v in self.read(at, 24)[int(n)] if kind in ("create", "helper")] if over else got[int(n)]
                frames = frames[int(a or 0) : int(b) if b else None]
                row += frames[::-1] if back else frames
            rows.append(row)
        return rows, int(loop) if loop else None

    def covered(self, ref):
        """The same as (picture, picture on top), whose palette may follow a "#"."""

        ref, _, colors = ref.partition("#")
        where, _, phases = ref.partition("/")
        table, index = where.split(":")
        got, rows = self.shown(self.table[int(table)][int(index, 0)]), []
        for part in phases.split(","):
            n, a, b = re.fullmatch(r"(\d+)(?:\[(\d*):(\d*)\])?", part).groups()
            rows.append([(r, (o[0], int(colors, 16)) if o and colors else o) for r, o in got[int(n)][int(a or 0) : int(b) if b else None]])
        return rows, None

    def frames_of(self, at):
        out = []
        for phase in self.read(at, 24):
            row = [v for _, kind, v in phase if kind in ("frame", "quick")]
            out.append(row)
        return out

    # ---- His states ---------------------------------------------------------------
    def animations(self):
        table, out = self.table[0], {}
        own = self.plan.get("states", {})
        self.recentre()
        for i, name in enumerate(PRIMARY):
            if name == "-" or i in SPECIAL:
                if i in (HIGH_PUNCH, LOW_PUNCH):
                    out[name] = self.state(name, self.read(table[i]))
                elif i == COMBO:
                    self.combo_states(out)
                elif i == FALL:
                    self.fall(out)
                elif i == THROW:
                    self.throw(out)
                continue
            out[name] = self.state(name, self.read(table[i]))
        self.tails(out)
        duck, turn, kick = (self.shown(table[i])[0] for i in (DUCK, DUCK_TURN, DUCK_LOW_KICK))
        slide = [duck[0], turn[0], kick[-1]]
        out["slide"] = [[self.sprite(r, "slide", o) for r, o in slide]]
        punch = [f for f in out["low-punch"][0] if isinstance(f, str)]
        out["pickup"] = [[punch[0], punch[1], punch[1], punch[2], punch[2]]]
        out["run"] = [[self.sprite(r, "run", o) for r, o in self.shown(table[RUN])[0]] + [{"loop": 0}]]
        first = out["run"][0][:-1]
        out["run-start"] = [(first * 6)[:6] + [first[0], {"loop": 1}]]
        out["flipped"] = [[self.sprite(r, "flipped", o) for r, o in self.shown(table[FLIPPED])[self.plan.get("flipped", 0)]]]
        for name, ref in own.items():
            out[name] = self.told(name, ref)
        for name, ref in self.plan.get("scripts", {}).items():
            out[name] = self.told(name, ref)
        return out

    def told(self, name, ref):
        if isinstance(ref, list):  # several places joined to one animation
            return [phase for one in ref for phase in self.told(name, one)]
        if ref.startswith("^"):  # with what is drawn over him
            rows, loop = self.covered(ref[1:])
        else:
            rows, loop = self.reference(ref)
            rows = [[(r, None) for r in row] for row in rows]
        out = [[self.sprite(r, name, o) for r, o in row] for row in rows]
        if loop is not None:
            out[-1].append({"loop": loop})
        return out

    def tails(self, out):
        """The ways back from a punch and into the other one: the game's own
        scripts have them, the donor's have not."""

        high, low = ([[f for f in p if isinstance(f, str)] for p in out[n]] for n in ("high-punch", "low-punch"))
        a, b, c, d = high[0], high[1], low[0], low[1]
        out["high-punch"] = out["high-punch"][:3] + [[a[1], a[0]], [b[2]], [b[0], d[2], {"go": ["low-punch", 1, 2]}],
                                                     [b[1], c[2], {"go": ["low-punch", 0, 2]}]]
        out["low-punch"] = out["low-punch"][:3] + [[c[2], c[1]], [b[2]], [d[1], d[2], {"go": ["high-punch", 1, 2]}],
                                                   [d[1], b[1], {"go": ["high-punch", 0, 2]}]]

    def combo_states(self, out):
        for i, slot in enumerate(self.combo_slots()):
            name = "combo" + (f"-{i + 1}" if i else "")
            out[name] = self.state(name, self.read(self.table[slot >> 7][slot & 0x7F], 23))

    def fall(self, out):
        """A fall ends flat: some fall once more from the ground, and the game
        holds the first picture after the fall."""

        falling, landing = self.shown(self.table[0][FALL])[:2]
        rows = [self.sprite(r, "knockdown", o) for r, o in falling]
        out["knockdown"] = [rows]
        flat = self.sprite(landing[-1][0], "lying")
        out["lying"] = [[flat]]
        out["long-fall"] = [[rows[-1]] * 8 + [{"loop": 0}]]
        # The game's own fighter stays on his knees for three seconds. Whoever
        # falls has to have reached the ground by then: he would hang there.
        dead = (rows + [flat] * 5)[:5]
        out["death"] = [dead + [{"rate": 5}, flat, {"rate": 3}] + [flat] * 4, [flat]]

    def throw(self, out):
        """The game's throw has 2, 5 and 2 pictures; his are spread over them."""

        phases, mode = self.shown(self.table[0][THROW]), self.plan.get("throw", "played")
        spread = lambda src, n: [src[round(i * (len(src) - 1) / (n - 1))] for i in range(n)]
        stance = self.shown(self.table[0][STANCE])[0][0]
        if mode == "played":  # the first two phases without the first picture, then back
            lead = spread((phases[0] + phases[1])[1:], 7)
            rows = [lead[:2], lead[2:], [lead[-1], stance]]
        elif mode == "all":  # everything but the last phase, which is the way back
            lead = spread([f for p in phases[:-1] for f in p], 7)
            rows = [lead[:2], lead[2:], spread(phases[-1], 2)]
        else:
            rows = [[(r, None) for r in row] for row in self.reference(mode)[0]]
            rows = [spread(rows[0], 2), spread(rows[1], 5), [rows[1][-1], stance]]
        out["throw"] = [[self.sprite(r, "throw", o) for r, o in row] for row in rows]

    def recentre(self):
        """The game turns him around his place in the middle of a somersault, so
        that has to be his middle. Some stand far behind it."""

        from mkmszr.fighter_import import body_build

        done = {}
        for i in (PRIMARY.index("forward-flip"), PRIMARY.index("back-flip")):
            frames = [r for r in dict.fromkeys(r for p in self.shown(self.table[0][i]) for r, _ in p) if r not in done]
            if not frames:
                continue
            far = sum(body_build.visual_centre(self.donor.frame(r)) for r in frames) / len(frames)
            for r in frames:
                done[r] = round(far) if abs(far) > body_build.SOMERSAULT_TOLERANCE else 0
        self.shift = {r: s for r, s in done.items() if s}

    # ---- Combos -------------------------------------------------------------------
    def options(self, at, depth=0):
        """What may follow a strike: records of 16 bytes, up to one with a mark."""

        out = []
        for _ in range(8):
            r = self.mkt[at - RAM : at - RAM + 16]
            after = be32(r, 12)
            # One that ends in code starts a special move; the game can't do that.
            into_move = after >= RAM and not 0x800A0000 <= after < 0x800C0000
            if r[9] != NEVER and not into_move and depth < 8:
                row = {"r": r, "then": self.options(after, depth + 1) if after >= RAM else [], "wait": 0 if after >= RAM else after}
                out.append(row)
            if r[0] & 0x80:
                break
            at += 16
        return out

    def combo_trees(self):
        if not hasattr(self, "trees"):
            of = self.plan.get("combos_of", self.id)
            self.trees = {n: self.options(be32(self.mkt, t - RAM + 4 * of)) for n, t in ROOTS.items()}
        return self.trees

    def combo_slots(self):
        """The scripts for combos that his strings name: from 0x80 on they are
        those of the second table."""

        slots = []

        def walk(rows):
            for row in rows:
                for high in (row["r"][2], row["r"][6]):
                    if (high & 0x80 or high == COMBO) and high not in slots:
                        slots.append(high)
                walk(row["then"])

        for rows in self.combo_trees().values():
            walk(rows)
        return slots[:MOST_COMBOS]

    def combos(self):
        slots, seen = self.combo_slots(), set()

        def state(high, phase):
            if high not in slots:
                return [PRIMARY[high], phase]
            i = slots.index(high)
            return ["combo" + (f"-{i + 1}" if i else ""), phase]

        def rows(options):
            out = []
            for o in options:
                r = o["r"]
                strike = STRIKES.get(r[8], r[8])
                seen.add(strike)
                press = PRESSES[r[5] & 15]
                if press == "block":  # the game's strings know only punches and kicks
                    press = "low-punch"
                row = {"press": press, "within": r[1], "hit": state(r[2], r[3]), "rate": r[4],
                       "recover": state(r[6], r[7]), "strike": strike}
                if r[9] in WHEN:
                    row["when"] = WHEN[r[9]]
                if o["then"]:
                    row["then"] = rows(o["then"])
                else:
                    row["wait"] = o["wait"] or 14
                out.append(row)
            # The game takes the first that fits, so the one with a direction goes before the one without.
            first = [row["press"] for row in out]
            return sorted(out, key=lambda row: (first.index(row["press"]), "when" not in row))

        out = {n: rows(t) for n, t in self.combo_trees().items() if t}
        if "knockback" in seen:
            out["knockback_damage"] = KNOCKBACK_DAMAGE
        return out

    # ---- Pictures of moves -----------------------------------------------------------
    def effect_list(self, number):
        from mkmszr.fighter_import import mkt_effects

        fx = mkt_effects.read(self.mkt, number, self.plan.get("effect_places", {}).get(str(number)))
        out, at = [], fx.animation - RAM
        while v := be32(self.mkt, at):
            out.append(v)
            at += 4
        return out

    def picture(self, word, name, origin=None, mirror=False):
        """One picture that isn't his body: his own, or one that all share."""

        if word >= RAM:
            at = word - RAM
            if be32(self.mkt, at + 4) == 0:
                at = be32(self.mkt, at) - RAM
            row = {"shared": hex(at), "pairs": hex(self.pairs(at))}
            colors = be32(self.mkt, at + 12)
        elif self.donor.is_shape(word) or self.donor.is_frame(word):
            row, colors = {"frame": hex(word)}, self.word(self.word(word) + 12)
        else:
            row, colors = {"part": hex(word)}, self.word(word + 12)
        if mirror:
            row["mirror"] = True
        if origin:
            row["origin"] = origin
        for have, old in self.pictures.items():
            if old == row:
                return have, colors
        count = sum(n.rsplit("-", 1)[0] == name for n in self.pictures)
        made = f"{name}-{count + 1}"
        self.pictures[made] = row
        return made, colors

    def pairs(self, at):
        """The table of pairs that a shared picture was packed with."""

        from mkmszr.fighter_import import effects

        if self.mkt[be32(self.mkt, at) - RAM] & 0x3F not in (14, 19, 22, 23, 24):
            return 0xCCA88
        own = self.mkt.find(self.donor.dictionary[:0x100])
        count = be32(self.mkt, be32(self.mkt, at + 12) - RAM)
        for place in (0xCCA88, own):
            frame = effects.mkt_frame(self.mkt, at + RAM, self.mkt[place : place + 0x100])
            if max(frame.indices, default=0) < count:
                return place
        return 0xCCA88

    def color_of(self, name, told, found):
        """The palette of an art: what the plan says, or what its picture names."""

        if told and told != "body":
            at = int(told, 16)
        else:
            at = found if not told and RAM <= found < 0x80400000 else self.palette_at
        self.palettes[name] = hex(at & 0xFFFFFF)

    def drawn(self, spec, name, key="flight"):
        """Rows of an art: [picture, steps], from a list of scripts or pictures."""

        rows, found = [], 0
        refs = spec[key] if isinstance(spec[key], list) else [spec[key]]
        steps = spec.get("steps" if key == "flight" else f"{key}_steps", 2)
        origin = spec.get("origin" if key in ("flight", "tension") else f"{key}_origin")
        for ref in refs:
            words = [int(ref[1:], 16)] if ref.startswith("#") else [w for row in self.reference(ref)[0] for w in row]
            for w in words:
                made, colors = self.picture(w, name, origin, spec.get("mirror", False))
                found = found or colors
                rows.append([made, steps])
        return rows, found

    def arts(self):
        arts, effects = {}, {}
        for name, spec in self.plan.get("art", {}).items():
            flight, found = self.drawn(spec, name)
            self.color_of(name, spec.get("palette"), found)
            row = {"palette": name, "flight": flight}
            if "loop" in spec:
                row["loop"] = spec["loop"]
            if "held" in spec:
                row["held"] = [r[0] for r in self.drawn(spec, f"{name}-held", "held")[0]]
            if "tension" in spec:
                row["tension"] = self.drawn(spec, f"{name}-taut", "tension")[0]
            if "impact" in spec:
                rows, found = self.drawn(spec, f"{name}-hit", "impact")
                self.color_of(f"{name}-hit", spec.get("impact_palette"), found)
                row |= {"impact_palette": f"{name}-hit", "impact": rows}
            arts[name] = row
        for name, spec in self.plan.get("effects", {}).items():
            rows, found = self.drawn(spec | {"flight": spec["frames"]}, name)
            self.color_of(name, spec.get("palette"), found)
            effects[name] = {"palette": name, "frames": [r[0] for r in rows], "steps": spec.get("steps", 2),
                             "reserve": spec.get("reserve", 16)}
            effects[name] |= {k: spec[k] for k in ("keep", "drift") if k in spec}
        return arts, effects

    # ---- Sounds --------------------------------------------------------------------------
    @staticmethod
    def sound(bank, name, event):
        """An event of the donor as a sound of a package, and the recordings that it needs."""

        layers, waves, tracks = [], {}, bank.tracks(event)
        for i, one in enumerate(tracks[:4]):
            file = name if i == 0 else f"{name}-{i + 1}"
            waves[file] = int.from_bytes(one.subpatch[10:12], "big")
            notes, volume, rate, pitch = Recipe.notes(one.track)
            row = {"wave": f"sounds/{file}.wav", "level": one.subpatch[1]}
            if volume != 127:
                row["volume"] = volume
            if pitch:
                row["pitch"] = pitch
            if len(tracks) > 1 or len(notes) > 1:
                row["plays"] = [[round(a / rate, 3), round(n / rate, 3)] for a, n in notes]
            elif notes:
                row["length"] = round(notes[0][1] / rate, 3)
            layers.append(row)
        return (layers[0] if len(layers) == 1 else {"layers": layers}), waves

    def sounds(self):
        from mkmszr.fighter_import import sound, throw_sounds, voices

        bank, out, waves, by_event = sound.MktSoundBank(self.mkt), {}, {}, {}

        def add(name, event):
            if event not in by_event:
                by_event[event] = name
                out[name], used = self.sound(bank, name, event)
                waves.update(used)
            return by_event[event]

        for name, index in self.plan.get("sounds", {}).items():
            add(name, int(index[1:], 0) if isinstance(index, str) else bank.fighter_event(self.id, index))
        throw = {}
        try:
            found = throw_sounds.read(self.mkt, self.id)
            for stage, key in zip(throw_sounds.STAGES, ("reach", "throw", "release"), strict=True):
                if found[stage]:
                    throw[key] = add(f"throw-{key}", bank.fighter_event(self.id, found[stage][0]))
        except ValueError:
            pass
        category, said = voices.voice_set(self.mkt, self.id).category, {}
        for i, group in enumerate(VOICES):
            if category[i] is None:
                continue
            name = f"voice-{group}-{sum(n.startswith(f'voice-{group}') for n in out) + 1}"
            said.setdefault(group, []).append(add(name, category[i]))
        for group, v in said.items():
            said[group] = v[0] if len(set(v)) == 1 else v[:2] if v == v[:2] * (len(v) // 2) else v
        return out, waves, throw, said

    # ---- Icons and help ------------------------------------------------------------------
    def folder(self):
        return HERE / self.name

    def moves(self):
        kept = self.folder() / "character.json"
        names = json.loads(kept.read_text()).get("moves", []) if kept.exists() else []
        return {n: json.loads((self.folder() / "moves" / f"{n}.json").read_text()) for n in names}

    def icon(self, layers, trail=False):
        """His picture on a glow of his color, and what he throws beside it."""

        glow = tuple(int(self.plan["color"][i : i + 2], 16) for i in (1, 3, 5))
        poses = []
        for name, shade in layers:
            if name in self.sprites:
                f = self.donor.frame(int(self.sprites[name]["frame"], 16))
                poses.append(({"frame": self.sprites[name]["frame"], "palette": hex(self.palette_at & 0xFFFFFF)}, f, shade))
        if not poses:
            return None
        _, f, _ = poses[-1]
        side = max(72, min(124, round(max(f["h"] * 0.8, f["w"] * 0.9))))
        rows = [f["padded"][y * f["stride"] : y * f["stride"] + f["w"]] for y in range(min(side, f["h"]))]
        xs = [x for row in rows for x, v in enumerate(row) if v]
        middle = (min(xs) + max(xs)) / 2 if max(xs) - min(xs) < side else sum(xs) / len(xs)
        left, top = round(side / 2 - middle), 5 if f["h"] > side else (side - f["h"]) // 2
        plan = {"size": [side, side], "crop": [0, 0, side], "layers": [],
                "glow": {"at": [side / 2, side / 2], "radius": side / 2, "inner": hexed(c * 0.75 + 40 for c in glow),
                         "outer": hexed(c * 0.16 for c in glow)}}
        if trail:
            for back, shade in ((28, 0.3), (14, 0.55)):
                plan["layers"].append(poses[-1][0] | {"at": [left - back, top], "shade": shade})
        plan["layers"].append(poses[-1][0] | {"at": [left, top], "outline": True})
        return plan

    def icon_of(self, move, arts, animations, shots):
        """The picture of a move: how he stands in it, and what he throws."""

        told, pose, thrown = self.plan.get("icons", {}).get(move["power"]), None, None

        def walk(steps):
            nonlocal pose, thrown
            for s in steps:
                if s["do"] in ("animate", "show", "sink", "rise") and "animation" in s and pose is None:
                    row = [f for f in animations[s["animation"]][s.get("phase", 0)] if isinstance(f, str)]
                    pose = row[min(s["frame"], len(row) - 1)] if "frame" in s else row[-1]
                if s["do"] == "throw" and thrown is None:
                    thrown = shots.get(s["projectile"], {}).get("art")
                for key in ("steps", "hit", "every_step"):
                    if isinstance(s.get(key), list):
                        walk(s[key])

        walk(move.get("program", []))
        if told:
            name, _, frame = told.partition("#")
            row = [f for p in animations[name] for f in p if isinstance(f, str)]
            pose = row[int(frame or 0)]
        plan = self.icon([(pose or "stance-1", 1)])
        if thrown and plan:
            picture = arts[thrown]["flight"][-1][0]
            row = {k: v for k, v in self.pictures[picture].items() if k in ("frame", "part", "shared", "pairs", "mirror")}
            w, h = self.size_of(row)
            side = plan["size"][0]
            plan["layers"].append(row | {"palette": self.palettes[thrown], "at": [max(side - w, side * 5 // 9), max(2, side // 3 - h // 2)],
                                         "outline": True})
        return plan

    def size_of(self, row):
        if "shared" in row:
            word = be32(self.mkt, int(row["shared"], 16) + 4)
        else:
            at = int(row.get("part", "0"), 16) or self.word(int(row["frame"], 16))
            word = self.word(at + 4)
        return word & 0xFFFF, word >> 16

    @staticmethod
    def lines(said, width=19):
        out, line = [], ""
        for word in said.upper().split():
            if line and len(line) + 1 + len(word) > width:
                out.append(line)
                line = word
            else:
                line = f"{line} {word}".strip()
        return [*out, line]

    @staticmethod
    def command_text(c):
        names = [s.replace("-", " ") for s in c.get("sequence", [])]
        press = c.get("press") or c.get("release")
        buttons = [b.replace("-", " ") for b in (press if isinstance(press, list) else [press] if press else [])]
        last = " and ".join(([c["hold"]] if "hold" in c else []) + buttons)
        if "release" in c:
            last = f"hold {last} and let go" if not names else f"let go of {last}"
        return ", ".join([*names, last] if last else names) + "."

    def how(self, move):
        """The command, and that he has to be in the air for it."""
        text = self.command_text(move["commands"][0])
        return f"in the air, {text}" if move.get("only_in_air") or "grab" in move else text

    def powers(self, arts, animations):
        shots = self.folder() / "projectiles.json"
        shots = json.loads(shots.read_text()) if shots.exists() else {}
        plans, powers, about = {}, {}, self.plan.get("about", {})
        by_power = {}
        for name, move in self.moves().items():
            by_power.setdefault(move["power"], []).append((name, move))
        for power in POWERS:
            row = {"icon": "empty", "help": "empty"}
            if power in ("slide", "super-slide") and power not in by_power:
                plans[power] = self.icon([(animations["slide"][0][-1], 1)], power == "super-slide")
                row = {"icon": f"icons/{power}.png", "help": "stock"}
            elif power in by_power:
                first = by_power[power][0][1]
                plans[power] = self.icon_of(first, arts, animations, shots)
                parts = []
                for name, move in by_power[power]:
                    parts += [self.lines(move["title"]), self.lines(self.how(move))]
                    if name in about and len(by_power[power]) < 3:
                        parts.append(self.lines(about[name]))
                row = {"icon": f"icons/{power}.png", "help": parts}
            elif power in self.plan.get("keeps", []):
                row = {"icon": "stock", "help": "stock"}
            powers[power] = row
        return plans, powers

    def outfit(self):
        """The colors of his clothes. The donor keeps those together, and the plan
        has the first and the last. Grey ones have no hue to change: []."""

        first, last = self.plan["clothes"] or (1, 0)
        entries = list(range(first, last + 1))
        r, g, b = rgb(self.colors[(first + last) // 2])
        own = "blue" if b > 0.7 * max(r, g) else "green" if g > r else "red"
        return {"entries": entries, "own": own}

    def ground(self):
        """How far his place lies above the ground: the donor keeps a height for each fighter."""
        return int.from_bytes(self.mkt[GROUNDS + 2 * self.id :][:2], "big")

    # ---- All of it -----------------------------------------------------------------------------
    def write(self):
        folder = self.folder()
        (folder / "moves").mkdir(parents=True, exist_ok=True)
        animations = self.animations()
        arts, effects = self.arts()
        sounds, waves, throw, said = self.sounds()
        plans, powers = self.powers(arts, animations)

        def save(name, value):
            (folder / name).write_text(text(value) + "\n")

        def keep(name, value):
            if not (folder / name).exists():
                save(name, value)

        save("soul.json", {"soul": 1, "id": self.name, "name": self.plan["name"], "game": "mkmsz", "revision": 4})
        save("animations.json", animations)
        save("art.json", arts)
        save("effects.json", effects)
        save("sounds.json", sounds)
        keep("projectiles.json", {})
        keep("reactions.json", {})
        colors = {"body": {"from": hex(self.palette_at & 0xFFFFFF)}} | {n: {"from": v} for n, v in self.palettes.items()}
        save("import.json", {"fighter": self.id, "maps": self.maps, "sprites": self.sprites, "art": self.pictures,
                             "palettes": colors, "sounds": waves, "icons": plans})
        kept = folder / "character.json"
        whole = json.loads(kept.read_text()) if kept.exists() else {"run_rate": 3, "moves": []}
        whole = {"ground": self.ground()} | {k: v for k, v in whole.items() if k != "ground"}
        whole["keeps"] = self.plan.get("keeps", ["spine-rip"])
        whole |= {"powers": powers, "voices": said, "combos": self.combos(), "outfit": self.outfit()}
        if throw:
            whole["throw_sounds"] = throw
        save("character.json", whole)
        print(f"{self.name}: {len(self.sprites)} sprites, {len(self.pictures)} pictures, {len(sounds)} sounds")


def main():
    reference, clean, mkt, *names = sys.argv[1:]
    sys.path.insert(0, str(Path(reference) / "src"))
    clean, mkt = Path(clean).read_bytes(), Path(mkt).read_bytes()
    for name in names or sorted(p.stem for p in PLANS.glob("*.json")):
        Fighter(clean, mkt, name).write()


if __name__ == "__main__":
    main()
