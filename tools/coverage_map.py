"""Disjoint byte accounting and leads for the remaining static investigation."""

import argparse
import struct
from collections import Counter, defaultdict
from layout import SIZE, OUT, read_rom, layout, rows, require
from frontier import write
from native import records

GROUPS = {
    "motion_combat": "floor_contact ice_clone_contact freeze_contact uppercut_bursts impact_projectiles contact_effects kind12_defeat model_contact_hazards geometry_height trigger_height trigger_limits projectile_tests player_tests approach_loops motion airborne_pair combat reaction_preamble combat_transitions history combat_followups facing player_status combat_defeats combat_launches hit_reactions player_throws projectile_rebounds combat_pulses pulse_reaction combat_flight ice_projectile actor_follower scene_reactions armed_projectile actor_separation combo_parser nearest_facing approach_reaction aerial_slam contact_reactions launch_reactions earth_encounter earth_attack uppercut rising_strike partner_flight airborne_strikes player_fall earth_grab earth_recovery earth_encounter_end stage_collision rope_contact rope_wait encounter_walk earth_decision reaction_motion stage_path earth_approach prison_encounter path_target geometry_motion reaction_choice shinnok_actions local_position bridge_encounter_attacks earth_contact bridge_pose_swap encounter_contact actor_culling polar_blast uppercut_particles debug_opponent encounter_region floor_margin encounter_overlap encounter_pose capture_offsets triple_limits stage_search armed_shot cold_actions reaction_kinds strike_volumes rope_motion partner_sequences scripted_defeat floor_hold_effect player_trail earth_monk_effects",
    "decisions": "decision_queries enemy_approach enemy_polling enemy_steps decisions decision_calls decision_checks decision_ranges decision_tables decision_resume grunt_aim controller_decisions",
    "animation_actions": "animation_interpreter actor_steps animation_phases player_dispatch animation animation_leaves actions action_sequences control_actions sequence_actions timed_action check_input_records streams action_dispatch action_selectors",
    "actor_process": "actors actor_transitions actor_lifecycle actor_stride controller controller_park controller_actions actor_spawn actor_pair step_controller actor_fields actor_callbacks process_launch process_calls character_spawn debris_processes effect_processes effect_waits scene_pushes stage_exits stage_start stage_start_w1 stage_dispatch stage_view_init splash_effect debris_motion life_transition shake_process opponent_camera stage_opponents fortress_start enemy_commands actor_update follow_actor slot_probe moving_slots mirrored_effect temple_slot6_actor earth_boss_lift boss_dust_line",
    "graphics_resources": "display_scheduling draw_buckets effect_spawn glyph_alignment panel_fades scene_frames stage_fades texture_4bpp texture_8bpp ui_texture contact_burst model_grid texture_table resources texture_groups text effect_actions files descriptor actor_effects clone_effect effect_actor encounter_effects particle_emitter scene_model model_quads model_effects upload_drain stage_gradients draw_nodes stage_lighting sprite_bands actor_sprite actor_strip color_scale prison_images glyph_text scene_parser scale_triples wind_flash draw_start display_setup display_swap scene_tree scene_vertices quad_offsets scene_faces scene_layers scene_clipped view_triangle view_point view_winding display_lists",
    "math": "transform_scale engine_math split_vector axis_tests axis_value path_bases matrix_ops vector_root view_vector random_threshold",
    "state_panels": "trigger_window inventory_panel message_panels timed_panels stage_reset scene controller_io queue_setup status_callbacks process_panels menu_calls save_panels save_read save_write pad_accessory scroll_panels pad_menus menu_dispatch stage_panel gameplay_hud options_panel password_screen stage_loading_panel input_setup input_history page_sequence panel_numbers panel_bar stage_save save_list retrace_input character_select pause_menu continue_panel save_status frontend_resource_init frontend_start counter_rows thread_start frame_loop panel_book inventory_menu",
    "pickup_inventory": "fortress_crystals inventory_selection stage_keys manager pickups special awards inventory rewards",
    "utilities": "pi_transfer arena deque utility platform dictionary stubs package_decoder fighter_decoder stream_type4 image_dispatch",
    "library_candidates": "memory byte_fill math_80089BD0 math_80089D20 math_80089E50 math_80089FA0 math_8008A038 math_8008A0E0 math_8008A130 math_8008A220 io_8008A500 io_8008A850 io_8008B220 io_8008B36C io_8008B600 io_8008B6B4 io_8008B430 io_8008CFD0 io_8008D160 io_8008D2F0 io_8008CB60 io_8008CED0 io_8008C260 io_800936D4 io_80093AA0 io_8008FB70 io_80092F20 io_80093140 io_800931D0 io_80093240 io_80095100 io_80095290 io_80093130 io_80093300 io_80093354 io_800933C0 io_80095330 pak_release_chain cartridge_device disk_device pi_device_manager pi_init_access_queue pi_acquire_access pi_release_access u64_shift_right u64_remainder u64_divide u64_shift_left s64_remainder s64_divide u64_multiply u64_divide_by_short s64_modulo s64_shift_right string_find_char string_format string_sink long_divide wide_divide text_format text_convert text_from_integer text_from_real real_unpack text_place_digits disk_interrupt disk_stop_transfer",
}
# Task 7 rewrites keep address-range units until a subsystem is established.
SEGMENT_GROUP = "unclassified_segments"


# Preserve the Task 6 cohort for historical reproduction.
CONSTRAINED = {"controller_clone_alloc", "shinnok_amulet", "text_width", "effect_play_at_copied_position"}


FIXED_REGISTERS = CONSTRAINED | {
    "strike_test_volumes", "rope_run_motion", "debris_run_piece", "quan_chi_palette_attack",
    "earth_monk_strike_effect", "earth_monk_burning_effect", "earth_boss_lift_cycle", "blood_fall_process", "temple_create_exit_actor",
    "boss_spawn_dust_line",
    "pad_probe_once", "fire_scan_player_walls",
    "pad_open_pak", "pad_probe_port",
    "prison_stage_capture", "prison_urn_burst",
    "bridge_scan_contact_zones",
    "view_winding_test",
    "model_run_fragment_grid",
    "actor_check_rope_contact",
    "controller_poll_moving_slots",
    "player_react_to_pulse",
    "emit_kind12_fragments", "run_kind12_defeat",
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
    "fortress_process_award_changes", "fortress_place_trigger_23",
    "scene_link_tables",
    "encounter_pose_step_forward", "encounter_pose_step_reverse", "strike_overlaps_encounter_region",
    "synth_voice_parameter", "synth_pull_output",
    "synth_pull_voice", "synth_pull_rate", "synth_rate_parameter",
    "synth_pull_delay", "synth_set_delay_parameter",
    "sine_f32", "cosine_f32",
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
    "launch_texture_groups", "scene_publish_layer_offsets", "temple_begin_boss_defeat", "inventory_use_effect",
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
    # Independently reconstructed synth code. Candidate library origin only.
    if r["unit"].startswith("audio_") and (
        "80088D00" <= r["start"] < "8008A3C0" or "8008FB80" <= r["start"] < "80092E84"
    ):
        return "library_candidates"
    if r["unit"].startswith("audio_"):
        return "audio"
    if r["unit"].startswith("segment_"):
        return SEGMENT_GROUP
    return next(
        (name for name, units in GROUPS.items() if r["unit"] in units.split()), "other"
    )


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
        label = {"I": "sdk_verified", "I+clear": "sdk_variant"}.get(
            r.get("profile"), "sdk_masked_only"
        )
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
