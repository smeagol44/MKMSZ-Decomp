# Register and empty assembly constraints

At `913fcc8`, [the manifest](../config/functions.tsv) and the
[coverage ledger](../tools/coverage_map.py) agree with the maintained
C sources on 47 matched GCC functions spanning 43,604 bytes. Of these,
46 bind named registers. Global 80092D20 uses only a tied operand.
These are whole function sizes, not bytes emitted by constraints.
The historical four-entry Task 6 set is a subset.

Each function links to its source. The table shows local names and
MIPS register numbers, followed where applicable by empty assembly
operands in source order. A helper multiplier counts direct call sites.
The classification identifies the most restrictive portability concern.

- **Allocation** uses compiler-specific bindings for code generation.
  Recheck the linked bytes after any change to the compiler or bindings.
- **Lifetime** adds empty inputs or a tied output to influence scheduling
  or register reuse. A tied input (`"0"`) supplies the C value to output
  zero. A memory clobber constrains compiler reordering.
- **State** uses an untied output to preserve existing machine state.
  Empty templates emit no instructions and do not initialize registers
  or memory. Ports must model the incoming bits explicitly where consumed.
  No particular startup value or reachability follows from a static match.
  See [actor and pad state](campaigns/omega/02/omega2-resident.md), [frame and pulse inputs](campaigns/omega/02/omega2-earth.md)
  and [Fire counters](campaigns/omega/02/omega2-flame.md).

Run `python3 tools/register_constraints.py` from the repository root.
It preprocesses maintained translation units with the build's cpp flags,
compares function membership to FIXED_REGISTERS and checks identities,
links, bindings and operands below. It recognizes the current definitions
and direct local helper calls, without proving inlining or semantics.
Review new helper patterns manually. Runtime evidence and byte comparison
remain separate checks.

[Sigma III](campaigns/sigma/sigma3.md) removed the constraints of two
functions whose inputs are all initialized, Fire 802EE210 and global
8003A990, and one binding of Fire 802EFB68. Captures of incoming state stay:
a match without one only shows what this compiler does with an indeterminate
local. `python3 tools/constraint_sweep.py ROM` lists other bindings that the
bytes do not need and marks the units that hold incoming state.

