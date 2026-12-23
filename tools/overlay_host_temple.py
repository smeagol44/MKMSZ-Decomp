"""Temple scenarios for overlay_host.py.

    python3 tools/overlay_host.py ROM --stage temple [--mutants]

The starting image is the memory of the stock stage loader at the moment it
calls the Temple setup, taken from traces/stages/temple_lab.py. It holds the
parsed scene, objects, pickups and overlay data. The player, opponent and
process records are test records at free addresses, so a scenario can move
the player without a fight. Two short Temple functions take arguments and are
not entered here: 802F174C and 802F1814.
"""
import struct

from overlay_host import (CELLS, CONTROLLER_ACTOR, CURRENT_ADDRESS, ENEMY, FIGHTER, FOUND, OTHER, PLAYER,
                          PLAYING, SELF, SIZE, STACK_LOW, TARGET, Guest, Stage, opponent, phys, script, walk)
from overlay_host import SERVICES as SHARED
from traces.stages.temple_lab import Temple

SCOPE, SETUP = "overlay_temple", 0x802EE650
UNITS = ("temple_action temple_b temple_gates temple_intro temple_late temple_segment temple_setup "
         "temple_slot6_actor temple_trigger_move temple_wp_802ece5c temple_wp_802eddac temple_wp_802edfbc "
         "temple_wp_802ee0a0 temple_wp_802ee9b8 temple_wp_802ef5e4 temple_wp_802ef890 temple_wp_802f0918 "
         "temple_wp_802f1630 temple_zones special stage_reset stage_waits scene_frames trigger_window").split()
CURSOR, ANIMATION, DIRECTION, INPUT = CELLS + 8, CELLS + 12, CELLS + 16, CELLS + 24
SERVICES = {**{name: spec for name, spec in SHARED.items() if not name.startswith("fire_")},
            "actor_left_fixed": ("LEFT", "w"), "actor_right_fixed": ("RIGHT", "w"),
            "animation_find_cursor_word": ("CELL", "whhh", CURSOR), "animation_advance": ("CELL", "w", ANIMATION),
            "player_read_jump_direction": ("CELL", "", DIRECTION), "random_permille": ("CELL", "w", PLAYING),
            "actor_from_selector": ("CONSTANT", "wwww", TARGET), "texture_acquire": ("CONSTANT", "hh", 7),
            "palette_new": ("CONSTANT", "whh", 0x141), "actor_run_airborne_motion": ("LOG", "wwwwww"),
            "player_set_horizontal_velocity": ("LOG", "ww"), "player_directional_jump": ("LOG", "hhww"),
            "animation_select_stream": ("LOG", "ww"), "animation_rate_init": ("LOG", "w"), "actor_clear_motion": ("LOG", "w"),
            "actor_list_insert": ("LOG", "ww"), "actor_list_remove": ("LOG", "ww"), "controller_remove": ("LOG", "w"),
            "controller_swap": ("LOG", "ww"), "arena_rewind": ("LOG", "w"), "palette_release": ("LOG", "h"),
            "palette_free": ("LOG", "h"), "texture_release": ("LOG", "h"), "wess_stop_tag": ("LOG", "w"),
            "inventory_insert": ("LOG", "w"), "pad_schedule_pulses": ("LOG", "hhhhhh"), "action_exit": ("LOG", "w"),
            "func_8007CB84": ("EXIT", "w"), "launch_texture_groups": ("LOG", "w")}
MUTANTS = [
    ("temple_b", "step += 0x10;", "step += 0x0C;", "against the player"),
    ("temple_b", "u16 damage = (difficulty + 2) * 4", "u16 damage = (difficulty + 1) * 4", "beside the player"),
    ("temple_gates", "enemy_command_signals |= 1 << i;", "enemy_command_signals |= 1;", "gate monitor"),
    ("temple_gates", "while (step >= 2)", "while (step >= 3)", "final gate"),
    ("temple_zones", "if (i == 22) {", "if (i == 21) {", "trigger scan"),
    ("temple_trigger_move", "x < 10", "x < 9", "map mechanism"),
    ("temple_setup", "== 5)", "== 4)", "setup"),
    ("temple_late", "0x7000 &&", "0x700000 &&", "shaft"),
    ("temple_wp_802f1630", "field_802F1A7C++", "field_802F1A7C += 2", "trigger scan"),
]


