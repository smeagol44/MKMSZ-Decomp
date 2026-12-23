# Sigma II · Character catalog

Data tables read by the stock character systems, printed by
`tools/sigma2_characters.py "$ROM" --part catalog --markdown`. The
[Sigma II report](sigma2.md) explains them. The function index at the end comes from
the ledger.

* **Reactions.** Index 0x40 and up is the block table. Mode and subtype are the
  preamble arguments. Motion shows recorded speeds in 16.16 fixed point. *End* is the
  shared routine where the recording stopped. *Kinds* lists the attacker kinds
  whose strike records select the entry. Installation from code is not counted.
* **Special records.** Tokens are newest first: 7 down, 8 left, 9 right.
* **Combo records.** `P13.5` is primary slot 0x13, phase 5. A node is one link
  target with its alternatives, so some records appear twice. Enemies ignore the event.
* **Kinds.** Values are raw words. Package slots are RAM addresses and palettes are
  offsets into the character file. The strike count ends at the next kind's list or the first
  word that is not a record. The game stores no count.

## Reactions

| Index | Routine | Name | Mode/subtype | Motion | Slots | End | Kinds |
|---|---|---|---|---|---|---|---|
| 00 | 8004E530 | reaction_light_stagger | 0/2 | push 0x4F333; push 0x0 | 1C | action exit | 0 1 2 3 4 5 6 8 9 A B C D E F 10 11 12 13 14 1A 1B 1C 1D |
| 01 | 8004FF60 | reaction_high_hit | 0/1 | push 0x48000 | 1D | action exit | 4 6 D 11 12 13 1B 1C 1D |
| 02 | 80051F5C | reaction_light_hit | 0/1 | - | 1C | action exit | 0 1 3 4 5 A C D E 11 12 13 14 1A 1B 1C 1D |
| 03 | 8005248C | reaction_light_hit_by_stance | 0/1 | - | 1D | action exit | 0 4 6 9 A B D E 11 12 13 14 1B 1C 1D |
| 04 | 800518AC | reaction_sweep | 0/2 | - | 1F | get-up | 0 1 3 4 A C D F 11 12 13 1A 1B 1C 1D |
| 05 | 80050050 | reaction_high_hit_air_launch | 0/1 | push 0x48000 | 1D | action exit | 4 9 D E F 11 12 13 14 1C |
| 06 | 80050288 | reaction_high_hit_slow | 0/1 | push 0x4F333 | 1D | action exit | 4 D 11 12 13 1C |
| 07 | 80050390 | reaction_long_high_hit_airborne | 0/1 | push 0x39999 | 1D | action exit | 4 D 11 12 13 1C |
| 08 | 800507D0 | reaction_uppercut_launch | 0/2 | launch 0x1CCCC, -0xF0A3D, 0x8EE1 | - | hard landing | 1 3 4 8 9 A B C D E F 11 12 13 14 1A 1B 1C 1D |
| 09 | 800515BC | reaction_cry_light_stagger | 0/0 | push 0x1CCCC | 1C | action exit | 4 9 D E 11 12 13 14 1B 1C 1D |
| 0A | 80051C90 | reaction_launch_disarmed | 0/2 | launch 0x2B333, -0x7851E, 0x7851 | 1E | get-up | 1 3 4 8 D E 11 12 14 1A 1B 1C 1D |
| 0B | 800516B4 | reaction_light_stagger_second_sound | 0/1 | push 0x1CCCC | 1C | action exit | 1 3 4 9 D E 11 12 13 14 1A 1C |
| 0C | 80052898 | reaction_grid_launch | 0/2 | launch 0x56666, -0x875C2, 0x8EE1 | - | knockdown landing | 1 3 4 9 A C D 11 12 13 14 1A 1B 1C 1D |
| 0D | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | 9 10 |
| 0E | 8005507C | reaction_heavy_launch_plain | 0/2 | launch 0x39999, -0x7851E, 0x7851 | - | knockdown landing | - |
| 0F | 80054C44 | reaction_held_stagger_a | 0/2 | push 0x2B333 | 1C | action exit | 13 1C |
| 10 | 80054B20 | reaction_heavy_hit_in_place | 0/0 | - | 1C | action exit | - |
| 11 | 80054E94 | reaction_held_stagger_by_kind | 0/2 | push 0x2B333 | 1C | action exit | - |
| 12 | 800551A4 | reaction_heavy_launch_by_kind | 0/2 | launch 0x39999, -0x7851E, 0x7851 | - | knockdown landing | 1C |
| 13 | 80055364 | reaction_heavy_high_launch | 0/2 | launch 0x1CCCC, -0x90000, 0x7851 | - | knockdown landing | - |
| 14 | 800554F4 | reaction_long_launch_disarmed | 0/2 | launch 0x90000, -0x7851E, 0x7851 | - | knockdown landing | - |
| 15 | 800506A0 | reaction_heavy_uppercut_launch | 0/2 | launch 0x1CCCC, -0xF0A3D, 0x8EE1 | - | hard landing | - |
| 16 | 80054D6C | reaction_held_stagger_b | 0/2 | push 0x2B333 | 1C | action exit | - |
| 17 | 80050590 | reaction_heavy_low_launch | 0/4 | launch 0xE666, -0xB47AE, 0x5A3D | - | hard landing | - |
| 18 | 8004E12C | reaction_overlay_effect | 2/0 | - | 20 | action exit | - |
| 19 | 8004E530 | reaction_light_stagger | 0/2 | push 0x4F333; push 0x0 | 1C | action exit | 4 11 12 |
| 1A | 80057B04 | reaction_metal_launch | 0/1 | launch 0x39999, -0x5A3D7, 0x8EE1 | - | knockdown landing | D |
| 1B | 80057DFC | reaction_burst_slow_push | 0/1 | push 0x10000 | 20 | action exit | C |
| 1C | 80057FE8 | reaction_return_at_once | - | - | - | returns | 6 |
| 1D | 80057EDC | reaction_rising_launch | 0/1 | push 0x60000; launch 0xD, -0xA570A, 0x8EE1 | - | knockdown landing | 8 |
| 1E | 80057FF0 | reaction_bloody_stumble | 0/1 | push 0x39999 | 20 | action exit | E 1C |
| 1F | 80058134 | reaction_stumble_with_cry | 0/1 | push 0x39999 | 20 | action exit | F 13 |
| 20 | 800581E4 | reaction_shake_push_then_stumble | 0/1 | push 0x39999; push 0x2B333 | 1D 20 | action exit | F 13 |
| 21 | 80058354 | reaction_hard_push_then_stumble | 0/1 | push 0x56666; push 0x1CCCC | 1D 20 | action exit | F 13 1C |
| 22 | 800584C0 | reaction_hold_get_up_pose | 0/1 | - | 1E | waits | 9 |
| 23 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 24 | 80058884 | reaction_ground_pound_push | 0/1 | push 0x28000 | 20 | action exit | - |
| 25 | 80057C14 | reaction_metal_launch_toward | 0/1 | launch -0x39999, -0x5A3D7, 0x8EE1 | - | knockdown landing | D |
| 26 | 800588F4 | reaction_wait_for_attacker | 0/1 | - | - | waits | 8 |
| 27 | 80051DA0 | reaction_shaking_launch_507 | 0/0 | launch 0x2B333, -0x7851E, 0x7851 | 1E | get-up | 8 |
| 28 | 80058930 | reaction_slam_and_bounce | 0/1 | launch 0xACCCC, 0x4B333, 0x7851; launch 0x48000, -0x5A3D7, 0x7851 | - | get-up | 8 |
| 29 | 80058A3C | fire_launch_reaction | 0/1 | launch 0x1CCCC, -0x10EB85, 0x7851 | - | hard landing | C |
| 2A | 80058BA8 | reaction_shake_and_stumble | 0/1 | push 0x2B333 | 20 | action exit | 11 |
| 2B | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 2C | 80055800 | reaction_freeze | - | - | - | thaw | 4 11 12 18 |
| 2D | 8004E2D4 | reaction_knockdown_back | 0/2 | push 0x39999; launch 0x32666, -0x5A3D7, 0x5A3D | - | knockdown landing | 4 11 12 |
| 2E | 80052064 | reaction_decaying_push | 0/1 | push 0x48000; push 0x0 | 1C | action exit | 0 2 4 11 12 |
| 2F | 80052278 | reaction_decaying_long_push | 0/1 | push 0xACCCC; push 0x0 | 1C | action exit | - |
| 30 | 8005854C | reaction_double_push | 0/1 | push 0x2B333; push 0x1CCCC | 1D 20 | action exit | 15 1D |
| 31 | 80058660 | reaction_launch_attacker_way | 0/1 | push 0x48000; launch 0xD, -0x4B333, 0x6947 | - | hard landing | 13 16 |
| 32 | 80058754 | reaction_double_push_shake | 0/1 | push 0x39999; push 0x48000 | 1D 20 | action exit | 17 1B 1D |
| 33 | 80050DBC | reaction_shaking_high_rise | 0/4 | launch 0x1CCCC, -0x10EB85, 0x8EE1 | - | hard landing | B |
| 34 | 80050ECC | reaction_straight_up_launch | 0/4 | launch 0x0, -0xF0A3D, 0x8EE1 | - | hard landing | B |
| 35 | 80051028 | reaction_heavy_stumble | 0/1 | push 0x39999 | 20 | action exit | B |
| 36 | 80058C60 | reaction_bloody_launch | 0/2 | launch 0x56666, -0x875C2, 0x8EE1 | - | knockdown landing | 1C |
| 37 | 80058D88 | reaction_bloody_light_hit | 0/0 | push 0x2B333 | 1D | action exit | 1C |
| 38 | 80058EB0 | reaction_pulled_over_attacker | 0/1 | launch -0x32666, -0x7851E, 0x5A3D | - | knockdown landing | 1B |
| 39 | 80058F9C | reaction_held_push | 0/1 | push 0x30000 | 20 | action exit | 1B |
| 3A | 80059070 | reaction_lifted_and_shaken | 0/1 | - | 31 | waits | 1B |
| 3B | 80045EFC | player_react_to_pulse | 0/1 | - | 20 | action exit | 1B |
| 3C | 80059208 | reaction_shaking_launch | 0/1 | launch 0x48000, -0x4B333, 0x6947 | - | hard landing | 1D |
| 3D | 800594A8 | reaction_follow_attacker_x | 0/0 | - | 20 | action exit | 11 |
| 3E | 80051548 | reaction_metal_light_stagger | 0/0 | push 0x1CCCC | 1C | action exit | 1B |
| 3F | 80050CAC | reaction_shaking_rise | 0/4 | launch 0x24000, -0xF0A3D, 0x8EE1 | - | hard landing | B |
| 40 | 80053988 | reaction_block_one_shake | 1/0 | - | - | block return | 0 1 2 3 4 5 6 8 9 A B C D E F 10 11 12 14 18 1A 1B 1C 1D |
| 41 | 80053858 | reaction_block_with_sound | 1/0 | push 0x2B333 | - | block return | 1 3 4 6 8 A B C D E 11 12 13 14 15 17 1A 1B 1C 1D |
| 42 | 80053758 | reaction_block_push_slot_4 | 1/0 | push 0x48000 | - | block return | 0 1 2 3 4 8 9 A B C D E F 11 12 13 14 1A 1B 1C 1D |
| 43 | 80053A08 | reaction_block_two_shakes | 1/0 | - | - | block return | 0 1 3 4 9 A C D F 11 12 13 1A 1B 1C 1D |
| 44 | 80053880 | reaction_block_silent | 1/0 | push 0x2B333 | - | block return | - |
| 45 | 800539CC | reaction_block_one_shake_silent | 1/0 | - | - | block return | 4 11 12 13 |
| 46 | 80053828 | reaction_block_push_corner_1 | 1/0 | push 0x2B333 | - | block return | 0 1 3 4 8 9 A C D 11 12 13 14 1A 1B 1C 1D |
| 47 | 80055BD8 | reaction_block_restart_long_push | 1/0 | push 0x44666 | - | block return | 4 9 D E 11 12 13 14 1B 1C 1D |
| 48 | 80055E9C | reaction_block_stumble | - | push 0x39999 | 20 | action exit | - |
| 49 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4A | 80055D18 | reaction_block_push_corner_a | 1/0 | push 0x2B333 | - | block return | 4 9 D E F 11 12 13 14 1C |
| 4B | 80055D78 | reaction_block_push_corner_b | 1/0 | push 0x2B333 | - | block return | 4 D 11 12 13 1C |
| 4C | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4D | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4E | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4F | 80055C60 | reaction_block_long_push | 1/0 | push 0x44666 | - | block return | - |
| 50 | 80053948 | reaction_block_shake_in_place | 1/0 | - | - | block return | - |
| 51 | 80055DD8 | reaction_block_push_corner_3 | 1/0 | push 0x2B333 | - | block return | 0 1 3 4 5 6 9 A B C D E F 11 12 13 14 1A 1B 1C 1D |
| 52 | 80055CBC | reaction_block_hard_push | 1/0 | push 0x52CCC | - | block return | - |
| 53 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 54 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 55 | 800537B4 | reaction_block_shake_and_stumble | 1/0 | push 0x64CCC; push 0x39999 | 20 | action exit | 8 C F 13 16 1C 1D |
| 56 | 80057D64 | reaction_block_projectile_burst | 1/0 | push 0x64CCC; push 0x39999 | 20 | action exit | C |
| 57 | 80057EDC | reaction_rising_launch | 0/1 | push 0x60000; launch 0xD, -0xA570A, 0x8EE1 | - | knockdown landing | - |
| 58 | 800584C0 | reaction_hold_get_up_pose | 0/1 | - | 1E | waits | 9 |
| 59 | 800538F0 | reaction_block_pull | 1/0 | push -0x2B333 | - | block return | D |
| 5A | 80059070 | reaction_lifted_and_shaken | 0/1 | - | 31 | waits | 1B |
| 5B | 8004E12C | reaction_overlay_effect | 2/0 | - | 20 | action exit | - |

