#!/usr/bin/env python3
"""Prism II: a presentation layer that never changes the simulation.

Original synthetic scene, no game media and no addresses. The simulation
follows contracts measured by prism_motion.py on both executables: a wait
loses extra + 1 ticks per dispatch, gravity is added per dispatch, and one
drawn pass moves an actor by (v >> 7) + (v >> 8). A renderer then samples
finished snapshots at any rate, one step late. Exact rational time is used,
so equal results mean equal, not close.

    python3 tools/prism_interpolate.py
"""

import hashlib
import math
from collections import namedtuple
from fractions import Fraction

RETRACES = 60                    # simulated display retraces per second
STEP = 2                         # retraces per dispatch in the steady state
RATES = (30, 60, 120, 144)
TURN = 4096
WALL = 400 << 8                  # synthetic one-way trigger, 1/256 pixel
LAUNCH, GRAVITY = -0x80000, 0x2800

Snapshot = namedtuple("Snapshot", "time x y pose camera heading cut hits events")


def integrate(velocity):
    """Movement of one drawn pass, 1/256 pixel. Measured, see prism_motion.integration."""
    v = velocity >> 8 << 8
    return (v >> 7) + (v >> 8)


class Simulation:
    """Runs, jumps, turns the view, crosses a teleport and strikes a target, forever."""

    def __init__(self, passes=1):
        self.time = self.x = self.y = self.vy = self.pose = self.hits = self.cut = 0
        self.vx, self.camera, self.heading = 0x30000, 0, 0
        self.phase = self.script = 0
        self.passes = passes          # >1 models the mistake of moving in extra draw passes
        self.airborne = False
        self.dispatches = 0
        self.landings = []

    def step(self, retraces=STEP):
        events = []
        self.time += retraces
        self.dispatches += 1
        # A script process: jump and turn the view, then repeat.
        self.script -= retraces + 1
        if self.script <= 0:
            self.script = 180
            if not self.airborne:
                self.vy, self.airborne = LAUNCH, True
                events.append("jump")
            self.heading = (self.heading + 700) % TURN
        # A phase process: three ticks per dispatch at the steady cadence.
        self.phase -= retraces + 1
        if self.phase <= 0:
            self.phase = 12
            self.pose = (self.pose + 1) % 6
            if self.pose == 3:
                events.append("strike")
                self.hits += abs(self.x - (200 << 8)) < 40 << 8 and not self.airborne
        if self.airborne:
            self.vy += GRAVITY * 2
        for _ in range(self.passes):
            self.x += integrate(self.vx)
            self.y += integrate(self.vy)
        if self.airborne and self.y >= 0:
            self.y = self.vy = 0
            self.airborne = False
            self.landings.append(self.dispatches)
            events.append("land")
        if self.x >= WALL:
            self.x -= WALL            # a warp: same actor, new place
            self.cut += 1
            self.camera = self.x
            events.append("warp")
        self.camera += max(-2048, min(2048, self.x - self.camera))
        return Snapshot(self.time, self.x, self.y, self.pose, self.camera,
                        self.heading, self.cut, self.hits, tuple(events))


def simulate(steps, cadence=lambda _i: STEP, **options):
    sim = Simulation(**options)
    return [sim.step(cadence(i)) for i in range(steps)], sim


def digest(snapshots):
    return hashlib.sha256(repr(snapshots).encode()).hexdigest()


def blend(a, b, t):
    return a + (b - a) * t