| Entry | Source | Bindings and operands | Reason |
|---|---|---|---|
| global/800009AC | [display_submit_list](../src/n64/resident/render/display_lists.c) | `size_index=$5` | Allocation. Hold the second slot read until the display-list size store. |
| global/80000C5C | [display_swap_framebuffer](../src/n64/resident/render/display_swap.c) | `saved_pal=$5` | Allocation. Retain the prior PAL X scale until publication, no input in a1. |
| global/80002588 | [scene_link_tables](../src/n64/resident/render/scene_parser.c) | `objects=$17 ::"r"(extras) ::"r"(objects) :"=r"(objects)::"memory" :::"memory" :::"memory" :::"memory" :::"memory" :::"memory"` | State. Bad magic skips the table assignment before 80002A90. Keep both pointers live and order five record publications. |
| global/80002DC8 | [load_image_package](../src/n64/resident/render/texture_table.c) | `cursor=$16 size=$3 :"=r"(cursor) mid=$3 ::"r"(low) slotWidth=$17 extra=$7 :"=r"(slotWidth):"0"(slotWidth)` | State. The first image overwrites s0 in every stock table. Reuse v1 across flag and size calculations. Keep the low field early, the width across the branch and the fourth slot argument in a3. |
| global/8000322C | [embedded_image_decode_dispatch](../src/n64/resident/render/image_dispatch.c) | `tmp=$2 start=$17 :"=r"(start) :::"memory" :::"memory"` | State. Capture s1 before the tag check. Only an unsupported tag returns it. Use v0 for the cursor load. Keep the two alignment stores on separate paths. |
| global/80003428 | [embedded_image_type4_decode](../src/n64/resident/render/stream_type4.c) | `flags=$11 :"=r"(data):"0"(data) :"=r"(flags):"0"(flags)` | Lifetime. Keep separate initialized payload and flag cursors before parsing. |
| global/8000BA60 | [enemy_floor_ahead](../src/n64/resident/ai/floor_margin.c) | `offset=$7 c=$4 table=$5 index=$3 base=$4 crossed=$2 volatile` | Lifetime. Keep margin live as a1 becomes the floor table. Reuse a0 for the endpoint base and retain the conditional result branch. |
| global/8000D260 | [new_run_process](../src/n64/resident/ui/frontend_start.c) | `table=$17` | Allocation. File 5F buffer across load and parse calls. |
| global/8000D468 | [debug_select_character](../src/n64/resident/ui/character_select.c) | `incoming=$23 :"=r"(incoming)::"memory"` | State. First pad comparison uses s7. The clobber orders prologue saves. |
| global/8000D6B0 | [debug_start_character_menu](../src/n64/resident/ui/character_select.c) | `offset=$4` | Allocation. Palette upload base adjustment. |
| global/80012E04 | [game_frame_loop](../src/n64/resident/runtime/frame_loop.c) | `relative=$16 :"=m"(path_y) initial_width=$16 ::"m"(field_802E7DD4) t=$3 tx=$2 ::"m"(field_80111DF0.width) entry=$4` | State. Locked and rejected paths retain the incoming Y slot. Keep the width and vector base registers, component order and path index setup. See [frame loop](campaigns/omega/10/omega10-frame-loop.md). |
| global/800155C0 | [input_handle_button_event](../src/n64/resident/platform/input_history.c) | `other=$3 actor=$2 requests=$4 volatile:::"memory" stamp=$4` | Lifetime. Reuse v0 for the two actors. Keep the other controller, request base and timestamp destination in the selected registers. Order the input store before the mode test. |
| global/80015950 | [pad_sample_retrace](../src/n64/resident/runtime/retrace_input.c) | `previous=$9 arg=$4 now=$6 hi=$3 sample=$2 ::"r"(arg) ::"r"(sample) ::"r"(now)` | Lifetime. Keep the poll argument live across division and preserve separate pad samples. |
| global/800167D8 | [camera_track_opponent](../src/n64/resident/world/opponent_camera.c) | `limits=$18 slot=$16 early=$2 x=$6 hero=$2 volatile:::"memory" ::"r"(x) :"=r"(limits):"0"(limits)` | Lifetime. Keep the slot index separate from scale. Sample the initial-mode flag in v0 and reuse it for the player actor. Order the actor load before the radius shift word, retain x on the fixed-shift arm and carry the limits base to the clear after waiting. |
| global/80017DBC | [view_winding_test](../src/n64/resident/render/view_winding.c) | `x1=$f8` | Allocation. Keep projected x in f8 through both edge differences. Without this binding GCC interchanges x and y. |
| global/80017F80 | [actor_update_and_draw_list](../src/n64/resident/render/actor_update.c) | `scaled=$2 shift=$5 dy=$19 :"=m"(floor) ::"r"(screen) ::"r"(screen)` | State. Preserve sp+98 when the helper skips the Y write. Keep both packed screen pairs live. |
| global/80019228 | [scene_emit_model_quads](../src/n64/resident/render/model_quads.c) | `first_xy=$6 model_position×1 x=$f8 model_reject_winding×1 x1=$f8 model_vertex×4 rgba=$8 word=$6 tz=$4 packed=$3 lo=$2 tex_s=$7 tex_t=$5` | Allocation. Stage packed XY before the combine clear, then hold color, XY, Z and both UV components until the ordered stores. F8 holds projected X and later the fourth input X through its last multiply. All constraints have local definitions. |
| global/80019C24 | [scene_draw_camera_leaf](../src/n64/resident/render/scene_tree.c) | `payload=$18 :"=r"(payload) :::"memory"` | State. Keep incoming s2 through tree descent and preserve it until projection. Order both halfword stores before reloading flags. |
| global/8001A3B0 | [scene_project_vertices](../src/n64/resident/render/scene_vertices.c) | `:"=r"(t):"0"(t) ::"r"(i),"r"(iz)` | Lifetime. Keep the translation base intact and retain the loop index and truncated depth together before the three stores. |
| global/8001A60C | [scene_draw_layer_sprites](../src/n64/resident/render/scene_layers.c) | `i=$21 incoming=$19 one=$30 :"=r"(incoming):"r"(i),"r"(one):"memory" :"=r"(q):"0"(q) col=$2 col=$2 col=$2` | State. Capture incoming s3 before the first selector. Keep the layer index and constant early, separate the piece cursor from its header, and reload each color in v0. |
| global/8001ACF4 | [scene_emit_clipped_faces](../src/n64/resident/render/scene_clipped.c) | `::"r"(points),"r"(a),"m"(a->x),"m"(a->y),"m"(a->z) ::"r"(xmin),"m"(f->corners[1].value) ::"r"(xmin) :::"memory" :::"memory" :::"memory" :::"memory" ::"r"(za)` | Lifetime. Keep the projection and partial horizontal bounds through the header stores. Order the second alpha store after blue and retain the first depth pair. |
| global/8001D1BC | [glyph_draw_fixed_text](../src/n64/resident/render/glyph_text.c) | `w=$16 next=$2` | Allocation. Keep the unsigned glyph width in the index register and share the cursor write across both paths. |
| global/8002019C | [draw_brighten_quad_rgb](../src/n64/resident/render/color_scale.c) | `scale=$6 full=$8 p=$5` | Allocation. Color cursor, scale and full-scale constant. |
| global/800228B8 | [story_panel_pan_right_single](../src/n64/resident/ui/scroll_panels.c) | `flags=$3` | Allocation. Materialize the draw mode in v1 for the call to 80020384. No incoming value or cross-call lifetime. |
| global/80024650 | [actor_list_insert](../src/n64/resident/mixed/actors.c) | `volatile:::"memory"` | Lifetime. Keep both layer loads in the nonempty loop body. No fixed register, emitted instruction or incoming state. |
| global/800258FC | [actor_check_rope_contact](../src/n64/resident/combat/rope_contact.c) | `i=$4 offset=$16 incoming=$16 :"=r"(incoming) dx=$3 :"=m"(unit) dx=$2 prior_x=$5 :"=m"(axis) product=$2` | State. The caller also carries the rope index in s0. Zero-length edges leave the vector output untouched. Preserve the exact point loads and low product placement. See [rope contracts](campaigns/omega/10/omega10-combat.md). |
| global/8002830C | [controller_clone_alloc](../src/n64/resident/mixed/controller.c) | `child=$2` | Allocation. Child pointer stays in the return register on both paths. |
| global/80028A24 | [animation_run_variant_effect](../src/n64/resident/actors/segment_wp_80028a24.c) | `off=$4` | Allocation. Palette address uses offset 0x57A34. |
| global/80028F3C | [player_process](../src/n64/resident/combat/player_dispatch.c) | `turn_test=$2 walker=$4 runner=$2 moving_actor=$4 ::"r"(moving_actor) ::"r"(actor) ::"r"(turn_test)` | Lifetime. Keep the turn copy for eight incoming branches, preserve the two controller registers and stage a0 for the separate motion exits. All empty inputs use defined C values. See [single-change checks](campaigns/omega/12/omega12-dispatch.md). |
| global/8002BADC | [strike_test_volumes](../src/n64/resident/combat/strike_volumes.c) | `` | Lifetime. An empty statement at the miss label keeps that return apart from the last one. No register or operand. See [collision source form](campaigns/omega/15/omega15-collision.md). |
| global/8002E538 | [throw_find_target](../src/n64/resident/world/path_target.c) | `limit=$16 max=$19` | Allocation. Keep raw input and masked distance bound separate across calls. |
| global/8002EBE0 | [actor_set_stride](../src/n64/resident/actors/actor_stride.c) | `first=$2 forward=$16 mask=$2 :"=r"(forward):"0"(forward)` | Lifetime. Reuse v0 for the actor and mask, s0 for the fast constant and positive argument. |
| global/80031208 | [actor_apply_local_displacement](../src/n64/resident/actors/local_position.c) | `step=$5` | Allocation. Reuse a1 through shift, product and logical shift. |
| global/800321D0 | [actor_run_airborne_motion](../src/n64/resident/actors/reaction_motion.c) | `limit=$19` | Allocation. Hold the magnitude bound in s3. |
| global/80032580 | [actor_run_timed_motion](../src/n64/resident/actors/reaction_motion.c) | `i=$16 limit=$21 ::"r"(limit)` | Lifetime. Retain the magnitude bound alongside the loop counter. |
| global/80033914 | [player_vertical_jump_attack](../src/n64/resident/combat/reaction_choice.c) | `result=$3 :"=r"(result):"r"(actor),"r"(g_current_controller)` | State. Choices outside 0 and 1 consume low v1. Preserve actor and controller loads. |
| global/80034F80 | [contact_hull_contains_xy](../src/n64/resident/math/segment_wp_80034f80.c) | `:"=m"(direction)` | State. Zero XY leaves the caller SP-0x20 direction unchanged. Carry the signed halves of the last defensive face edge or the last normalization. See [collision frame checks](campaigns/omega/13/omega13-collision.md). |
| global/80035578 | [continue_panel_run](../src/n64/resident/unclassified/8003/continue_panel.c) | `mode=$23 previous=$20 :"=r"(previous) held=$3 :"=r"(held):"0"(held)` | State. Compare against incoming s4. Tie the second pad sample before zero extension. |
| global/80036964 | [rope_run_motion](../src/n64/resident/combat/rope_motion.c) | `incoming=$23 :"=r"(incoming)` | State. block_y starts as incoming s7. Records without flag 8000 never assign it. |
| global/80037CD0 | [launch_texture_groups](../src/n64/resident/render/texture_groups.c) | `next_frame×2 width=$5 q=$6 h=$3` | Allocation. Keep width, cursor and height consistent at both header advances. |
| global/80039564 | [run_particle_emitter](../src/n64/resident/actors/particle_emitter.c) | `cap=$2` | Allocation. Use v0 for the common capacity behind the three arena size products. |
| global/8003A694 | [geometry_group_follow_offset](../src/n64/resident/render/geometry_motion.c) | `previous=$16 :"=r"(previous)` | State. Resumed s0 supplies prior Y for the first delta. |
| global/8003AEE8 | [trigger_lock_window_to_floor](../src/n64/resident/world/trigger_window.c) | `base=$2 ::"m"(field_80111E24),"m"(field_801114EC)` | Lifetime. Load the table into v0 and keep the flag store ahead of the window word. |
| global/8003C5CC | [pad_probe_accessory](../src/n64/resident/platform/pad_accessory.c) | `sp=$29 scratch=$8 volatile:"=r"(sp) volatile:"=r"(scratch):"0"(scratch) volatile::"r"(sp):"memory" volatile:"=r"(sp)::"memory" volatile::"r"(sp):"memory" volatile:"=r"(sp) volatile:"=r"(scratch):"0"(scratch) volatile::"r"(sp):"memory" volatile:"=r"(sp)::"memory" volatile::"r"(sp):"memory"` | State. SP changes to arena space for each accessory service. t0 holds the adjusted stack top. See [the ABI limits](campaigns/omega/11/omega11-process.md). |
| global/80040BC8 | [emit_kind12_fragments](../src/n64/resident/actors/segment_wp_80040bc8.c) | `child=$5` | Allocation. Preserve the result in a1 across the direction write and the subsequent actor load at both sites. |
| global/80040D08 | [run_kind12_defeat](../src/n64/resident/combat/kind12_defeat.c) | `emitter=$4` | Allocation. Keep the final clone in a0 while v0 carries the count and Y offset. |
| global/80043B18 | [grunt_fire_shot](../src/n64/resident/ai/armed_shot.c) | `owner=$5` | Allocation. Reload the parent after the second clone in a1. Without this binding GCC swaps a0 and a1 in ten words. |
| global/80044CB4 | [func_80044CB4](../src/n64/resident/combat/partner_sequences.c) | `base=$2` | Allocation. Palette address in v0 before adding 4. |
| global/80045EFC | [player_react_to_pulse](../src/n64/resident/combat/pulse_reaction.c) | `gap=$6 distance=$2 ::"r"(rate) close=$2` | State. Preserve the final live a0 from context restore. Bind the two magnitude results and reuse v0 for the exit test. Keep the shifted rate ahead of the call setup. |
| global/800490CC | [shinnok_amulet](../src/n64/multi_scope/special.c) | `taken=$17 player=$6 ax=$4 px=$5` | Allocation. Pickup decision across waits and X-distance operands. |
| global/8004CBC4 | [launch_staged_projectile](../src/n64/resident/combat/segment_wp_8004cbc4.c) | `g=$4` | Allocation. Parent pointer during clone field copies. |
| global/8004F468 | [func_8004F468](../src/n64/resident/combat/contact_reactions.c) | `controller=$2` | Allocation. Controller at the branch join before the motion call. |
| global/8005499C | [func_8005499C](../src/n64/resident/combat/segment_wp_8005499c.c) | `incoming=$20 :"=r"(incoming)` | State. Four stores require writable words at incoming s4 + 0x690 through + 0x69C. The caller forwards s4 without defining it locally. |
| global/80054A08 | [func_80054A08](../src/n64/resident/combat/segment_wp_80054a08.c) | `incoming=$3 side=$2 :"=r"(incoming):"r"(a)` | State. The low half of incoming v1 is signed for the placement test in v0. The actor input preserves the preceding load. |
| global/800572C4 | [func_800572C4](../src/n64/resident/combat/reaction_kinds.c) | `owner=$5 base=$3` | Allocation. Keep a1 as the reloaded controller for the common tail and v1 as the distinct effect package on the kind-5 path. |
| global/80057478 | [func_80057478](../src/n64/resident/combat/segment_8005_w3.c) | `child=$6 palette=$4 bias=$2 resource=$2 volatile:::"memory"` | Lifetime. Keep the child base across the shared payload. Reuse v0 for the floor bias after the resource store and keep the final addition after both zero stores. |
| global/80059750 | [player_ice_clone](../src/n64/resident/combat/cold_actions.c) | `mover=$4 velocity=$5 ::"r"(mover),"r"(velocity)` | Lifetime. Prepare the actor and preserve-speed argument before the current-controller reload. Omitting the empty inputs changes four words. |
| global/80059D6C | [func_80059D6C](../src/n64/resident/combat/ice_clone_contact.c) | `left=$21 right=$19 enemy_top=$22 enemy_left=$23 volatile::"r"(bottom) ::"r"(enemy_top),"r"(enemy_left) volatile::"r"(bounds.edge.bottom)` | Lifetime. [Ice Clone](campaigns/omega/14/ice.md) preserves the doubled height and the last overlap operands through each test. |
| global/8005BFB0 | [gameplay_hud](../src/n64/resident/ui/gameplay_hud.c) | `incoming=$30 :"=r"(incoming)` | State. Before the first update the pixel Y test reads fp. The equality path redundantly writes the initial motion and velocity. Later passes compare the previous pixel Y. |
| global/8005E1FC | [func_8005E1FC](../src/n64/resident/unclassified/8005/debris_processes.c) | `incoming=$22 :"=r"(incoming) :"=r"(limit):"0"(limit)` | State. Mode 1 never assigns the vertical speed, and its second bounce halves incoming s6. Keep the bounce limit in its own register. |
| global/80061700 | [model_run_fragment_grid](../src/n64/resident/render/model_grid.c) | `height=$5 dv=$13 v=$8 startY=$3 :"=r"(startY):"0"(startY),"r"(height) :"=r"(face),"=r"(offset):"0"(face),"1"(offset) :"=r"(y),"=r"(v):"0"(y),"1"(v),"r"(dv)` | Lifetime. Supply local values for the UV and size registers. Separate the byte offset and face pointer and preserve row increments. See [grid scheduling](campaigns/omega/13/omega13-model.md). |
| global/80062010 | [func_80062010](../src/n64/resident/unclassified/8006/segment_wp_80061fb0.c) | `colors=$4` | Allocation. Palette offset 0x8738 in a0, as in 80062294. |
| global/80062294 | [effect_play_over_player](../src/n64/resident/unclassified/8006/segment_wp_80062294.c) | `k=$4` | Allocation. Palette offset 0x8738 in a0. |
| global/80062448 | [effect_play_at_copied_position](../src/n64/resident/mixed/combat_transitions.c) | `offset=$4` | Allocation. Materialize 0x8738 before loading the palette base. |
| global/800625DC | [effect_drop_debris](../src/n64/resident/unclassified/8006/segment_wp_800625dc.c) | `offset=$4` | Allocation. Palette offset 0x8738 before texture acquisition. |
| global/80063080 | [controller_poll_moving_slots](../src/n64/resident/actors/moving_slots.c) | `seed=$20 volatile:"=r"(seed) volatile:::"memory"` | State. Preserve incoming s4 for a full scan without a positive distance, and reload both X coordinates on selection. See [the class-4 limit](campaigns/omega/11/omega11-actors.md). |
| global/80063E70 | [scene_publish_layer_offsets](../src/n64/resident/render/segment_wp_80063e70.c) | `s=$4` | Allocation. Destination for the volatile stage read even though its result is discarded. |
| global/80065668 | [test_arena_create_opponent](../src/n64/resident/unclassified/8006/debug_opponent.c) | `payload=$2 idx=$4 offset=$3` | Allocation. Keep entry index, byte offset and payload distinct. |
| global/80065E00 | [decode_fighter_image_blocks](../src/n64/resident/render/fighter_decoder.c) | `temp=$2` | Allocation. Reuse v0 for block count and stride arithmetic. |
| global/800665D0 | [strike_overlaps_encounter_region](../src/n64/resident/world/encounter_overlap.c) | `other=$4 offset=$2` | Allocation. Other actor and signed X offset for box endpoints. |
| global/800672B0 | [encounter_pose_step_forward](../src/n64/resident/world/encounter_pose.c) | `step_pose×1 ctl=$3 header=$7 mask=$9 actor=$8 second=$4 data=$7 count_reg=$6 bit=$8 out=$9 volatile::"r"(header) volatile::"r"(base) volatile::"r"(count_reg) volatile::"r"(p)` | Lifetime. Forward step. Retain stream pointers and count across pose decoding. |
| global/80067754 | [encounter_pose_step_reverse](../src/n64/resident/world/encounter_pose.c) | `step_pose×1 ctl=$3 header=$7 mask=$9 actor=$8 second=$4 data=$7 count_reg=$6 bit=$8 out=$9 volatile::"r"(header) volatile::"r"(base) volatile::"r"(count_reg) volatile::"r"(p)` | Lifetime. Reverse step. Preserve the same header, mask and output register reuse. |
| global/80067DF0 | [earth_boss_approach](../src/n64/resident/unclassified/8006/earth_approach.c) | `approach=$2 previous=$16 :"=r"(previous)` | State. 80068174 can compare s0 before the first step. |
| global/80069A20 | [earth_boss_grab](../src/n64/resident/unclassified/8006/earth_grab.c) | `reverse=$17` | Allocation. Reverse flag in both loop delay slots. |
| global/8006A594 | [func_8006A594](../src/n64/resident/world/scene_pushes.c) | `action=$2` | Allocation. Load the action constant into v0 in the facing branch delay slot. No incoming state. |
| global/8006BE3C | [boss_spawn_dust_line](../src/n64/resident/unclassified/8006/boss_dust_line.c) | `near_in=$17 far_in=$22 count_in=$20 :"=r"(near_in),"=r"(far_in),"=r"(count_in)` | State. A style other than 0x42 and 0x45 uses the caller's s1, s6 and s4 as the two distances and the count. |
| global/8006D004 | [bridge_emit_attack_effects](../src/n64/resident/world/encounter_effects.c) | `::"r"(position):"memory" ::"r"(position):"memory"` | Lifetime. Complete the anchor X argument before reloading both object bases for Y. |
| global/8006DCD4 | [prison_bridge_boss_approach](../src/n64/resident/world/encounter_walk.c) | `previous=$17 :"=r"(previous)` | State. 8006DE5C and 8006DE78 can test s1 before stepping. |
| global/8006EB8C | [bridge_boss_kind_20_ranged](../src/n64/resident/unclassified/8006/bridge_encounter_attacks.c) | `seed1=$17 seed4=$20 volatile:"=r"(seed1),"=r"(seed4)` | State. Pulse and tick inherit s1 and s4 after 80067CD0. |
| global/8006F9EC | [prison_boss_start](../src/n64/resident/unclassified/8006/prison_encounter.c) | `previous=$17 :"=r"(previous)` | State. 8006FCB4 reads s1 before the frame write. |
| global/8006FFC8 | [bridge_swap_encounter_parts](../src/n64/resident/world/bridge_pose_swap.c) | `tmp=$5 other=$4` | Allocation. Two distinct copy-out temporaries for swaps of entries 9 and 31. |
| global/80074084 | [text_width](../src/n64/resident/render/text.c) | `c=$7` | Allocation. Prevent the character and total exchanging registers. |
| global/800786C0 | [save_draw_list](../src/n64/resident/ui/save_list.c) | `name=$19 saved=$22 :"=r"(name):"r"(saved):"memory"` | State. Retain s3 on an unknown first stage. The ID vector in s6 and memory clobber keep the caller saves in order. |
| global/8007A430 | [save_write_slot](../src/n64/resident/world/stage_save.c) | `name=$18 :"=r"(name)` | State. Paths outside normal stage cases retain the dispatcher's s2 as name. |
| global/8007AD84 | [save_show_status](../src/n64/resident/save/save_status.c) | `result=$2` | Allocation. Return the initial range check directly on failure. |
| global/80089BD0 | [cosine_f32](../src/n64/resident/math/math_80089BD0.c) | `::"m"(angle):"memory"` | Lifetime. Materialize the float argument in its own slot for the bit test while retaining the value in f12. |
| global/8008A220 | [sine_f32](../src/n64/resident/math/math_8008A220.c) | `::"m"(angle):"memory"` | Lifetime. Materialize the float argument in its own slot for the bit test while retaining the value in f12. |
| global/8008B430 | [pad_probe_once](../src/n64/resident/platform/io_8008B430.c) | `remaining=$2 repeat=$8 :"=r"(repeat):"0"(repeat) :"=r"(base):"0"(base) ::"r"(remaining)` | Lifetime. Form the zero interval and timer address before subtracting in v0:v1 and copying the delay to a2:a3. |
| global/8008CB60 | [pad_open_pak](../src/n64/resident/platform/io_8008CB60.c) | `volatile:"=m"(original)` | State. Retain the 32-byte candidate ID at sp+10 for the initial checksum before any ID read. |
| global/8008CED0 | [pad_probe_port](../src/n64/resident/platform/io_8008CED0.c) | `volatile:"=m"(ports)` | State. Keep incoming port bytes. The reply parser does not overwrite status on error. |
| global/80090FD0 | [synth_pull_voice](../src/n64/resident/audio/80090/audio_80090FD0.c) | `filter=$16 release=$2 owner=$20 previous=$3 :"=r"(previous):"0"(previous),"r"(pending):"memory"` | Lifetime. Keep the previous sample and pending head live before the timestamp load. Preserve the voice and separate input owner across callbacks and use v0 for the release record. |
| global/8009151C | [synth_voice_parameter](../src/n64/resident/audio/80091/audio_8009151C.c) | `queue=$3 input=$3` | Allocation. Reuse v1 for queue owner in mode 3 and input in modes 4 and 9. |
| global/80091E90 | [synth_pull_rate](../src/n64/resident/audio/80091/audio_80091E90.c) | `:"=r"(commands):"0"(commands)` | Lifetime. Keep the returned command cursor together across the rate reload. |
| global/8009207C | [synth_rate_parameter](../src/n64/resident/audio/80092/audio_8009207C.c) | `filter=$3` | Allocation. Keep the rate filter in v1 while a0 addresses the base input. |
| global/80092140 | [synth_pull_delay](../src/n64/resident/audio/80092/audio_80092140.c) | `:"=r"(gain):"0"(gain) gain=$3 header=$2 ring=$4 address=$5 source=$6 count=$7 :"=r"(gain):"0"(gain) :"=r"(gain):"0"(gain)` | Lifetime. Preserve the three optional gains through command assembly. The middle mix keeps all four arguments to the ring save live before writing the packet. |
| global/80092504 | [synth_set_delay_parameter](../src/n64/resident/audio/80092/audio_80092504.c) | `::"r"(selector) ::"r"(field),"r"(selector) :"=r"(index):"0"(index),"r"(selector) ::"r"(field),"r"(selector)` | Lifetime. Preserve the signed selector through division, index capture and remainder formation without merging the first two results. |
| global/80092D20 | [synth_pull_output](../src/n64/resident/audio/80092/audio_80092D20.c) | `:"=r"(commands):"0"(commands)` | Lifetime. Tie the returned cursor to itself before advancing. No numbered binding. |
| overlay_bridge/802EE0DC | [bridge_scan_contact_zones](../src/n64/overlays/bridge/bridge_zones.c) | `miss=$16 result=$2 :"=r"(result):"0"(result) :"=r"(result):"0"(result)` | Allocation. The defined overlap flag in s0 feeds both tied v0 tests without folding later zero stores. |
| overlay_bridge/802F0E84 | [bridge_boss_beam](../src/n64/overlays/bridge/bridge_ranged.c) | `delta=$2 set_display_x×1 x=$2 self=$2` | Allocation. Reuse v0 for delta and separate projected X and controller lifetimes. |
| overlay_earth/802ED05C | [func_802ED05C](../src/n64/overlays/earth/earth_monk_effects.c) | `palette_offset=$4` | Allocation. Palette offset in a0 before its base addition. |
| overlay_earth/802ED364 | [func_802ED364](../src/n64/overlays/earth/earth_monk_effects.c) | `palette_offset=$4` | Allocation. Palette offset in a0 before its base addition. |
| overlay_earth/802EECF8 | [earth_run_encounter_gate](../src/n64/overlays/earth/earth_encounter_gate.c) | `previous=$17 :"=r"(previous)` | State. Counts at most two bypass the frame writes before reversal. |
| overlay_earth/802EF3F0 | [func_802EF3F0](../src/n64/overlays/earth/earth_boss_lift.c) | `normal=$20 one=$21 mode=$19` | Allocation. Two constants and the trigger window kept across the lift cycle. |
| overlay_earth/802F2F94 | [earth_player_platform_launch](../src/n64/overlays/earth/earth_platform.c) | `delta=$4` | Allocation. Keep the two signed steering increments in a0 inside their respective input branches. |
| overlay_fire/802EEF98 | [fire_scan_player_walls](../src/n64/overlays/fire/fire_player_walls.c) | `volatile:"=m"(sound)` | State. Retain all twenty stack bytes at sp+40 before the status test. The active path replaces only byte four. |
| overlay_fire/802EFB68 | [fire_scan_player_jets](../src/n64/overlays/fire/fire_contact.c) | `hits=$16 :"=r"(hits) ::"r"(hits)` | State. Initial s0 sets the every-eighth-hit phase. Keep the final count live across the loop. |
| overlay_fire/802F02A8 | [fire_scan_opponent_jets](../src/n64/overlays/fire/fire_contact.c) | `hits=$17 amount=$18 :"=r"(hits) ::"r"(hits)` | State. Initial s1 sets the every-eighth-hit phase. Retain the count and bind the amount separately. |
| overlay_fortress/802EF304 | [fortress_process_award_changes](../src/n64/overlays/fortress/fortress_awards.c) | `y=$19 x=$20 :"=r"(x),"=r"(y) prior_awards×1 previous=$3 :"=r"(previous):"0"(state)` | State. Preserve carried s4 and s3 on award 4. Compare the prior masked word via v1. |
| overlay_fortress/802EFD2C | [fortress_place_trigger_23](../src/n64/overlays/fortress/fortress_death_trigger.c) | `triggers=$3` | Allocation. Keep the trigger base in v1 while a0 carries the actor X coordinate. |
| overlay_prison/802ED990 | [prison_play_intro](../src/n64/overlays/prison/prison_intro.c) | `palette_offset=$4` | Allocation. Keep the offset in a0 and load the resource base into v0 for the first palette call. |
| overlay_prison/802EE320 | [prison_run_lift](../src/n64/overlays/prison/prison_lifts.c) | `word=$4 coordinate=$3 a=$3 ::"r"(mask)` | Allocation. Reuse a0 through the selector offsets, retain the mesh coordinate and sign actor in v1, and extend the award mask through motion. |
| overlay_prison/802EFA80 | [prison_urn_burst](../src/n64/overlays/prison/prison_urn_burst.c) | `spawn_urn_effect×4 scale=$2` | Allocation. Keep scale in v0 across each inlined pair of halfword stores. Without it the last loop prepares its random delay too early. |
| overlay_prison/802F0D84 | [prison_stage_capture](../src/n64/overlays/prison/prison_capture.c) | `index=$7 volatile:::"memory" volatile:::"memory" waiting_for_action×1 volatile:::"memory"` | Allocation. Keep stream offsets in a3 and preserve the three reload boundaries for player action, launch latch and camera state. |
| overlay_temple/802ECE5C | [temple_begin_boss_defeat](../src/n64/overlays/temple/temple_wp_802ece5c.c) | `s=$3` | Allocation. Stage data base for field updates. |
| overlay_temple/802EDA3C | [temple_play_intro](../src/n64/overlays/temple/temple_intro.c) | `palette_offset=$4 volume=$16` | Allocation. Load the offset in a0 and schedule the volume address in s0 after the loop index reset. |
| overlay_temple/802EF6DC | [temple_create_exit_actor](../src/n64/overlays/temple/temple_slot6_actor.c) | `palette_offset=$4` | Allocation. Palette offset in a0 before its base addition. |
| overlay_water/802ED7A8 | [water_scan_scene_triggers](../src/n64/overlays/water/water_trigger_scan.c) | `offset=$16 previousX=$23 previousY=$22 :"=r"(previousX),"=r"(previousY) :::"memory" flags=$4 ::"r"(x),"r"(y):"memory","$3"` | State. Locked passes retain s7 and s6. The scan fixes the byte offset and flag load, then separates the actor and trigger reads. |
| overlay_water/802EEB34 | [water_update_level_and_platforms](../src/n64/overlays/water/water_level.c) | `volatile:"=g"(tick),"=m"(sound),"=g"(frame_gap):"r"(owner) ::"g"(frame_gap)` | State. Preserve the incoming word at sp+5C and 20 bytes at sp+18. Anchor the post-wait controller reload and leave one unused spill slot below the saves. |
| overlay_water/802EF784 | [water_draw_spiral](../src/n64/overlays/water/water_spiral.c) | `volatile:::"memory" volatile:"=r"(size):"0"(SIZE):"memory" x=$17 candidate=$3 x=$17` | Lifetime. Finish color stores before materializing size nine within the face loop. Preserve each X sample in s1 across the Z call and scan dormant points with v1. |
| overlay_water/802EFD78 | [water_run_flood](../src/n64/overlays/water/water_flood.c) | `:"=r"(incoming)` | State. Incoming s1 minus 128 becomes the palette halfword of the created actor, although a palette was acquired. Capture it after the early exit. |
| overlay_water/802F0A84 | [water_run_door_groups](../src/n64/overlays/water/water_motion.c) | `ready=$18 busy=$21 distance=$22 speed=$23 target=$3 step=$18 :"=r"(lists):"0"(lists):"$21","$22","$23" ::"r"(state),"r"(triggers),"r"(target):"memory"` | Allocation. Reuse s2 after setup, reserve the loop constants and keep the view samples ahead of the trigger write. |
| overlay_water/802F1314 | [water_patrol_contact_hazard](../src/n64/overlays/water/water_patrol.c) | `:"=g"(phase)` | State. Preserve animation parity from the spilled word at sp+1C. The first visible test can precede any store. |
| overlay_wind/802F1D70 | [wind_place_nearby_trigger_sources](../src/n64/overlays/wind/wind_sources.c) | `tick=$23 :"=r"(tick) delay=$4 ::"r"(delay)` | State. Tick phase starts from s7. Keep delay 4 ready in a0. |
| overlay_wind/802F2DA8 | [func_802F2DA8](../src/n64/overlays/wind/wind_c.c) | `counter=$23 :"=r"(counter)` | State. Incoming s7 fixes the first low-nibble counter test. |