## Special-move records

| Table | Record | Masks | Right | Left | Limit | Mode | Test | Entry |
|---|---|---|---|---|---|---|---|---|
| HP | 800B1028 | 10/10 | 9 7 9 | 8 7 8 | 60 | 0 | special_can_scripted_uppercut 8004A514 | special_uppercut_entry 80049BE8 |
| HP | 800B1054 | 10/10 | 8 8 9 | 9 9 8 | 60 | 0 | special_can_spend_full_mana 8004A684 | special_polar_blast 8004BD28 |
| HP | 800B1080 | 10/10 | 9 9 7 | 8 8 7 | 60 | 0 | can_freeze_on_contact 8005A9AC | player_freeze_on_contact 8005A7B4 |
| LP | 800B0F0C | 80/80 | 8 7 | 9 7 | 20 | 1 | special_can_ice_clone 8004A22C | special_ice_clone_entry 8003CF8C |
| LP | 800B0F38 | 80/80 | 9 7 | 8 7 | 20 | 1 | can_launch_ice_blast 8004A304 | special_ice_blast_entry 80049C34 |
| LK | 800B0F68 | 40/40 | 8 7 | 9 7 | 20 | 0 | special_can_ice_down 8004A4A4 | special_ice_down_entry 80049CB0 |
| HK | 800B0F98 | 20/20 | 9 7 | 8 7 | 20 | 0 | special_can_ice_up 8004A434 | special_ice_up_entry 80049C84 |
| unused right | 800B0FC8 | 2000/FFFF | 9 9 | 9 9 | 20 | 0 | combo_test_facing_left 8004A1DC | combo_entry_turn_right 8003CF24 |
| unused left | 800B0FF8 | 8000/FFFF | 8 8 | 8 8 | 20 | 0 | combo_test_facing_right 8004A204 | combo_entry_turn_left 8003CF58 |