def turn(a, b, t):
    """Shortest way round a 4,096-unit circle."""
    return (a + ((b - a + TURN // 2) % TURN - TURN // 2) * t) % TURN


class Presenter:
    """Samples snapshots `delay` retraces late. It holds no reference to the simulation."""

    def __init__(self, delay=STEP, cuts=True):
        self.delay, self.cuts = Fraction(delay), cuts
        self.old = self.new = None
        self.queue, self.fired, self.holds = [], [], 0

    def push(self, snapshot):
        self.queue.append(snapshot)

    def draw(self, now):
        """One presented frame, or None before the first step is due."""
        when = now - self.delay
        while self.queue and (self.new is None or self.new.time <= when):
            self.old, self.new = self.new, self.queue.pop(0)
            if self.old is not None:
                self.fire(self.old, now)
        if self.old is None or when < self.old.time:
            return None
        a, b = self.old, self.new
        t = Fraction(when - a.time, b.time - a.time)
        if t >= 1:                    # the next step is late: hold the newest pose
            self.holds += 1
            t = Fraction(1)
        if self.cuts and a.cut != b.cut:
            t = Fraction(0)           # never draw a path between two places
        # Pose and hit count are the older snapshot's. They are not blended.
        return a._replace(time=when, x=blend(a.x, b.x, t), y=blend(a.y, b.y, t),
                          camera=blend(a.camera, b.camera, t),
                          heading=turn(a.heading, b.heading, t), events=())

    def fire(self, snapshot, now):
        for name in snapshot.events:
            self.fired.append((name, snapshot.time, now))


def run(rate, steps, cadence=lambda _i: STEP, delay=STEP, cuts=True):
    """Interleave a simulation with a display of `rate` frames per second."""
    sim, view = Simulation(), Presenter(delay, cuts)
    snapshots, frames, frame = [], [], 0
    due = cadence(0)
    for i in range(steps):
        while Fraction(frame * RETRACES, rate) < due:
            shown = view.draw(Fraction(frame * RETRACES, rate))
            frames.append((frame, shown))
            frame += 1
        snapshots.append(sim.step(cadence(i)))
        view.push(snapshots[-1])
        due += cadence(i + 1)
    return snapshots, frames, view


def largest_move(frames):
    """Largest horizontal change between presented frames outside warps, in pixels."""
    shown = [f for _, f in frames if f]
    return float(max(abs(b.x - a.x) for a, b in zip(shown, shown[1:]) if a.cut == b.cut)) / 256


def between_places(frames, snapshots):
    """Frames drawn inside a warp, away from both of its ends."""
    warps = [(a, b) for a, b in zip(snapshots, snapshots[1:]) if a.cut != b.cut]
    return sum(1 for _, f in frames if f for a, b in warps
               if a.time < f.time < b.time and f.x not in (a.x, b.x))


def matrix_shrink(units):
    """Length lost at the middle when rotation elements are blended without renormalising."""
    return 1 - math.cos(units * math.pi / TURN)


def extrapolation_error(snapshots):
    """Worst vertical error of predicting one step ahead, in pixels, warps excluded."""
    return max(abs(2 * b.y - a.y - c.y) for a, b, c in zip(snapshots, snapshots[1:], snapshots[2:])
               if a.cut == c.cut) / 256


def uneven(i):
    """A synthetic slowdown pattern. It is not a recording of the game."""
    return 3 if 100 <= i < 160 else 4 if 200 <= i < 210 else 2


def main():
    steps = 900
    base, sim = simulate(steps)
    want = digest(base)
    print(f"{steps} steps, {base[-1].time / RETRACES:.0f} s, trace {want[:16]}, first landing at "
          f"dispatch {sim.landings[0]}")
    for rate in RATES:
        got, frames, view = run(rate, steps)
        raw = run(rate, steps, cuts=False)
        due = [(name, s.time) for s in base for name in s.events]
        once = [event[:2] for event in view.fired] == due[:len(view.fired)]
        lag = [float(now - time) for _, time, now in view.fired]
        print(f"  {rate:3d} FPS: same trace {digest(got) == want}, frames {len(frames)}, "
              f"largest move {largest_move(frames):.2f} px, "
              f"held {view.holds}, frames inside a warp {between_places(frames, base)} "
              f"(unflagged {between_places(raw[1], base)}), events {len(view.fired)} of {len(due)}, in order and once {once}, "
              f"lag {min(lag):.2f} to {max(lag):.2f} retraces")
    print("slowdown pattern, 144 FPS, presentation delay 2, 3 and 4 retraces: held frames",
          [run(144, steps, uneven, delay)[2].holds for delay in (2, 3, 4)])
    print("moving the actor in every drawn frame instead (passes, end of first second, px):",
          [(n, round(sum(integrate(0x30000) for _ in range(30 * n)) / 256, 1)) for n in (1, 2, 4)])
    print("blending rotation elements, length lost for a turn of 64, 256, 700, 1024 units:",
          [round(matrix_shrink(n), 4) for n in (64, 256, 700, 1024)])
    print(f"predicting ahead instead of waiting one step: worst vertical error "
          f"{extrapolation_error(base):.1f} px")


if __name__ == "__main__":
    main()
