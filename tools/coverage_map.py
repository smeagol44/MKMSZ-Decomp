"""Disjoint byte accounting and leads for the remaining static investigation."""

import argparse
import struct
from collections import Counter, defaultdict
from layout import SIZE, OUT, read_rom, layout, rows, require
from frontier import write
from native import records
from source_tree import source

# Preserve the Task 6 cohort for historical reproduction.
CONSTRAINED = {"controller_clone_alloc", "shinnok_amulet", "text_width", "effect_play_at_copied_position"}


FIXED_REGISTERS = CONSTRAINED | {
    "strike_test_volumes", "rope_run_motion", "debris_run_piece", "quan_chi_palette_attack",
    "earth_monk_strike_effect", "earth_monk_burning_effect", "earth_boss_lift_cycle", "blood_fall_process", "temple_create_exit_actor",
    "boss_spawn_dust_line",
    "osContInit", "fire_scan_player_walls",
    "osPfsInitPak", "__osPfsGetStatus",
    "prison_stage_capture", "prison_urn_burst",
    "bridge_scan_contact_zones",
    "view_winding_test",
    "model_run_fragment_grid",
    "actor_check_rope_contact",
    "controller_poll_moving_slots",
    "player_react_to_pulse",
    "fire_god_emit_fragments", "fire_god_run_defeat",
    "grunt_fire_shot",
    "player_ice_clone", "special_ice_clone_test_contact",
    "monk_drop_weapon",
    "grunt_drop_weapon",
    "game_frame_loop",
    "contact_hull_contains_xy",
    "actor_list_insert",
    "input_handle_button_event",
    "enemy_floor_ahead",
    "water_run_door_groups",
    "load_image_package", "embedded_image_decode_dispatch",
    "display_submit_list",
    "embedded_image_type4_decode",
    "story_panel_pan_right_single",
    "scene_draw_camera_leaf", "scene_project_vertices", "scene_draw_layer_sprites", "scene_emit_clipped_faces", "scene_emit_model_quads",
    "display_swap_framebuffer",
    "fortress_process_award_changes", "fortress_place_block_23",
    "scene_link_tables",
    "encounter_pose_step_forward", "encounter_pose_step_reverse", "strike_overlaps_encounter_region",
    "alEnvmixerParam", "alSavePull",
    "alEnvmixerPull", "alResamplePull", "alResampleParam",
    "alFxPull", "alFxParamHdl",
    "__sinf", "__cosf",
    "decode_fighter_image_blocks",
    "save_draw_list", "actor_set_stride", "save_write_slot", "pad_sample_retrace",
    "debug_select_character", "debug_start_character_menu", "bridge_boss_beam",
    "test_arena_create_opponent",
    "gameplay_hud",
    "throw_store_pair_words", "throw_airborne_pair_partner",
    "bridge_swap_encounter_parts", "earth_run_encounter_gate",
    "earth_player_platform_launch",
    "actor_update_and_draw_list",
    "camera_track_opponent",
    "glyph_draw_fixed_text",
    "actor_apply_local_displacement", "bridge_boss_kind_20_ranged", "bridge_emit_attack_effects",
    "save_show_status", "continue_panel_run",
    "player_process", "throw_find_target", "player_vertical_jump_attack", "geometry_group_follow_offset", "trigger_lock_window_to_floor",
    "prison_boss_start",
    "draw_brighten_quad_rgb", "earth_boss_approach",
    "actor_run_airborne_motion", "actor_run_timed_motion", "wind_place_nearby_trigger_sources",
    "temple_play_intro",
    "prison_bridge_boss_approach", "reaction_hazard_launch_by_mode", "fire_scan_player_jets", "fire_scan_opponent_jets",
    "new_run_process", "earth_boss_grab", "earth_boss_run",
    "animation_run_variant_effect", "launch_staged_projectile", "effect_play_over_player", "effect_drop_debris",
    "launch_texture_groups", "scene_publish_layer_offsets", "temple_begin_boss_defeat", "wind_boss_defeat_sequence",
    "prison_play_intro", "prison_run_lift",
    "pad_probe_accessory", "run_particle_emitter",
    "water_run_flood", "water_scan_scene_triggers", "water_update_level_and_platforms", "water_draw_spiral", "water_patrol_contact_hazard",
}