## Ordinary moves with a strike window

| Move | Routine | Action | Slot | Strike | Period | Polls |
|---|---|---|---|---|---|---|
| 11 | player_move_low_kick_record_1 | 104 | E | 1 | 1 | 6 |
| 16 | player_high_kick | 103 | 11 | 0 | 1 | 6 |
| 17 | player_low_kick | 104 | 12 | 1 | 1 | 6 |
| 18 | player_roundhouse | 10D | 14 | 4 | 4 | 1 |
| 19 | player_crouch_punch | 108 | 8 | 5 | 3 | 1 |
| 20 | player_crouch_high_kick | 106 | 9 | 6 | 3 | 5 |
| 21 | player_crouch_low_kick | 107 | A | 7 | 2 | 2 |
| 22 | player_uppercut | 10E | B | 8 | 2 | 1 |
| 23 | player_sweep | 105 | 15 | 13 | 3 | 3 |

## Combo records

| Opener | Kind | Node | Record | Event | Window | Animation | Period | Strike | Test | Recovery | Link |
|---|---|---|---|---|---|---|---|---|---|---|---|
| punch | 4 | 0 | 800B10B0 | HP | 9 | P10.3 | 2 | 0 | - | P10.2 | 800B10C0 |
| punch | 4 | 1 | 800B10C0 | LP | 9 | P10.4 | 2 | 0 | - | P10.2 | 800B10D0 |
| punch | 4 | 1 | 800B10D0 | LK | 9 | P13.5 | 3 | 1 | 5 | P10.2 | 800B10F0 |
| punch | 4 | 1 | 800B10E0 | HK | 9 | P15.1 | 1 | 1 | 1 | P10.2 | end, wait 14 |
| punch | 4 | 2 | 800B10F0 | HK | 12 | P13.3 | 3 | 1 | - | P13.2 | 800B1100 |
| punch | 4 | 3 | 800B1100 | HK | 9 | P15.1 | 2 | 4 | 1 | P13.2 | end, wait 14 |
| punch | 4 | 4 | 800B10D0 | LK | 9 | P13.5 | 3 | 1 | 5 | P10.2 | 800B10F0 |
| punch | 4 | 4 | 800B10E0 | HK | 9 | P15.1 | 1 | 1 | 1 | P10.2 | end, wait 14 |
| punch | 9 | 0 | 800B1110 | HP | 9 | P10.3 | 2 | 0 | - | P10.2 | 800B1120 |
| punch | 9 | 1 | 800B1120 | LP | 9 | P10.4 | 2 | 0 | - | P10.2 | 800B1130 |
| punch | 9 | 1 | 800B1130 | LK | 9 | P13.1 | 3 | 1 | 5 | P10.2 | 800B1140 |
| punch | 9 | 1 | 800B1140 | HK | 12 | P13.3 | 3 | 1 | - | P13.2 | end, wait 14 |
| punch | 9 | 2 | 800B1140 | HK | 12 | P13.3 | 3 | 1 | - | P13.2 | end, wait 14 |
| punch | 9 | 3 | 800B1130 | LK | 9 | P13.1 | 3 | 1 | 5 | P10.2 | 800B1140 |
| punch | 9 | 3 | 800B1140 | HK | 12 | P13.3 | 3 | 1 | - | P13.2 | end, wait 14 |
| punch | B | 0 | 800B1150 | HP | 9 | P10.3 | 2 | 3 | - | P10.2 | 800B1160 |
| punch | B | 1 | 800B1160 | HP | 9 | - | 2 | 3 | - | P10.2 | process 8003E0DC |
| punch | D | 0 | 800B1170 | HP | 9 | P10.3 | 2 | 16 | - | P10.4 | 800B1180 |
| punch | D | 1 | 800B1180 | HP | 9 | PB.1 | 2 | 5 | 1 | P10.2 | end, wait 14 |
| punch | E | 0 | 800B11A0 | HP | 9 | P10.3 | 2 | 21 | - | P10.4 | end, wait 14 |
| punch | 11 | 0 | 800B11D0 | HP | 9 | P10.3 | 2 | 1 | - | P10.2 | 800B11E0 |
| punch | 11 | 1 | 800B11E0 | HP | 9 | P10.4 | 2 | 2 | - | P10.5 | end, wait 14 |
| punch | 13 | 0 | 800B11B0 | HP | 9 | P10.3 | 2 | 16 | - | P10.2 | 800B11C0 |
| punch | 13 | 1 | 800B11C0 | HP | 9 | P10.4 | 2 | 18 | 1 | P10.5 | end, wait 14 |
| punch | 1B | 0 | 800B1220 | HP | 9 | P10.3 | 2 | 1 | - | P10.4 | 800B1230 |
| punch | 1B | 1 | 800B1230 | HP | 9 | P10.5 | 2 | 2 | 1 | P10.6 | end, wait 16 |
| punch | 1C | 0 | 800B1250 | HP | 9 | P10.3 | 2 | 7 | - | P10.4 | 800B1260 |
| punch | 1C | 1 | 800B1260 | HP | 9 | P10.5 | 2 | 3 | - | P10.2 | 800B1270 |
| punch | 1C | 2 | 800B1270 | HP | 9 | P10.6 | 3 | 4 | 4 | P10.7 | end, wait 16 |
| kick | 4 | 0 | 800B10F0 | HK | 12 | P13.3 | 3 | 1 | - | P13.2 | 800B1100 |
| kick | 4 | 1 | 800B1100 | HK | 9 | P15.1 | 2 | 4 | 1 | P13.2 | end, wait 14 |
| kick | 9 | 0 | 800B1140 | HK | 12 | P13.3 | 3 | 1 | - | P13.2 | end, wait 14 |
| kick | D | 0 | 800B1190 | HP | 9 | P13.3 | 2 | 4 | 1 | P13.4 | end, wait 14 |
| kick | 11 | 0 | 800B11F0 | HP | 9 | P13.3 | 2 | 1 | - | P13.2 | 800B1200 |
| kick | 11 | 1 | 800B1200 | HP | 9 | P13.4 | 2 | 1 | - | P13.2 | 800B1210 |
| kick | 11 | 2 | 800B1210 | HP | 9 | P13.5 | 2 | 2 | - | P13.2 | end, wait 16 |
| kick | 1B | 0 | 800B1240 | HP | 9 | P13.3 | 2 | 8 | - | P13.4 | end, wait 16 |
| kick | 1C | 0 | 800B1280 | HP | 9 | P13.3 | 3 | 1 | - | P13.2 | 800B1290 |
| kick | 1C | 1 | 800B1290 | HP | 9 | P13.4 | 3 | 2 | - | P13.2 | end, wait 16 |