def temple_image(rom, names):
    """Stock memory at the call of the setup, with the test records linked in."""
    lab, found = Temple(rom), []
    lab.on(SETUP, lambda: found or found.append(lab.read(0, SIZE)))
    while not found:
        lab.step(0)
    g = Guest(image=found[0])
    # Free memory for records, clones and stacks. The lab's own stacks were here.
    g.cpu.mem_write(phys(0x80500000), bytes(SIZE - phys(0x80500000)))
    g.put(CURRENT_ADDRESS, SELF)
    g.put(names["g_player_controller"], PLAYER)
    g.put(names["player_actor"], FIGHTER)
    for controller, actor in ((SELF, TARGET), (PLAYER, FIGHTER), (OTHER, ENEMY)):
        g.put(controller + CONTROLLER_ACTOR, actor)
        g.put(controller + 0x654, 120, 2)
        g.put(controller + 0x6AA, 0x303, 2)
        g.put(controller + 0x6B2, 1, 2)
        g.put(controller + 0x638, INPUT)
        g.put(actor + 0xD8, 108)
    g.put(CURSOR, 0xFFFFFFFF)
    # The lab does not load the image package. Setup only reads its first word, a count.
    g.put(names["stage_texture_package"], CELLS + 32)
    g.put(CELLS + 32, 1)
    return g.image()


