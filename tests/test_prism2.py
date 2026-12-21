"""Media-free checks for Prism II tooling.

The private-media probes run through ``tools/prism_motion.py``,
``tools/prism_engine.py`` and ``tools/prism_world.py`` with --rom and --ps1.
These tests use original synthetic fixtures only."""

from fractions import Fraction
import itertools
import os
import struct
import tempfile
import unittest

import cadence_trace as trace
import gte_model
import prism_interpolate as present
import prism_motion as motion
import prism_textures as images
import prism_world as world


class Presentation(unittest.TestCase):
    STEPS = 400

    @classmethod
    def setUpClass(cls):
        cls.base, cls.sim = present.simulate(cls.STEPS)
        cls.want = present.digest(cls.base)

    def test_step_is_the_measured_draw_pass(self):
        for velocity in (0, 0x100, -0x100, 0x30000, -0x51234, 0x7FFFFF, -0x800000):
            self.assertEqual(present.integrate(velocity), motion.model_step(velocity))

    def test_jump_lasts_the_measured_number_of_dispatches(self):
        self.assertEqual(self.sim.landings[0], 51)   # prism_motion.arc, both executables

    def test_display_rate_cannot_change_the_simulation(self):
        for rate in (24, 30, 60, 75, 120, 144, 240):
            snapshots, frames, view = present.run(rate, self.STEPS)
            self.assertEqual(present.digest(snapshots), self.want, rate)
            self.assertEqual(view.holds, 0)
            self.assertEqual(len(frames), -(-self.STEPS * 2 * rate // 60))

    def test_simulating_at_the_display_rate_does_change_it(self):
        moved, _ = present.simulate(self.STEPS, passes=2)
        self.assertNotEqual(present.digest(moved), self.want)
        short, _ = present.simulate(self.STEPS, cadence=lambda _i: 1)
        self.assertNotEqual([s.pose for s in short], [s.pose for s in self.base])

    def test_poses_are_simulated_poses_and_events_fire_once(self):
        _, frames, view = present.run(144, self.STEPS)
        poses = {s.time: s.pose for s in self.base}
        for _, frame in frames:
            if frame:
                self.assertEqual(frame.pose, poses[int(frame.time) // 2 * 2])
        due = [(name, s.time) for s in self.base for name in s.events]
        self.assertEqual([e[:2] for e in view.fired], due[:len(view.fired)])
        self.assertGreaterEqual(len(view.fired), len(due) - 2)

    def test_warps_are_not_drawn_through(self):
        _, frames, _ = present.run(120, self.STEPS)
        self.assertEqual(present.between_places(frames, self.base), 0)
        _, frames, _ = present.run(120, self.STEPS, cuts=False)
        self.assertGreater(present.between_places(frames, self.base), 0)

    def test_a_late_step_is_held_not_predicted(self):
        slow = lambda i: 4 if i == 50 else 2
        for delay, held in ((2, True), (4, False)):
            snapshots, frames, view = present.run(120, 100, slow, delay)
            self.assertEqual(view.holds > 0, held)
            xs = [f.x for _, f in frames if f and f.cut == 0]
            self.assertEqual(xs, sorted(xs))

    def test_turns_take_the_short_way(self):
        self.assertEqual(present.turn(4090, 6, Fraction(1, 2)), 0)
        self.assertEqual(present.turn(6, 4090, Fraction(1, 2)), 0)


def row(**fields):
    return {**dict.fromkeys(trace.FIELDS, 0), "draw": 1, "state": 2, **fields}


class CadenceLog(unittest.TestCase):
    def test_periods_do_not_depend_on_the_sampling_point(self):
        for first in (0, 1):      # before or after the retrace callback
            extra = [first + i for period in (2, 2, 3, 2, 4, 2) for i in range(period)]
            rows = [row(frame=i, extra=e) for i, e in enumerate(extra)]
            self.assertEqual(trace.periods(rows), {2: 2, 3: 1, 4: 1})

    def test_movement_law(self):
        rows = [row(frame=i, extra=i % 2, vx=0x30000, x=(i // 2) * 0x900) for i in range(20)]
        self.assertEqual(trace.movement(rows), (8, 0, 0))
        rows[10]["x"] += 0x4000
        self.assertEqual(trace.movement(rows), (6, 0, 2))
        rows[10]["x"] -= 0x4900             # not moved yet when sampled, then a double move
        self.assertEqual(trace.movement(rows), (6, 2, 0))

    def missed(self, **second):
        """Ten passes at one velocity. Pass 5 shows no move, the next sample is altered."""
        rows = [row(frame=i, extra=i % 2, vx=0x30000, x=(i // 2) * 0x900) for i in range(20)]
        for r in rows[10:12]:
            r["x"] -= 0x900
        for r in rows[12:14]:
            r.update(second)
        return trace.movement(rows)

    def test_a_split_needs_a_valid_second_sample_at_the_same_velocity(self):
        self.assertEqual(self.missed(), (6, 2, 0))
        self.assertEqual(self.missed(draw=0)[1:], (0, 1))
        self.assertEqual(self.missed(vx=0x20000)[1:], (0, 1))
        self.assertEqual(self.missed(vx=0)[1:], (0, 1))
        # Two valid passes on either side of a velocity change are not one split.
        rows = [row(frame=i, extra=i % 2) for i in range(12)]
        for i, (vx, x) in enumerate(((0x30000, 0), (0x30000, 0), (0x20000, 0),
                                     (0x20000, 0xC00), (0x20000, 0x1200), (0x20000, 0x1800))):
            for r in rows[2 * i:2 * i + 2]:
                r.update(vx=vx, x=x)
        self.assertEqual(trace.movement(rows)[1], 0)

    def test_every_interval_is_classified_once(self):
        # At 0x100 the whole step is inside the tolerance, so no move is a match, not a split.
        still = [row(frame=i, extra=i % 2, vx=0x100) for i in range(7)]
        self.assertEqual(trace.movement(still), (2, 0, 0))
        for vx in (0, 0x100, 0x200, 0x300, 0x400, 0x500, -0x300, 0x30000):
            step = present.integrate(vx)
            for moves in itertools.product((0, step, 2 * step, 5000), repeat=4):
                x, rows = 0, []
                for i, move in enumerate((0, 0) + moves):
                    x += move
                    rows += [row(frame=2 * i + k, extra=k, vx=vx, x=x) for k in (0, 1)]
                counts = trace.movement(rows)
                self.assertGreaterEqual(min(counts), 0, (vx, moves))
                self.assertEqual(sum(counts), len(trace.pairs(rows)), (vx, moves))

    def test_undrawn_lines_give_no_period(self):
        rows = [row(frame=i, extra=i % 2, draw=not 6 <= i < 9) for i in range(20)]
        self.assertEqual(trace.periods(rows), {2: 5})

    def test_demo_comparison(self):
        a = {i: row(x=i * 100) for i in range(1, 50)}
        b = {i: row(x=i * 100 + (1000 if i > 30 else 0)) for i in range(1, 50)}
        self.assertIsNone(trace.divergence(a, a))
        self.assertEqual(trace.divergence(a, b), 31)

    def test_reader(self):
        head = ",".join(trace.FIELDS)
        line = lambda n: ",".join([str(n)] + ["0"] * (len(trace.FIELDS) - 1))
        with tempfile.TemporaryDirectory() as folder:
            path = os.path.join(folder, "log.csv")
            for body, good in (([line(5), line(6)], True), ([line(5), line(7)], False)):
                with open(path, "w", encoding="utf-8") as f:
                    f.write("\n".join(["# PS1 PSX 00", head] + body) + "\n")
                if good:
                    self.assertEqual([r["frame"] for r in trace.load(path)], [5, 6])
                else:
                    self.assertRaises(ValueError, trace.load, path)


class GeometryModel(unittest.TestCase):
    def test_reciprocal(self):
        for h, z in ((320, 400), (512, 1000), (300, 65535), (1, 3)):
            value, overflow = gte_model.divide(h, z)
            self.assertFalse(overflow)
            self.assertLess(abs(value / 65536 - h / z), 1 / 8192)
        self.assertEqual(gte_model.divide(400, 200), (0x1FFFF, True))
        self.assertEqual(gte_model.divide(1, 0), (0x1FFFF, True))


class WorldRecords(unittest.TestCase):
    def geometry(self, fmt, width):
        out = struct.pack(fmt + "I", 0x112233)
        for name, size in world.TABLES:
            count = {"blocks": 2, "triggers": 1}.get(name, 0)
            out += struct.pack(fmt + "i", count)
            for i in range(count):
                values = [i, width if i else 7] + [0] * (size // 4 - 2)
                out += struct.pack(f"{fmt}{size // 4}i", *values)
        return out

    def test_collision_records(self):
        a = world.tables(self.geometry(">", 64), ">")
        b = world.tables(self.geometry("<", 96), "<")
        self.assertEqual(world.record_differences(a, b)["blocks"], (2, 2, [1]))
        self.assertEqual(world.record_differences(a, b)["triggers"], (1, 1, []))
        self.assertRaises(ValueError, world.tables, self.geometry(">", 64) + bytes(4), ">")

    def test_enemy_stream(self):
        for fmt in "<>":
            words = [3, 2, 0, -5, 6, 7, 1, 2, 0, 8, 6, 4, -9, 1, 2, 3, 4, 5, world.STOP]
            stream = world.commands(struct.pack(f"{fmt}19i", *words), fmt, 0)
            self.assertEqual([c[0] for c in stream], [3, 0, 8, 6])
            self.assertEqual(world.spawns(stream), [(-5, 6, 7, 1, 2, 0), (-9, 1, 2, 3, 4, 5)])
        self.assertRaises(ValueError, world.commands, struct.pack("<I", 77), "<", 0)

    def test_edits(self):
        self.assertEqual(world.edits([(4,), (8,), (4,)], [(4,), (1,), (8,), (4,)]), ([], [(1,)]))


class TextureContainers(unittest.TestCase):
    """Original one-color patterns, no game media."""

    def bank(self, narrow=0x8000):
        out = struct.pack("<2I", 2, 1)
        out += struct.pack("<2B5H", 4, 8, narrow | 3, 4, 3, 128, 128) + bytes([0x11] * 6) + bytes(2)
        out += struct.pack("<2B5H", 0, 0, 7, 5 << 8 | 6, 1, 600, 600) + bytes([2] * 6) + bytes(2)
        out += struct.pack("<2H16H", 16, 0x100, *range(16))
        return out + struct.pack("<I7H", 1, 32, 64, 48, 1, 2, 9, 0)

    def test_bank(self):
        textures, colors, areas = images.textures(self.bank())
        self.assertEqual([(t.id, t.wide, t.width, t.drawn, t.height, t.page) for t in textures],
                         [(128, False, 4, 4, 3, 3), (600, True, 6, 5, 1, 7)])
        self.assertEqual(colors, {0x100: 16})
        self.assertEqual(areas, [(32, 64, 48, 1, 2, 9, 0)])

    def test_wrong_depth_or_length_is_refused(self):
        self.assertRaises((ValueError, struct.error), images.textures, self.bank(narrow=0))
        self.assertRaises(ValueError, images.textures, self.bank() + bytes(2))

    def test_sequence(self):
        frame = struct.pack("<I4H", 1, 4, 2, 151, 151) + bytes(4)
        wide = struct.pack("<I4H", 0, 3, 3, 152, 152) + bytes(12)
        self.assertEqual(images.sequence(struct.pack("<I", 2) + frame + wide),
                         [(151, False, 4, 2), (152, True, 3, 3)])
        self.assertEqual(images.sequence(bytes(4)), [])

    def test_faces_follow_the_animation_steps(self):
        for fmt in "<>":
            head = struct.pack(fmt + "6I", 0xAABBCCDD, 1, 1, 1, 1, 0)
            thing = bytearray(0x48)
            struct.pack_into(fmt + "h", thing, 0x3A, 2)
            face = struct.pack(fmt + "16h", 0, 1, 2, 128, 3, 4, 5, 129, 6, 7, 8, 0, 9, 10, 11, 0)
            step = struct.pack(fmt + "10h3i", 4096, 0, 0, 0, 4096, 0, 0, 0, 4096, 0, 7, 8, 9)
            data = head + bytes(thing) + step * 2 + face + bytes([1, 2, 3, 4])
            mesh, = images.faces(data, fmt)
            self.assertEqual((mesh.corners[3], mesh.first, mesh.second), ((9, 10, 11), 128, 129))
            self.assertEqual(world.playback(data, fmt)[0][1][9:], (7, 8, 9))
        self.assertEqual(world.step_change((4096, 0, 0, 0, 4096, 0, 0, 0, 4096, 0, 0, 0),
                                           (0, 4096, 0, -4096, 0, 0, 0, 0, 4096, 3, 4, 0)), (90.0, 5.0))


if __name__ == "__main__":
    unittest.main()