## Throws

| Kind | Routine | Release process | Damage | Launch |
|---|---|---|---|---|
| 4 | throw_player | throw_victim_slide_out | 30 | 0x9E666, -0xE199, 0x9666 |
| 9 | throw_hulk_monk_slams | throw_victim_launch_15 | 15 + 15 + 15 | 0x56666, -0x5A3D7, 0x7851 |
| C | throw_fire_god | throw_victim_launch_40_short | 40 | 0x48000, -0x5A3D7, 0x7851 |
| D | throw_assassin_1 | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |
| E | throw_grunt_1 | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |
| 11 | throw_undead_scorpion | throw_victim_slide_out | 30 | 0x9E666, -0xE199, 0x9666 |
| 12 | throw_player | throw_victim_slide_out | 30 | 0x9E666, -0xE199, 0x9666 |
| 13 | throw_pause_after_first_pose | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |
| 1B | throw_quan_chi | throw_victim_launch_40 | 40 | 0x56666, -0x5A3D7, 0x7851 |
| 1C | throw_assassin_2 | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |

## Kind-indexed tables (hexadecimal values)

| Kind | Strikes | HP combo | Kick combo | Throw | package slot | fighter package slot | normal palette | frozen palette | defeat palette | depth | experience | idle period | floor offset | sweep period | traits | combo first slot |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | 16 | - | - | - | 801AE470 | 801AE470 | 2239C | 22424 | 2239C | 6C | 100 | 6 | 90 | 3 | 30 | 10 |
| 1 | 16 | - | - | - | 801AE46C | 801AE46C | 22AD8 | 22B60 | 22AD8 | 6C | 80 | 6 | 90 | 3 | 20 | 10 |
| 2 | 27 | - | - | - | 800C11B8 | 800C11B8 | B3F8 | B480 | B3F8 | 6C | AA | 6 | 90 | 3 | F8 | 10 |
| 3 | 16 | - | - | - | 802E7DF0 | 802E7DF0 | 14DCC | 14E54 | 14DCC | 6C | 100 | 6 | 90 | 3 | 20 | 10 |
| 4 | 28 | yes | yes | throw_player | 0 | 801114C0 | 45848 | 45950 | 45848 | 6C | 0 | 6 | 90 | 3 | 0 | 10 |
| 5 | 16 | - | - | - | 802E7268 | 802E7268 | A264 | A2EC | A264 | 6C | 200 | 6 | 90 | 3 | F8 | 10 |
| 6 | 18 | - | - | - | 80111FA4 | 80111FA4 | 32160 | 321E0 | 32160 | 3A | 0 | 6 | 90 | 3 | 0 | 10 |
| 7 | - | - | - | - | 0 | 800BF30C | 8F34 | 92AA | 8F34 | 6C | 100 | 6 | 90 | 3 | 0 | 10 |
| 8 | 17 | - | - | - | 802C19DC | 802C19DC | 3557C | 35600 | 3557C | 73 | 100 | 8 | 90 | 3 | 278 | 10 |
| 9 | 20 | yes | yes | throw_hulk_monk_slams | 801AE578 | 801AE578 | 2C084 | 2C108 | 2C18C | 72 | 200 | 6 | 90 | 3 | 150 | 10 |
| A | 16 | - | - | - | 800C2560 | 800C2560 | 20FC8 | 2104C | 210D0 | 6C | 200 | 8 | 90 | 3 | 18 | 10 |
| B | 22 | yes | - | - | 802D0E38 | 802D0E38 | 35E44 | 35F3C | 35E44 | 6C | 300 | 6 | 90 | 3 | A78 | 10 |
| C | 16 | - | - | throw_fire_god | 800C25B4 | 800C25B4 | 57A30 | 57A30 | 57A30 | 6C | 380 | 6 | 90 | 3 | 338 | 10 |
| D | 19 | yes | yes | throw_assassin_1 | 800C25B8 | 800C25B8 | 33EDC | 33F60 | 33FE4 | 6F | 400 | 4 | 70 | 3 | 300 | 10 |
| E | 18 | yes | - | throw_grunt_1 | 802E7DC4 | 802E7DC4 | 25454 | 254D8 | 2555C | 6C | 200 | 6 | 90 | 3 | 960 | 10 |
| F | 16 | - | - | - | 802E83E4 | 802E83E4 | 1C6AC | 1C730 | 1C6AC | 6C | 200 | 6 | 90 | 3 | 70 | 10 |
| 10 | 16 | - | - | - | 802ECD78 | 802ECD78 | 246AC | 24940 | 246AC | 69 | 0 | 8 | 90 | 3 | 0 | 10 |
| 11 | 27 | yes | yes | throw_undead_scorpion | 802C1998 | 802C1998 | 3F92C | 3F9E4 | 3FAC4 | 6C | 300 | 6 | 90 | 3 | 300 | 10 |
| 12 | 27 | - | - | throw_player | 802E6E48 | 802E6E48 | 458CC | 45950 | 458CC | 6C | AA | 6 | 90 | 3 | 300 | 10 |
| 13 | 23 | yes | - | throw_pause_after_first_pose | 800C255C | 800C255C | 3AE00 | 3AF08 | 3AF8C | 6C | 400 | 6 | 90 | 3 | 330 | 10 |
| 14 | 18 | - | - | - | 80111528 | 80111528 | 1FA7C | 1FB00 | 1FB84 | 69 | 180 | 6 | 90 | 3 | 60 | 10 |
| 15 | 3 | - | - | - | 80112008 | 80112008 | 1B7DC | 1B884 | 1B7DC | 69 | 1AA | 6 | 90 | 3 | 870 | 10 |
| 16 | 3 | - | - | - | 802C0FA0 | 802C0FA0 | 1C418 | 1C4C0 | 1C418 | 69 | 1AA | 8 | 90 | 3 | 8F0 | 10 |
| 17 | 3 | - | - | - | 80111ED0 | 80111ED0 | 1306C | 13114 | 1306C | 69 | 1AA | 6 | 90 | 3 | 8F0 | 10 |
| 18 | 3 | - | - | - | 802E823C | 802E823C | 19134 | 191B8 | 19134 | 69 | 300 | 6 | 90 | 3 | 8F0 | 10 |
| 19 | - | - | - | - | 0 | 0 | 0 | 0 | 0 | 6C | 100 | 6 | 90 | 3 | 0 | 10 |
| 1A | 16 | - | - | - | 801114C0 | 801114C0 | 1E050 | 1E0D8 | 1E050 | 6C | 180 | 6 | 90 | 3 | 20 | 10 |
| 1B | 29 | yes | yes | throw_quan_chi | 802C1BFC | 802C1BFC | 4EA48 | 4EB4C | 4EA48 | 6C | 500 | 6 | 90 | 3 | 300 | 10 |
| 1C | 24 | yes | yes | throw_assassin_2 | 801AE714 | 801AE714 | 372F8 | 3737C | 372F8 | 6C | 400 | 6 | 90 | 3 | 300 | 10 |
| 1D | 25 | - | - | - | 802C19C0 | 802C19C0 | 2E564 | 2E5E8 | 2E564 | 7E | 600 | 6 | 90 | 3 | A70 | 10 |