def temple_scenarios(g, names):
    n, out = names, {}
    signed = lambda a: struct.unpack(">i", g.cpu.mem_read(phys(a), 4))[0]  # noqa: E731
    trigger = lambda i, k: signed(g.get(n["scene_trigger"]) + 60 * i + 4 * k)  # noqa: E731
    selector, action, arg = n["g_stage_selector"], PLAYER + 0x6AA, lambda k: SELF + 0x6FC + 4 * k
    active = lambda i: g.get(n["scene_trigger"]) + 60 * i + 0x14  # noqa: E731

    def add(name, entry, ticks, *events):
        out[name] = n[entry], ticks, script(*events)

    def at(t, x, y, actor=FIGHTER):
        return [(t, actor + 0x2C, 4, x * 256), (t, actor + 0x30, 4, y * 256)]

    for value in range(6):
        for difficulty in ((0, 2) if value in (0, 5) else (2,)):
            add(f"setup, retry point {value}, difficulty {difficulty}", "temple_setup_stage_processes", 2,
                (0, selector, 2, value), (0, n["difficulty"], 2, difficulty))
    add("setup resets pickups", "temple_reset_pickups", 2)
    # Gates: too far, wrong action, then each one opens. The last needs the slots empty.
    gates = [at(0, -5000, 0), at(4, -5700, 0), (4, action, 2, 0x200), (8, action, 2, 0x303), at(40, -1200, 0),
             at(90, -800, 1920), (90, action, 2, 0x307), at(140, -5700, 1920), (0, FOUND, 4, OTHER), (160, FOUND, 4, 0)]
    add("gate monitor, all four gates", "temple_monitor_gates", 260, gates)
    for value in (3, 4):
        add(f"gate monitor, retry point {value}", "temple_monitor_gates", 260, (0, selector, 2, value), at(0, -6754, 1923),
            (30, FOUND, 4, OTHER), (30, ENEMY + 0x78, 2, 0x12), (60, n["scripted_uppercut_state"], 2, 0))
    for facing in (0, 0x10):
        add(f"final gate, player facing {'left' if facing else 'right'}", "temple_run_final_gate", 200,
            (0, selector, 2, 2), (0, g.get(n["scene_objects"]) + 0x48 * g.get(n["field_802F1A5C"] + 18, 2) + 0x44, 4, 14), at(0, -5900, 1923), (0, FIGHTER + 0x8C, 2, facing), (0, n["scripted_uppercut_state"], 2, 1),
            (0, action, 2, 0x200), at(3, -6100, 1923), (6, PLAYER + 0x6B2, 2, 0), (9, action, 2, 0x305),
            at(60, -6800, 1923), (70, FOUND, 4, OTHER), (74, ENEMY + 0x78, 2, 0x12), (90, n["scripted_uppercut_state"], 2, 0),
            (90, action, 2, 0x200), (100, action, 2, 0x303))
    for i in range(4):
        index = 0x137 + i
        row = g.get(n["scene_objects"]) + 0x48 * index
        x, floor = signed(row + 0x2C), signed(row + 0x30)
        start = [(0, SELF + CONTROLLER_ACTOR, 4, 60), (0, SELF + 0x6E4, 4, 60 if i else 0), (0, arg(6), 4, index),
                 (0, arg(7), 4, 324), (0, n["difficulty"], 2, i), (0, PLAYER + 0x6B4, 4, floor * 256)]
        # Below: crushed. Beside: struck by the edge. Then leave so that it rises, and return.
        add(f"column {i + 1} against the player", "temple_run_crushing_column", 400, start, at(0, x - 900, floor),
            at(20, x, floor), at(120, x + 800, floor))
        add(f"column {i + 1} beside the player", "temple_run_crushing_column", 400, start, at(0, x - 900, floor),
            at(20, x - 110, floor), at(80, x + 800, floor), at(200, x + 110, floor), at(300, x - 800, floor))
        foe = [(0, FOUND, 4, OTHER), (0, OTHER + 0x69C, 4, 3)]
        add(f"column {i + 1} against an opponent", "temple_run_crushing_column", 300, start, foe, at(0, x - 900, floor),
            opponent(at(0, x + 20, floor)), at(20, x - 95, floor), at(60, x - 900, floor))
        add(f"column {i + 1} beside an opponent", "temple_run_crushing_column", 300, start, foe, at(0, x - 900, floor),
            opponent(at(0, x + 110, floor)), at(20, x - 95, floor), at(60, x - 900, floor))
    route = [(-8187, 0), (-5700, 0), (-1200, 0), (1512, -114), (2130, 1923), (-784, 1923), (-3456, 1923), (-6754, 1923),
             (-7803, 1759), (-3456, 1923), (-3456, -417), (-3456, -3104)]
    foe = opponent(walk(list(reversed(route)), 1200))
    add("trigger scan, player route", "temple_scan_scene_triggers", 1200, walk(route, 1200), foe, (0, FOUND, 4, OTHER),
        (0, n["field_802F1A80"], 2, 0xFF62), (300, n["field_802F1A80"], 2, 0),
        [(t, n["game_clock"], 4, 2 * t) for t in range(1, 1200)])
    count, visits = g.get(n["scene_trigger_count"]), []
    for i in range(count):
        x, y, height = trigger(i, 0), trigger(i, 1), trigger(i, 4)
        visits += [at(3 * i, x, y - height // 2), opponent(at(3 * i, x, y - height // 2)), (3 * i, active(i), 4, 1)]
        visits += [(3 * i + k, n["game_clock"], 4, 2 * (3 * i + k)) for k in range(3)]
    for airborne in (0, 1):
        add(f"trigger scan, every trigger, {'on a rope or falling' if airborne else 'standing'}",
            "temple_scan_scene_triggers", 3 * count, visits, (0, FOUND, 4, OTHER),
            (0, PLAYER + 0x6B0, 2, airborne), (60, CURSOR, 4, 3), (0, n["stage_camera"], 4, 40))
    # Long stay in the two pits: 21 counted passes, then the fall action.
    pit = lambda i: at(0, trigger(i, 0), trigger(i, 1) - trigger(i, 4) // 2)  # noqa: E731
    clock = [(t, n["game_clock"], 4, 2 * t) for t in range(60)]
    for i in [i for i in range(count) if trigger(i, 6) & 0x30]:
        add(f"trigger scan, stay in fall trigger {i}", "temple_scan_scene_triggers", 60, pit(i), clock,
            (0, active(i), 4, 1))
    x, y, height = trigger(0, 0), trigger(0, 1), trigger(0, 4)
    inside = at(0, x, y - height // 2)
    add("map mechanism", "temple_move_map_trigger_regions", 60, at(0, x - 4000, 0), [(3, *e[1:]) for e in inside],
        (6, FIGHTER + 0x8C, 2, 0x10), (9, INPUT, 2, 2), (12, action, 2, 0x30C), (0, n["trigger_window"] + 60, 4, 77))
    add("map mechanism, wrong side", "temple_move_map_trigger_regions", 30, inside, (0, FIGHTER + 0x8C, 2, 0),
        (0, INPUT, 2, 2))
    view = n["view_position"]
    sound = [(0, view, 4, 0), (0, view + 4, 4, 0), (4, view + 4, 4, 400000), (8, view, 4, -0x1B0000), (20, view, 4, -0x1F0000),
             (30, view, 4, 0), (40, view, 4, -0x1C0000), (0, SELF + CONTROLLER_ACTOR, 4, TARGET)]
    add("map object, taken by the mechanism", "temple_map", 90, sound, (0, selector, 2, 2), (60, active(0) + 4, 4, 0))
    add("map object, animation ends", "temple_map", 90, sound, (0, selector, 2, 1), (50, ANIMATION, 4, 2))
    x, y, height = trigger(6, 0), trigger(6, 1), trigger(6, 4)
    x1, y1, height1 = trigger(1, 0), trigger(1, 1), trigger(1, 4)
    middle = lambda t, a, b, h: at(t, a, b - h // 2 + 0xD8)  # noqa: E731
    add("exit triggers", "temple_watch_exit_triggers", 60, at(0, 0, 0), middle(2, x, y, height), at(10, 0, 0),
        middle(12, x, y, height), middle(20, x1, y1, height1), (24, action, 2, 0x308))
    x, y, height = trigger(13, 0), trigger(13, 1), trigger(13, 4)
    add("bar, waiting", "temple_wait_for_trigger_13_action", 40, at(0, 0, 0), (0, FIGHTER + 0x14, 4, 5),
        middle(3, x, y, height), (6, action, 2, 0x308))
    add("bar, rearmed", "temple_rearm_trigger_13", 20, (0, active(13), 4, 0), (7, PLAYER + 0x6B2, 2, 0))
    stream = CELLS + 0x100
    hang = [(0, SELF + 0x6E4, 4, stream), (0, stream, 4, 5)]
    add("bar, drop", "temple_run_trigger_13_action", 60, hang, at(0, 1500, -100), (20, INPUT, 2, 0x2000), (30, stream, 4, 0))
    add("bar, jump away", "temple_run_trigger_13_action", 60, hang, at(0, 1500, -100), (20, DIRECTION, 4, 2),
        (30, stream, 4, 0))
    add("bar, other jump", "temple_run_trigger_13_action", 60, hang, at(0, 1500, -100), (20, DIRECTION, 4, 3),
        (30, stream, 4, 0))
    add("broken floor vertices", "temple_blend_trigger_action_vertices", 60, at(0, 1500, 0), (4, action, 2, 0x503),
        at(8, 1500, 1100))
    add("opening place", "temple_place_opening_player", 4)
    add("opening leap", "temple_run_opening_leap", 4)
    add("opening scene", "temple_play_intro", 200, (0, SELF + CONTROLLER_ACTOR, 4, TARGET), (0, TARGET + 0x6C, 4, 0),
        (150, n["trigger_window"], 4, 100), (160, n["trigger_window"], 4, 256))
    add("opening scene, second line", "temple_play_intro", 160, (0, n["temple_intro_line"], 2, 1))
    add("shaft opens", "temple_open_shaft", 12, at(0, 0, 0), (0, n["g_player_controller"], 4, 0),
        (3, n["g_player_controller"], 4, PLAYER), at(6, 1500, 200))
    add("shaft opens at retry point 2", "temple_open_shaft", 12, at(0, 0, 0), (2, selector, 2, 2))
    for facing in (0, 0x10):
        add(f"boss defeat begins, facing {'left' if facing else 'right'}", "temple_begin_boss_defeat", 2,
            (0, SELF + CONTROLLER_ACTOR, 4, ENEMY), opponent(at(0, -7000, 1923)), (0, ENEMY + 0x8C, 2, facing))
    add("boss defeat ends", "temple_end_boss_defeat", 2)
    return out


# Both sites read the low half of a word that other code writes whole. The
# original forms take the second halfword, which is the high half on a
# little-endian host. No other line of the Temple units needs a change.
HALVES = (("temple_gates", "MOVING.step.pair.lo", "MOVING.step.index"),
          ("temple_b", "((u16 *)&g_current_controller->stream)[1]", "(u16)(u32)g_current_controller->stream"))
STAGE = Stage(SCOPE, UNITS, SERVICES, MUTANTS + [(*HALVES[0][:2], None, "final gate"), (*HALVES[1][:2], None, "column 2")],
              set(), temple_image, temple_scenarios, HALVES)
