"""Run the whole stock Temple stage in Unicorn, from its loader to its exit.

The frame loop, scheduler, stage loader, overlay, enemy command stream, fight
rules, camera, ropes and pickups are the original code on the original data.
The lab replaces what needs hardware or only draws: file transfers, texture
uploads, display-list builders, glyphs, pulses and the sound driver. A file
arrives at once, so loading time and console slowdown are not modeled. The
random seed is fixed, so one pad tape always gives the same run.

This module is the shared harness. Run `tools/run_trace.py temple_run`.
"""
from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_A1, UC_MIPS_REG_RA, UC_MIPS_REG_SP

from layout import require, rows
from traces.combat.fight_lab import (CLONE, CURRENT, DISPATCH, LOOP_ENTRY, PLAYER, PLAYER_ACTOR, RETURN, SENTINEL,
                                     SIZE, STACK, Fight, package)

SELECTOR, LOCK, GATES, FINISH, LIVES = 0x802C18F8, 0x800EEC1C, 0x802C1140, 0x800C11B2, 0x8010BCFC
OBJECTS, TRIGGERS, VIEW, STAGE, MODE = 0x80111FF8, 0x801114F4, 0x80111E44, 0x8009A910, 0x802ECE18
FILE_LOAD, FILE_SIZE, STAGE_LOADER = 0x80065D64, 0x80065CE0, 0x8000E0E0
# Drawing, cache maintenance and image uploads. None of them returns a value the stage uses.
SILENT = {0x80024F74: "stage lighting", 0x8001EAE4: "draw_submit_by_texture", 0x8001EBB8: "draw_prepend_node",
          0x8001EC20: "draw_emit_buckets", 0x8001CA88: "glyph_draw_aligned_text", 0x8001D520: "glyph_draw_at_cursor",
          0x8001D474: "glyph spacing", 0x8001D3F0: "glyph number", 0x80019C24: "scene_draw_camera_leaf",
          0x80019114: "scene_draw_model_in_range", 0x8001A60C: "scene_draw_layer_sprites", 0x8000E000: "chapter card",
          0x8008EA30: "data cache write-back", 0x8008E980: "instruction cache invalidation",
          0x80002DC8: "load_image_package", 0x80002DA8: "text package", 0x800615D8: "draw_set_brightness"}
# fight_lab.py replaces these. A stage load needs the stock arena and texture slots.
STOCK = (0x80066390, 0x80066410, 0x800663A8, 0x8001C2B4, 0x8001C424, 0x8001C98C)
LOAD_LIMIT = 60_000_000                                         # instructions, enough for one whole stage load


class Temple(Fight):
    """The stage as its loader builds it. `selector` 0 is a new game, 1 to 5 are retry points."""

    def __init__(self, rom, selector=0, difficulty=2, lives=2):
        self.rom, self.options = rom, (selector, difficulty, lives)
        self.files = []
        super().__init__(rom)

    def _start(self, *_):
        selector, difficulty, lives = self.options
        self.armed = True
        self.reg(UC_MIPS_REG_SP, STACK)
        self.reg(UC_MIPS_REG_RA, RETURN)
        self.on(DISPATCH, lambda: None if self.live else self.leave())
        self._run(LOOP_ENTRY, 4000000)                           # skips the title process
        require(self.reason == "loop", "no frame loop")
        self.loop, self.live = self.cpu.context_save(), True
        self.on(FILE_LOAD, self._file)
        self.on(FILE_SIZE, lambda: self.leave(len(package(self.rom, f"{self.reg(UC_MIPS_REG_A0):02X}")) + 15 & ~15))
        for address in SILENT:
            self.on(address, self.leave)
        for address in STOCK:
            self.on(address, lambda: None)
        self.call(0x80028280)                                    # controller_pool_init
        self.call(0x80024520)                                    # actor_pool_reset
        self.call(0x80015E44, 17, 31)                            # random_seed
        self.call(0x8007AD4C)                                    # stock_default_inventory_loader, as a new game does
        for address, value in ((SELECTOR, selector), (MODE, 2), (0x802ECE2A, 4), (0x802C1A04, 1), (0x8009AFF6, 0),
                               # The menus copy the option before a game starts. The loader copies it
                               # again, but only after setup has read the old value.
                               (0x800A5FA8, difficulty), (0x802E7DC8, difficulty)):
            self.put(address, value, 2)
        for address, value in ((0x802E72C8, 0), (STAGE, 0), (0x8009A910, 0), (LIVES, lives)):
            self.put(address, value)
        self.put(CURRENT, SENTINEL)
        self.call(CLONE, 0x15, STAGE_LOADER)

    def _file(self):
        name = f"{self.reg(UC_MIPS_REG_A0):02X}"
        self.write(self.reg(UC_MIPS_REG_A1), package(self.rom, name))
        self.files.append((self.steps, name, self.reg(UC_MIPS_REG_A1)))
        self.leave(1)

    def _run(self, pc, limit):
        return super()._run(pc, LOAD_LIMIT)

    def step(self, pad=0):
        # The drawing pass that empties these three is replaced, so start each frame with them empty.
        self.put(0x802C1BB8, 0x800C2950)
        self.put(0x802E8234, 0)
        self.put(0x802C16C0, -1)
        super().step(pad)

    def snapshot(self):
        return self.read(0, SIZE), self.cpu.context_save(), self.loop, self.steps, self.retraces, self.armed

    def restore(self, state):
        self.write(0, state[0])
        self.cpu.context_restore(state[1])
        self.loop, self.steps, self.retraces, self.armed = state[2:]

    # Read-only views of the running stage.
    def controllers(self):
        node = self.get(SENTINEL)
        while node:
            yield node
            node = self.get(node)

    def player_state(self):
        controller, actor = self.get(PLAYER), self.get(PLAYER_ACTOR)
        if not controller or not actor:
            return None
        return {"action": self.get(controller + 0x6AA, 2), "x": self.get(actor + 0x2C, signed=True) >> 8,
                "y": self.get(actor + 0x30, signed=True) >> 8, "health": self.get(controller + 0x654, 2, True),
                "left": bool(self.get(actor + 0x8C, 2) & 0x10)}

    def stage_state(self):
        return {"selector": self.get(SELECTOR, 2), "lock": self.get(LOCK), "gates": self.get(GATES, 2),
                "finish": self.get(FINISH, 2), "lives": self.get(LIVES), "stage": self.get(STAGE, signed=True)}

    def enemies(self):
        """(slot type, kind, X, Y, health, action) of every fighter except the player."""
        for controller in self.controllers():
            slot = self.get(controller + 0x6D8, 2)
            if 2 <= slot <= 5:
                actor = self.get(controller + 0x6E0)
                yield (slot, self.get(actor + 0x78, 2), self.get(actor + 0x2C, signed=True) >> 8,
                       self.get(actor + 0x30, signed=True) >> 8, self.get(controller + 0x654, 2, True),
                       self.get(controller + 0x6AA, 2))

    def object_y(self, index):
        return self.get(self.get(OBJECTS) + 0x48 * index + 0x30, signed=True)


def function_names():
    return {int(r["start"], 16): r["name"] for r in rows("config/functions.tsv")
            if r["scope"] in ("global", "overlay_temple")}
