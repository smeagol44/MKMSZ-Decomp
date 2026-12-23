"""Run any stock campaign stage in Unicorn, from its loader to its exit.

This extends the Temple lab to the other seven overlays. A stage starts
either from `dispatch_stage_loader` with the state that loading a saved game
leaves, or from a snapshot of the stage before it. The menus between stages,
the loaders, overlays, processes and transitions are the original code. The
services replaced are those of temple_lab.py plus the front-end drawing below.

This module is the shared harness. Run `tools/run_trace.py campaign_run`.
"""
from unicorn.mips_const import UC_MIPS_REG_PC

from traces.combat.fight_lab import CLONE, package
from traces.stages.temple_lab import STAGE, Temple

DISPATCH_STAGE, SKIP_MENU, LOADED = 0x80016080, 0x80291C0C, 0x802E72C8
OPTION, DIFFICULTY, EXPERIENCE = 0x800A5FA8, 0x802E7DC8, 0x8011200C
STAGES = {0: "temple", 1: "wind", 3: "earth", 2: "water", 5: "fire", 4: "prison", 8: "bridge", 9: "fortress"}
# The inventory menu also talks to the controller pak and draws. Its cursor, items and awards stay original.
MENU = {0x80001F0C: "pad_cancel_pulses", 0x8003C5CC: "pad_probe_accessory", 0x800728B0: "draw_inventory_panel",
        0x800743A8: "menu selection quad", 0x80074520: "menu selection quad", 0x80074698: "menu selection quad"}
TEXTURE_GROUPS = 0x80002DA8
SOUND_REQUESTS = 0x800649F8, 0x80065388                          # in front of the sound driver


class Stage(Temple):
    """`stage` is the engine's stage number. `selector` 0 is the entry from the stage before.

    `stock_sound` runs the game's own sound requests and replaces only the driver behind them. They
    draw from the random state that enemies use. The recorded tapes need it off, as in the Temple lab.
    """

    def __init__(self, rom, stage, selector=0, difficulty=2, lives=2, skip_menu=True, experience=0,
                 stock_sound=False):
        self.number, self.skip_menu, self.experience = stage, skip_menu, experience
        self.stock_sound = stock_sound
        super().__init__(rom, selector, difficulty, lives)
        for address in MENU:
            self.on(address, self.leave)
        # The Temple lab replaces this one too. It only records where the stage's texture groups are, and
        # launch_texture_groups starts gameplay processes from them, such as Earth's collapsing floors.
        self.on(TEXTURE_GROUPS, lambda: None)

    def _stub(self, *_):
        first, last = SOUND_REQUESTS
        if not self.stock_sound or not first <= self.reg(UC_MIPS_REG_PC) < last:
            super()._stub()

    def _file(self):
        super()._file()
        # Every stage overlay loads at the same address. Forget the blocks translated from the one before.
        _, name, address = self.files[-1]
        self.cpu.ctl_remove_cache(address, address + len(package(self.rom, name)))

    def call(self, entry, *args, **options):
        # The last call of the Temple setup starts its loader. Start the dispatcher instead.
        # A new game goes straight to the Temple loader and later shows the menu between stages.
        new_game = self.number == 0 and not self.skip_menu
        if entry == CLONE and args[1] == 0x8000E0E0 and not new_game:
            selector, difficulty, _ = self.options
            self.put(STAGE, self.number)
            self.put(SKIP_MENU, int(self.skip_menu), 1)
            self.put(EXPERIENCE, self.experience)
            args = 0x15, DISPATCH_STAGE
        return super().call(entry, *args, **options)