def production(counts, matched, manifest, mode):
    """Disjoint by actual producer. Unmatched C still ships as generated assembly."""
    result = Counter()
    for r in manifest:
        key = r["scope"], int(r["start"], 16)
        if key in matched:
            kind = "constrained_c" if r["name"] in FIXED_REGISTERS else "ordinary_c"
            if key == ("global", 0x8008ECA0):
                kind = "local_sdk_c"
            result[kind] += matched[key][0]
        elif mode != "asm" and r["status"] == "nonmatch":
            result["nonmatching_c_asm_fallback"] += int(r["end"], 16) - key[1]
    fallback = result["nonmatching_c_asm_fallback"]
    result.update(
        maintained_asm=counts["asm"],
        generated_asm=counts["cpu"] - fallback,
        external_sdk=counts["external_sdk"],
        external_sdk_data=counts["external_sdk_data"],
        reconstructed_data=counts["table"] + counts["relocated_data"],
        binary_passthrough=counts["binary"],
        unknown_passthrough=counts["unknown"],
        fill=counts["fill"],
    )
    require(sum(result.values()) == SIZE and min(result.values()) >= 0, "source ledger")
    return sorted(result.items())


def group(r, sdk):
    if r["scope"] != "global":
        return r["scope"]
    if r["start"] in sdk:
        return "sdk"
    # The folder of the source file is the one record of its subsystem.
    folder = source(r["unit"]).relative_to("src/n64").parts
    return folder[1] if folder[0] == "resident" else folder[0]


def subsystem(manifest, sdk):
    totals = defaultdict(Counter)
    for r in manifest:
        c = totals[group(r, sdk)]
        size = int(r["end"], 16) - int(r["start"], 16)
        c["attempted"] += 1
        c["bytes"] += size
        if r["status"] == "match":
            c["matched"] += 1
            c["exact"] += size
    for label, c in sorted(totals.items()):
        yield (label, c["matched"], c["attempted"], c["exact"], c["bytes"])


def external(data, region):
    """Aligned raw words only. Require an ra spill/reload in a balanced frame."""
    start, end = region.start, region.end
    ret = start
    while (ret := data.find(b"\x03\xe0\x00\x08", ret, end)) != -1:
        site = ret
        ret += 1
        if site % 4 or site + 8 > end:
            continue
        read = lambda pos: struct.unpack_from(">I", data, pos)[0]
        begin = None
        for exit_site in (site + 4, site - 4, site - 8):
            if exit_site < start:
                continue
            delta = read(exit_site)
            frame = delta & 65535
            if delta >> 16 != 0x27BD or not (0 < frame < 32768 and frame % 8 == 0):
                continue
            for i in range(site - 4, max(site - 40, start - 4), -4):
                load = read(i)
                if load >> 16 != 0x8FBF or load & 65535 >= frame:
                    continue
                for p in range(i - 4, max(start - 4, site - 16384), -4):
                    if read(p) == 0x27BE0000 - frame and any(
                        read(k) == load + 0x20000000
                        for k in range(p + 4, min(p + 100, i), 4)
                    ):
                        begin = f"{p:08X}"
                        break
                if begin:
                    break
            if begin:
                break
        yield region.name, f"{site:08X}", begin


def ledger(regions, ownership, manifest, sdk, context):
    labels = Counter()
    claimed = {}
    for r in regions:
        if r.role in ("cpu", "asm"):
            continue
        if r.name == "ipl3":
            key = "ipl3"
        elif r.name.startswith("rsp_") and "data" not in r.name:
            key = "rsp_windows"
        elif r.role in ("unknown", "fill"):
            key = r.role
        elif r.name.startswith("file_") and r.role == "binary":
            key = "package_payload_unresolved"
        else:
            key = "data_windows"
        labels[key] += r.end - r.start

    def claim(scope, pc, size, label):
        for addr in range(pc, pc + size, 4):
            require((scope, addr) not in claimed, "overlapping classifications")
            claimed[scope, addr] = label

    for r in sdk:
        label = "sdk_revised" if r.get("profile", "").startswith("revised") else "sdk_verified"
        claim("global", int(r["start"], 16), int(r["size"]), label)
    for r in context:
        claim("global", int(r["start"], 16), int(r["size"]), "context_asm")
    for r in manifest:
        if r["status"] != "match" or group(r, {s["start"] for s in sdk}) == "sdk":
            continue
        start = int(r["start"], 16)
        label = "game_c"
        if r["scope"] == "global" and start >= 0x8007CBD0:
            label = (
                "audio_c" if r["unit"].startswith("audio_") else "library_candidate_c"
            )
        claim(r["scope"], start, int(r["end"], 16) - start, label)
    for row in ownership:
        for pc in range(int(row["start"], 16), int(row["end"], 16), 4):
            label = claimed.pop((row["scope"], pc), None)
            if label is None:
                if row["scope"] == "global" and pc < 0x8000043C:
                    label = "startup_asm"
                else:
                    label = "unassigned_" + row["class"]
            labels[label] += 4
    require(not claimed and sum(labels.values()) == SIZE, "unreconciled ownership")
    return sorted(labels.items())