## Function index

The 512 rows added by Sigma II. A dash marks a function that keeps its address
label, and *p* a partial row. The contracts are in `config/semantics/sigma2-*.tsv`.

| Subsystem | Functions |
|---|---|
| Actor bounds (5) | 80034AE8 actor_top_discard, 80035088 actor_left_view, 800353D0 point_outside_view, 8004CDB4 actor_leading_edge, 8004CF80 projectile_moving_actor_on_screen |
| Actor effects (2) | 8005DDF8 actor_mirror_copy_process, 8005F368 effect_create_package_actor |
| Actor lifecycle (5) | 8002E00C fighter_interrupt_opponent_input, 8002EE60 opponent_create_second_fighter, 8002EF3C player_create_actor, 8002FC24 opponent_enter_mirrored, 8002FE20 fighter_set_start_x |
| Actor motion (12) | 8002FF18 fighter_place_on_floor, 800311C4 actor_align_bottom_to_floor_line, 80031CA8 actor_set_velocity_toward_opponent, 80031EF0 actor_face_opponent, 80031F70 actor_face_x, 80032734 actor_set_velocity_from_opponent, 80033BB4 fighter_hang_or_land, 800341AC fighter_fall_to_floor, 80034B38 actor_reduce_block_push, 80035050 actor_slow_horizontal, 8004D0F0 actor_flip_and_shift_x, 8005BAE4 throw_copy_velocity_to_staged_actor |
| Actor rendering (3) | 8005A3DC actor_scale_channels, 8005DA5C palette_scale_triples_12, 8005DC10 palette_scale_triples_8 |
| Animation (11) | 8002FF50 fighter_loop_idle, 80030064 fighter_loop_primary_13, 80030318 animation_seek_secondary_terminator, 80030400 animation_skip_phases, 80034510 animation_token_spawn_actor, 8003D814 animation_play_secondary_1, 8003D840 animation_play_secondary_2, 8003D8DC animation_play_secondary_5, 8004CD7C projectile_setup_rate_from_velocity, 80054774 animation_play_primary_backward, 8005BAA4 fighter_show_last_get_up_frame |
| Audio (10) | 800334F4 sfx_restart_after_delay, 800400E4 fire_god_voice_is_playing, 80057884 sfx_play_hit_7_or_8, 800578D8 sfx_play_hit_9_or_10, 8005792C sfx_play_hit_11_or_12, 80057980 sfx_play_hit_37_or_38, 800579D4 sfx_play_hit_39_or_40, 80057A28 sfx_play_hit_3_or_4, 80057A7C sfx_play_hit_5_or_6, 80057AD0 sfx_play_block |
| Collision (2) | 80034C8C actor_wall_distances, 80034D80 trigger_test_wall_boxes |
| Combat (15) | 8002B74C fighter_show_in_front, 8002E300 player_opponent_in_close_range, 8002E41C player_opponent_in_close_range_b, 80031D00 player_find_nearest_opponent, 80031DDC controller_opponent_side, 80031EBC controller_opponent_side_inverted, 80034458 player_faces_current, 80034498 actor_faces_actor, 800344F4 actor_history_side, 8004CF3C strike_test_contact_by_index, 8004D18C controller_opponent_was_hit, 8004DB90 strike_target_is_airborne, 800532B4 action_record_for_opponent, 800536F8 history_push_attack, 80055F7C enemy_store_opponent_history |
| Combat effects (23) | 8003DEF4 enemy_rising_strike_splash, 8003E448 water_god_defeat_splash, 8003F3A4 enemy_staged_projectile_impact, 8003FE88 fire_god_random_effect, 80041328 actor_shake_twelve_ticks, 80042C78 assassin_3_thrown_effect_impact, 80045048 quan_chi_flying_effect_leave, 8004611C enemy_pulse_inward_process, 8004621C enemy_pulse_outward_process, 800466C0 quan_chi_thrown_effect_impact, 80047318 shinnok_launch_effect_process, 80047BC8 shinnok_thrown_effect_impact, 8004BA4C special_ice_impact, 8004F6A0 blood_burst_from_back, 800504C4 hit_spawn_blood, 8005DEF4 debris_tick_airborne, 8005DF48 debris_run_piece_f90, 8005E530 debris_run_piece_fbc, 8005E7F4 debris_run_piece_f98, 8005EAD4 hit_blood_process, 8005ED88 hit_blood_start, 8005EDD4 effect_blood_unlimited, 8005FEBC effect_water_splash |
| Combat reactions (155) | 8003D350 throw_victim_get_up, 8003D370 throw_victim_slammed, 8003E5F8 water_god_defeat_sequence, 80040520 fire_god_grab_release, 800443B0 reaction_thrown_into_background, 800447BC quan_chi_defeat_player_process, 80044874 quan_chi_defeat_standing, 8004E0C0 reaction_wait_for_replacement, 8004E0E8 reaction_stumble_at_39999, 8004E12C reaction_overlay_effect, 8004E290 reaction_stumble_at_64ccc, 8004E2D4 reaction_knockdown_back, 8004E3F0 reaction_knockdown_off_ledge, 8004E530 reaction_light_stagger, 8004E6A8 reaction_moving_object_push, 8004E728 reaction_ice_floor_hold, 8004E8E4 reaction_hazard_hit_process, 8004E904 reaction_hazard_hit, 8004EB70 reaction_model_contact, 8004EDB8 reaction_moving_model_hit, 8004EF08 reaction_hazard_launch, 8004F468 reaction_hazard_launch_by_mode, 8004F7F8 reaction_animated_trap, 8004FD64 reaction_hazard_push_signed, 8004FF60 reaction_high_hit, 80050050 reaction_high_hit_air_launch, 80050198 reaction_air_launch_get_up, 80050288 reaction_high_hit_slow, 80050390 reaction_long_high_hit_airborne, 80050590 reaction_heavy_low_launch, 800506A0 reaction_heavy_uppercut_launch, 80050CAC reaction_shaking_rise, 80050DBC reaction_shaking_high_rise, 80050ECC reaction_straight_up_launch, 80051028 reaction_heavy_stumble, 800510D8 reaction_water_hazard, 80051218 reaction_delayed_push_back, 800513AC reaction_lie_and_wait, 800514F0 fighter_mark_defeated, 80051548 reaction_metal_light_stagger, 800515BC reaction_cry_light_stagger, 8005163C reaction_run_light_stagger, 800516B4 reaction_light_stagger_second_sound, 8005178C reaction_sweep_armed, 800518AC reaction_sweep, 80051B10 reaction_sweep_fall, 80051C90 reaction_launch_disarmed, 80051DA0 reaction_shaking_launch_507, 80051E3C reaction_sweep_fall_disarmed, 80051EB0 reaction_run_launch, 80051F5C reaction_light_hit, 80052064 reaction_decaying_push, 80052278 reaction_decaying_long_push, 8005248C reaction_light_hit_by_stance, 800525E4 reaction_light_hit_airborne, 80052700 reaction_push_attacker_from_corner, 80052788 fighter_wall_behind, 80052810 fighter_wall_ahead, 80052C74 reaction_disarmed_launch, 80052CF4 reaction_run_block_hook, 80052D30 reaction_limit_streak_6_4, 80052D54 reaction_limit_streak_5_3, 80052D78 reaction_limit_hit_streak, 80052E40 reaction_push_attacker_velocity, 80052E68 reaction_push_corner_after_one_block, 80052E88 reaction_push_corner_after_one_hit, 80052EA8 action_pushback_process, 80052FD8 throw_copy_velocity_to_partner, 800532F8 reaction_air_low_launch, 8005338C reaction_air_knockdown_corner, 800533C8 reaction_airborne_knockdown, 80053410 reaction_knockdown, 800534BC reaction_stumble, 80053674 reaction_begin_facing_opponent, 800536B0 reaction_begin_facing_x, 80053758 reaction_block_push_slot_4, 800537B4 reaction_block_shake_and_stumble, 80053828 reaction_block_push_corner_1, 80053858 reaction_block_with_sound, 80053880 reaction_block_silent, 800538A0 reaction_block_standard, 800538F0 reaction_block_pull, 80053948 reaction_block_shake_in_place, 80053988 reaction_block_one_shake, 800539CC reaction_block_one_shake_silent, 80053A08 reaction_block_two_shakes, 80053A4C reaction_block_stun, 80053A98 reaction_block_return, 80053BD8 fighter_block_slot, 80053C0C reaction_block_shake, 80053CCC reaction_hold_block_frame, 80053D28 fighter_fall_and_recover, 80053DA8 fighter_dissolve_after_defeat, 80053E8C fighter_dissolve_by_kind, 80054158 fighter_land_hard, 800541D4 fighter_land_knockdown, 80054218 fighter_get_up, 80054650 actor_push_from_opponent, 800546E8 fighter_play_landing_sound, 80054994 fighter_get_up_stub, 80054B20 reaction_heavy_hit_in_place, 80054C44 reaction_held_stagger_a, 80054D6C reaction_held_stagger_b, 80054E94 reaction_held_stagger_by_kind, 80054FE8 reaction_held_stagger, 8005507C reaction_heavy_launch_plain, 800551A4 reaction_heavy_launch_by_kind, 800552FC reaction_heavy_launch, 80055364 reaction_heavy_high_launch, 8005546C reaction_restart_long_launch, 800554F4 reaction_long_launch_disarmed, 800555B4 reaction_long_launch, 80055730 fighter_play_hit_frame_and_exit, 800557E0 reaction_freeze_by_clone, 80055800 reaction_freeze, 80055B18 reaction_thaw, 80055BD8 reaction_block_restart_long_push, 80055C60 reaction_block_long_push, 80055CBC reaction_block_hard_push, 80055D18 reaction_block_push_corner_a, 80055D78 reaction_block_push_corner_b, 80055DD8 reaction_block_push_corner_3, 80055E34 reaction_push_corner_after_three_blocks, 80055E54 reaction_push_corner_by_streak, 80055E9C reaction_block_stumble, 80055FE0 fighter_lie_still_then_get_up, 80057098 fighter_defeat_process, 80057B04 reaction_metal_launch, 80057C14 reaction_metal_launch_toward, 80057D64 reaction_block_projectile_burst, 80057DFC reaction_burst_slow_push, 80057EDC reaction_rising_launch, 80057FE8 reaction_return_at_once, 80057FF0 reaction_bloody_stumble, 80058134 reaction_stumble_with_cry, 800581E4 reaction_shake_push_then_stumble, 80058354 reaction_hard_push_then_stumble, 800584C0 reaction_hold_get_up_pose, 8005854C reaction_double_push, 80058660 reaction_launch_attacker_way, 80058754 reaction_double_push_shake, 80058884 reaction_ground_pound_push, 800588F4 reaction_wait_for_attacker, 80058930 reaction_slam_and_bounce, 80058BA8 reaction_shake_and_stumble, 80058C60 reaction_bloody_launch, 80058D88 reaction_bloody_light_hit, 80058EB0 reaction_pulled_over_attacker, 80058F9C reaction_held_push, 80059208 reaction_shaking_launch, 800592D8 shinnok_light_hit, 8005938C shinnok_decaying_push, 8005AA00 fighter_wait_forever, 8005ABD0 fighter_show_floor_impact, 8005AC2C fighter_bounce_and_land |
| Combos (12) | 8004D280 player_kick_combo, 8004D3A8 player_punch_combo, 8004D4C0 combo_run, 8004D764 combo_match_input, 8004D9A8 combo_select_animation, 8004D9FC combo_clear_presses, 8004DA84 combo_test_store_controller *p*, 8004DA94 combo_test_never, 8004DA9C combo_test_back, 8004DAC4 combo_test_up, 8004DAEC combo_test_down, 8004DB14 combo_test_toward |
| Controller input (9) | 8002B16C player_test_block_input, 8002B1F8 player_read_jump_direction, 8002B234 player_wait_jump_direction, 8002B6B0 controller_test_toward_input, 8002B6F4 controller_test_back_input, 8002B72C controller_test_input, 80032C2C input_history_step_back, 80032C5C input_history_press_ring, 80032C98 input_history_release_ring |
| Enemy decisions (5) | 8002F5CC fighter_pursue_with_random_moves, 8002F8C4 fighter_pursue_with_jabs, 80054680 fighter_park_for_other_class, 80055ED4 enemy_act_wait_for_opponent, 80055F08 fighter_wait_for_opponent_action |
| Enemy specials (75) | 8003CFF4 enemy_grab_and_throw, 8003D3D4 enemy_leaping_slam, 8003D86C fighter_leap_secondary_3, 8003D908 water_god_appear_under_player, 8003DA84 enemy_launch_rising_strikes, 8003DB74 enemy_rising_strike_process, 8003E0DC enemy_launch_ground_strike, 8003E170 enemy_ground_strike_process, 8003E2B4 enemy_play_vanish, 8003E2FC enemy_reappear_near_player, 8003F180 water_god_appear_with_uppercut, 8003F5FC enemy_staged_projectile_flight, 8003F820 enemy_launch_ground_projectile, 8003FA08 enemy_launch_raised_projectile, 8003FFC4 fire_god_uppercut, 80040164 fire_god_short_flame, 80040224 fire_god_short_flame_process, 80040380 enemy_teleport_beside_player, 8004078C fire_god_advance, 80040970 fire_god_advance_effect, 80041094 enemy_teleport_dive_contact, 800412A0 enemy_teleport_dive_tick, 800413DC enemy_spear_process, 80041918 enemy_throw_spear, 80041ABC enemy_teleport_dive, 80041CA4 assassin_1_returning_projectile, 80041E54 enemy_looping_projectile_process, 80042590 enemy_throw_looping_projectile, 80042630 assassin_1_returning_attack, 80042690 assassin_3_strike, 800427A8 assassin_3_leap, 800429BC assassin_3_double_strike, 80042DB8 assassin_3_thrown_effect_flight, 80042FD4 assassin_3_throw_effect, 8004319C grunt_1_throw_projectile, 8004323C grunt_1_throw_low_projectile, 800432E0 enemy_projectile_with_rebound, 80043514 grunt_2_leap, 800436DC grunt_2_strike_record_3, 800437D8 grunt_2_strike_record_2, 800438D4 grunt_2_strike_record_0, 800439D8 enemy_pursue_stub, 800439E0 enemy_retreat_stub_a, 80043A10 enemy_retreat_stub_b, 80043A20 enemy_ground_pound, 80043DD4 grunt_fire_shot_record_4, 80043E00 grunt_fire_shot_record_1, 80043E2C grunt_fire_shot_record_2, 80043E58 grunt_fire_shot_record_5, 80043E84 grunt_fire_shot_record_3, 80043EB0 grunt_shot_process, 80044B34 actor_step_with_partner, 80044BEC quan_chi_palette_effect, 80045104 quan_chi_flying_effect_hold, 800451B0 quan_chi_flying_effect, 80046318 enemy_pulse_attack, 800465E0 quan_chi_thrown_effect_partner, 80046834 quan_chi_thrown_effect_flight, 800471C0 shinnok_hover_step, 80047414 shinnok_begin_attack, 80047480 shinnok_gesture, 800475D4 shinnok_held_effect_2, 80047AD0 shinnok_held_effect_4, 80047D20 shinnok_thrown_effect_flight, 80048A5C shinnok_turn_to_player, 80048B4C shinnok_adjust_distance, 80048CF0 shinnok_taunt, 80048D90 shinnok_decide, 800492DC assassin_2_dash, 80049434 assassin_2_retreating_strike, 80049540 assassin_2_strike, 80049668 assassin_2_projectile, 800498A8 assassin_2_throw_projectile, 80049940 assassin_2_kick_pair, 80049AA8 assassin_2_punch_pair |
| Particle effects (1) | 8005F54C particle_set_deltas |
| Player moves (54) | 8002B08C input_count_rapid_jumps, 8002B2B0 player_rise_from_crouch, 8002B2E4 player_enter_crouch, 8002B344 player_enter_crouch_block, 8002B394 player_directional_jump, 8002B574 player_directional_jump_tick, 8002B640 sfx_play_every_eighth_tick, 8002E978 action_run_strike_window, 8002FBD4 player_move_low_kick_record_1, 80031FB4 fighter_vertical_jump, 800320A4 fighter_land_vertical_jump, 8003278C player_leave_block, 80032810 fighter_enter_block, 80032B48 fighter_land_directional_jump, 80032E9C enemy_move_low_kick_record_1, 80032EBC player_move_high_kick, 80032EDC player_move_sweep, 80032EFC player_move_uppercut, 80032F1C player_move_crouch_low_kick, 80032F3C player_move_crouch_high_kick, 80032F5C player_move_crouch_punch, 80032F7C player_move_roundhouse, 80032F9C player_move_low_kick, 80032FBC player_run_move, 80033010 player_crouch_punch, 800330C0 player_crouch_high_kick, 80033174 player_crouch_low_kick, 80033218 player_roundhouse, 800332F8 player_low_kick, 80033384 player_high_kick, 80033408 player_sweep, 8003354C player_uppercut, 80033880 player_run_standing_kick, 800338E8 action_run_recovery, 80033914 player_vertical_jump_attack, 80033CC8 player_somersault_kick, 80033E48 player_somersault_punch, 80033FC8 player_poll_air_strike, 8003BA64 fighter_show_landing, 8003CD84 player_move_24_missing, 8003CDA4 player_move_10_missing, 8003CDC4 player_move_9_missing, 8003CDE4 player_move_8_missing, 8003CE04 player_move_7_missing, 8003CE24 player_move_6_missing, 8003CE44 player_move_4_missing, 8003CE64 player_move_3_missing, 8003CE84 player_move_2_missing, 8003CEA4 player_move_1_missing, 8003CEC4 player_move_0_missing, 80049FF4 special_fall_after_air_special, 8004A0AC fighter_land_and_exit, 8005AAE4 fighter_drop_from_air_action, 8005AB38 fighter_drop_from_air_and_exit |
| Player state (12) | 8002B0D4 actor_test_current_kind, 80032880 action_begin, 80034A20 fighter_is_low, 8003CEE4 player_toggle_pursuit_pause, 80049F90 action_begin_special, 8004B558 action_end, 8004CB94 player_wait_projectile_recovery, 8004CF28 player_begin_projectile_recovery, 8004D1BC action_begin_by_mode, 8004D370 player_wait_and_recover, 80055FBC controller_is_player, 8005ABA0 – *p* |
| Process scheduling (1) | 8005DDC4 effect_poll_stub_forever |
| Save storage (6) | 8003C1D0 save_pak_is_usable_or_full, 8003C2E8 save_read_buffer, 8003C42C save_write_buffer, 8003C6D8 pad_repair_accessory, 8003C748 save_checksum, 8003C780 save_initialize_buffer |
| Special moves (55) | 8003C7E0 input_run_release_stub, 8003C7E8 input_run_press_stub, 8003C7F0 input_event_6_press_stub, 8003C7F8 combo_scan_token_9_right, 8003C820 combo_scan_token_8_left, 8003C848 input_high_kick_press, 8003C8AC controller_transfer_to_tagged, 8003C94C input_low_kick_press, 8003C984 input_block_press, 8003C9F8 special_try_slide, 8003CAF4 special_try_super_slide, 8003CCA8 input_buttons_equal, 8003CCF8 input_test_extra_buttons, 8003CD50 input_action_buttons, 8003CF24 combo_entry_turn_right, 8003CF58 combo_entry_turn_left, 8003CFAC special_slide_entry, 80049BE8 special_uppercut_entry, 80049C84 special_ice_up_entry, 80049CB0 special_ice_down_entry, 80049CDC special_polar_blast_unused, 80049E10 projectile_side_exists, 8004A1DC combo_test_facing_left, 8004A204 combo_test_facing_right, 8004A434 special_can_ice_up, 8004A4A4 special_can_ice_down, 8004A514 special_can_scripted_uppercut, 8004A684 special_can_spend_full_mana, 8004A744 special_any_opponent_frozen, 8004A888 combo_match_side_input, 8004AA20 special_empty_entry, 8004AA4C special_transfer, 8004B1D0 special_air_ice_shot, 8004B524 special_ice_finish, 8004B584 special_ice_point_blank, 8004BB64 special_ice_impact_process, 8004C920 special_ice_shower_far, 8004C974 special_ice_shower_near, 8004C9C8 special_ice_shower_on_opponent, 8004C9F0 special_ice_shower, 8004CA70 special_ice_shower_projectile, 8004CC50 projectile_run_flight, 8004CE40 projectile_remove_and_exit, 8004CE6C strike_store_record_pointer, 8004CEA4 player_stage_second_actor, 8004D05C projectile_stage_actor, 8005601C player_scripted_uppercut_effects, 80056780 boss_scripted_uppercut_defeat, 80059670 special_unused_entry, 800598BC special_ice_clone_process, 80059BEC special_ice_clone_shatter, 80059C80 special_ice_clone_shake, 80059FF0 special_slide, 8005A5C0 special_super_slide, 8005A750 special_slide_recover |
| Stage encounters (1) | 8003BE94 boss_wait_for_defeat |
| Stage falls (1) | 80036824 player_crushed_action |
| Stage mechanisms (5) | 8003A694 geometry_group_follow_offset, 8003A990 geometry_offset_increase_decrease, 8003ABF8 geometry_offset_decrease_increase, 8003ACB0 geometry_second_offset_decrease_increase, 8003AD68 geometry_second_offset_increase_decrease |
| Stage setup (5) | 8002EC78 stage_create_player, 80035578 continue_panel_run, 80035D34 stage_begin_scene_change, 80035F38 stage_reload_with_fade, 8003BF4C fighter_set_checkpoint_position |
| Stage triggers (5) | 80034B6C trigger_contains_actor, 80034BD0 trigger_test_actor_y, 80034C00 trigger_contains_y, 80034C2C trigger_test_x, 80034C60 trigger_test_y_unsigned |
| Throws (19) | 8002E538 throw_find_target, 8002E884 enemy_try_throw_counter, 8002E944 throw_action_process, 800405CC fire_god_grab, 8005AA28 throw_run_by_kind, 8005ACA0 debug_adjust_throw_offset, 8005AE80 throw_player, 8005B000 throw_hulk_monk_slams, 8005B2CC throw_grunt_1, 8005B350 throw_fire_god, 8005B424 throw_assassin_1, 8005B4D8 throw_undead_scorpion, 8005B584 throw_quan_chi, 8005B618 throw_assassin_2, 8005B6BC throw_victim_slide_out, 8005B754 throw_victim_launch_15, 8005B828 throw_victim_launch_40_short, 8005B8FC throw_victim_launch_30, 8005B9D0 throw_victim_launch_40 |
| Transform math (3) | 80034E40 clamp_add, 80034E58 clamp_subtract, 80037848 vector_normalize_xy |