def main(rom):
    regions = layout()[0]
    by_name = {r.name: r for r in regions}
    from external_sdk import catalog

    sdk = catalog()
    ownership = rows(OUT / "ownership.tsv")
    manifest = records()
    write(
        OUT / "ledger.tsv",
        "classification bytes",
        ledger(regions, ownership, manifest, sdk, rows("config/context.tsv")),
    )
    write(
        OUT / "subsystems.tsv",
        "group exact attempted exact_bytes attempted_bytes",
        subsystem(manifest, {r["start"] for r in sdk}),
    )
    raw = [x for r in regions if r.role not in ("cpu", "asm") for x in external(rom, r)]
    write(OUT / "outside.tsv", "region return_rom frame_lead_rom", raw)
    print(
        len(raw),
        "aligned returns outside CPU windows,",
        sum(bool(x[2]) for x in raw),
        "frame leads",
    )

    def word(scope, pc):
        r = by_name[scope]
        i = pc - r.vma + r.start
        require(r.start <= i <= r.end - 4, scope)
        return struct.unpack_from(">I", rom, i)[0]

    edges = rows(OUT / "flow.tsv")
    indirect = []
    callbacks = {(r["owner"], r["callback"]) for r in rows(OUT / "pickups.tsv")}
    for e in edges:
        if e["kind"] != "jalr":
            continue
        scope = e["scope"]
        pc = int(e["site"], 16)
        reg = (word(scope, pc) >> 21) & 31
        prev = word(scope, pc - 4)
        # Adjacency only, including possible alternative incoming paths.
        offset = (
            (prev & 32767) - (prev & 32768)
            if prev >> 26 == 35 and (prev >> 16) & 31 == reg
            else None
        )
        targets = len(callbacks) if (scope, pc) == ("global", 0x800393CC) else None
        if (scope, pc) == ("global", 0x80032FF8):
            from selector_data import BASE, TARGETS

            require(
                word(scope, pc - 12) == 0x3C01800A
                and word(scope, pc - 4) == 0x8C22FB08,
                "selector pointer load",
            )
            for slot in range(25):
                require(
                    struct.unpack_from(
                        ">I",
                        rom,
                        BASE + slot * 4 - by_name[scope].vma + by_name[scope].start,
                    )[0]
                    == TARGETS.get(slot, 0),
                    "initial selector",
                )
            targets = len(set(TARGETS.values()))
        if (scope, pc) == ("global", 0x80083B90):
            # One installer passes a known callback. The global remains writable.
            require(
                [word(scope, x) for x in range(0x80001320, 0x80001330, 4)]
                == [0x3C048000, 0x248412CC, 0x0C020EDC, 0],
                "audio callback installer",
            )
            targets = 1
        if (scope, pc) in (("global", 0x80008F84), ("global", 0x800093F4)):
            # 80008EC4 calls field_8009A73C[actor->kind] when nonzero.
            # The table length is not established; count words up to the
            # first value that is not zero or a resident code address.
            base = 0x8009A73C - by_name[scope].vma + by_name[scope].start
            slots = []
            while True:
                value = struct.unpack_from(">I", rom, base + 4 * len(slots))[0]
                if value and not 0x80000450 <= value < 0x80098270:
                    break
                slots.append(value)
            require(len(slots) == 36, "character process table extent")
            targets = len(set(slots) - {0})
        indirect.append((scope, e["entry"], e["site"], reg, offset, targets))
    write(
        OUT / "indirect.tsv",
        "scope entry site register preceding_lw_offset stock_targets",
        indirect,
    )
    print(
        len(indirect),
        "jalr,",
        sum(r[4] is not None for r in indirect),
        "adjacent loads",
    )
    roots = {(r["owner"], r["entry"]) for r in rows(OUT / "process_entries.tsv")}
    scope = "overlay_fortress"
    for pc in (0x802EF304, 0x802EFDA8):
        require((scope, f"{pc:08X}") in roots, "clone entry")
        require(
            word(scope, pc) >> 16 == 0x3C03
            and word(scope, pc + 4) >> 16 in (0x8C63, 0x8463),
            "Fortress entry load",
        )
        require(word(scope, pc + 8) >> 16 == 0x27BD, "Fortress interior frame setup")
    transfers = Counter(
        e["kind"] for e in edges if e["scope"] == "global" and e["target"] == "80096594"
    )
    require(
        transfers == Counter(call=2, jump=3, tail_candidate=1), "review shared dispatch"
    )
    require(
        any(
            r["scope"] == "global"
            and r["class"] == "shared"
            and r["start"] == "80096594"
            and r["end"] == "80096710"
            for r in ownership
        ),
        "shared extent",
    )


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    p.add_argument("rom")
    main(read_rom(p.parse_args().rom))
