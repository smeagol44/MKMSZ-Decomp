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
| 02 | 80051F5C | func_80051F5C | 0/1 | - | 1C | action exit | 0 1 3 4 5 A C D E 11 12 13 14 1A 1B 1C 1D |
| 03 | 8005248C | func_8005248C | 0/1 | - | 1D | action exit | 0 4 6 9 A B D E 11 12 13 14 1B 1C 1D |
| 04 | 800518AC | reaction_sweep | 0/2 | - | 1F | get-up | 0 1 3 4 A C D F 11 12 13 1A 1B 1C 1D |
| 05 | 80050050 | func_80050050 | 0/1 | push 0x48000 | 1D | action exit | 4 9 D E F 11 12 13 14 1C |
| 06 | 80050288 | func_80050288 | 0/1 | push 0x4F333 | 1D | action exit | 4 D 11 12 13 1C |
| 07 | 80050390 | func_80050390 | 0/1 | push 0x39999 | 1D | action exit | 4 D 11 12 13 1C |
| 08 | 800507D0 | reaction_uppercut_launch | 0/2 | launch 0x1CCCC, -0xF0A3D, 0x8EE1 | - | hard landing | 1 3 4 8 9 A B C D E F 11 12 13 14 1A 1B 1C 1D |
| 09 | 800515BC | func_800515BC | 0/0 | push 0x1CCCC | 1C | action exit | 4 9 D E 11 12 13 14 1B 1C 1D |
| 0A | 80051C90 | func_80051C90 | 0/2 | launch 0x2B333, -0x7851E, 0x7851 | 1E | get-up | 1 3 4 8 D E 11 12 14 1A 1B 1C 1D |
| 0B | 800516B4 | func_800516B4 | 0/1 | push 0x1CCCC | 1C | action exit | 1 3 4 9 D E 11 12 13 14 1A 1C |
| 0C | 80052898 | reaction_grid_launch | 0/2 | launch 0x56666, -0x875C2, 0x8EE1 | - | knockdown landing | 1 3 4 9 A C D 11 12 13 14 1A 1B 1C 1D |
| 0D | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | 9 10 |
| 0E | 8005507C | func_8005507C | 0/2 | launch 0x39999, -0x7851E, 0x7851 | - | knockdown landing | - |
| 0F | 80054C44 | func_80054C44 | 0/2 | push 0x2B333 | 1C | action exit | 13 1C |
| 10 | 80054B20 | func_80054B20 | 0/0 | - | 1C | action exit | - |
| 11 | 80054E94 | func_80054E94 | 0/2 | push 0x2B333 | 1C | action exit | - |
| 12 | 800551A4 | func_800551A4 | 0/2 | launch 0x39999, -0x7851E, 0x7851 | - | knockdown landing | 1C |
| 13 | 80055364 | func_80055364 | 0/2 | launch 0x1CCCC, -0x90000, 0x7851 | - | knockdown landing | - |
| 14 | 800554F4 | func_800554F4 | 0/2 | launch 0x90000, -0x7851E, 0x7851 | - | knockdown landing | - |
| 15 | 800506A0 | func_800506A0 | 0/2 | launch 0x1CCCC, -0xF0A3D, 0x8EE1 | - | hard landing | - |
| 16 | 80054D6C | func_80054D6C | 0/2 | push 0x2B333 | 1C | action exit | - |
| 17 | 80050590 | func_80050590 | 0/4 | launch 0xE666, -0xB47AE, 0x5A3D | - | hard landing | - |
| 18 | 8004E12C | func_8004E12C | 2/0 | - | 20 | action exit | - |
| 19 | 8004E530 | reaction_light_stagger | 0/2 | push 0x4F333; push 0x0 | 1C | action exit | 4 11 12 |
| 1A | 80057B04 | func_80057B04 | 0/1 | launch 0x39999, -0x5A3D7, 0x8EE1 | - | knockdown landing | D |
| 1B | 80057DFC | func_80057DFC | 0/1 | push 0x10000 | 20 | action exit | C |
| 1C | 80057FE8 | func_80057FE8 | - | - | - | returns | 6 |
| 1D | 80057EDC | func_80057EDC | 0/1 | push 0x60000; launch 0xD, -0xA570A, 0x8EE1 | - | knockdown landing | 8 |
| 1E | 80057FF0 | func_80057FF0 | 0/1 | push 0x39999 | 20 | action exit | E 1C |
| 1F | 80058134 | func_80058134 | 0/1 | push 0x39999 | 20 | action exit | F 13 |
| 20 | 800581E4 | func_800581E4 | 0/1 | push 0x39999; push 0x2B333 | 1D 20 | action exit | F 13 |
| 21 | 80058354 | func_80058354 | 0/1 | push 0x56666; push 0x1CCCC | 1D 20 | action exit | F 13 1C |
| 22 | 800584C0 | func_800584C0 | 0/1 | - | 1E | waits | 9 |
| 23 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 24 | 80058884 | func_80058884 | 0/1 | push 0x28000 | 20 | action exit | - |
| 25 | 80057C14 | func_80057C14 | 0/1 | launch -0x39999, -0x5A3D7, 0x8EE1 | - | knockdown landing | D |
| 26 | 800588F4 | func_800588F4 | 0/1 | - | - | waits | 8 |
| 27 | 80051DA0 | func_80051DA0 | 0/0 | launch 0x2B333, -0x7851E, 0x7851 | 1E | get-up | 8 |
| 28 | 80058930 | func_80058930 | 0/1 | launch 0xACCCC, 0x4B333, 0x7851; launch 0x48000, -0x5A3D7, 0x7851 | - | get-up | 8 |
| 29 | 80058A3C | fire_launch_reaction | 0/1 | launch 0x1CCCC, -0x10EB85, 0x7851 | - | hard landing | C |
| 2A | 80058BA8 | func_80058BA8 | 0/1 | push 0x2B333 | 20 | action exit | 11 |
| 2B | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 2C | 80055800 | reaction_freeze | - | - | - | thaw | 4 11 12 18 |
| 2D | 8004E2D4 | reaction_knockdown_back | 0/2 | push 0x39999; launch 0x32666, -0x5A3D7, 0x5A3D | - | knockdown landing | 4 11 12 |
| 2E | 80052064 | func_80052064 | 0/1 | push 0x48000; push 0x0 | 1C | action exit | 0 2 4 11 12 |
| 2F | 80052278 | func_80052278 | 0/1 | push 0xACCCC; push 0x0 | 1C | action exit | - |
| 30 | 8005854C | func_8005854C | 0/1 | push 0x2B333; push 0x1CCCC | 1D 20 | action exit | 15 1D |
| 31 | 80058660 | func_80058660 | 0/1 | push 0x48000; launch 0xD, -0x4B333, 0x6947 | - | hard landing | 13 16 |
| 32 | 80058754 | func_80058754 | 0/1 | push 0x39999; push 0x48000 | 1D 20 | action exit | 17 1B 1D |
| 33 | 80050DBC | func_80050DBC | 0/4 | launch 0x1CCCC, -0x10EB85, 0x8EE1 | - | hard landing | B |
| 34 | 80050ECC | func_80050ECC | 0/4 | launch 0x0, -0xF0A3D, 0x8EE1 | - | hard landing | B |
| 35 | 80051028 | func_80051028 | 0/1 | push 0x39999 | 20 | action exit | B |
| 36 | 80058C60 | func_80058C60 | 0/2 | launch 0x56666, -0x875C2, 0x8EE1 | - | knockdown landing | 1C |
| 37 | 80058D88 | func_80058D88 | 0/0 | push 0x2B333 | 1D | action exit | 1C |
| 38 | 80058EB0 | func_80058EB0 | 0/1 | launch -0x32666, -0x7851E, 0x5A3D | - | knockdown landing | 1B |
| 39 | 80058F9C | func_80058F9C | 0/1 | push 0x30000 | 20 | action exit | 1B |
| 3A | 80059070 | func_80059070 | 0/1 | - | 31 | waits | 1B |
| 3B | 80045EFC | player_react_to_pulse | 0/1 | - | 20 | action exit | 1B |
| 3C | 80059208 | func_80059208 | 0/1 | launch 0x48000, -0x4B333, 0x6947 | - | hard landing | 1D |
| 3D | 800594A8 | func_800594A8 | 0/0 | - | 20 | action exit | 11 |
| 3E | 80051548 | func_80051548 | 0/0 | push 0x1CCCC | 1C | action exit | 1B |
| 3F | 80050CAC | func_80050CAC | 0/4 | launch 0x24000, -0xF0A3D, 0x8EE1 | - | hard landing | B |
| 40 | 80053988 | func_80053988 | 1/0 | - | - | block return | 0 1 2 3 4 5 6 8 9 A B C D E F 10 11 12 14 18 1A 1B 1C 1D |
| 41 | 80053858 | func_80053858 | 1/0 | push 0x2B333 | - | block return | 1 3 4 6 8 A B C D E 11 12 13 14 15 17 1A 1B 1C 1D |
| 42 | 80053758 | func_80053758 | 1/0 | push 0x48000 | - | block return | 0 1 2 3 4 8 9 A B C D E F 11 12 13 14 1A 1B 1C 1D |
| 43 | 80053A08 | func_80053A08 | 1/0 | - | - | block return | 0 1 3 4 9 A C D F 11 12 13 1A 1B 1C 1D |
| 44 | 80053880 | func_80053880 | 1/0 | push 0x2B333 | - | block return | - |
| 45 | 800539CC | func_800539CC | 1/0 | - | - | block return | 4 11 12 13 |
| 46 | 80053828 | func_80053828 | 1/0 | push 0x2B333 | - | block return | 0 1 3 4 8 9 A C D 11 12 13 14 1A 1B 1C 1D |
| 47 | 80055BD8 | func_80055BD8 | 1/0 | push 0x44666 | - | block return | 4 9 D E 11 12 13 14 1B 1C 1D |
| 48 | 80055E9C | func_80055E9C | - | push 0x39999 | 20 | action exit | - |
| 49 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4A | 80055D18 | func_80055D18 | 1/0 | push 0x2B333 | - | block return | 4 9 D E F 11 12 13 14 1C |
| 4B | 80055D78 | func_80055D78 | 1/0 | push 0x2B333 | - | block return | 4 D 11 12 13 1C |
| 4C | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4D | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4E | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 4F | 80055C60 | func_80055C60 | 1/0 | push 0x44666 | - | block return | - |
| 50 | 80053948 | func_80053948 | 1/0 | - | - | block return | - |
| 51 | 80055DD8 | func_80055DD8 | 1/0 | push 0x2B333 | - | block return | 0 1 3 4 5 6 9 A B C D E F 11 12 13 14 1A 1B 1C 1D |
| 52 | 80055CBC | func_80055CBC | 1/0 | push 0x52CCC | - | block return | - |
| 53 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 54 | 8004E0C0 | reaction_wait_for_replacement | - | - | - | waits | - |
| 55 | 800537B4 | func_800537B4 | 1/0 | push 0x64CCC; push 0x39999 | 20 | action exit | 8 C F 13 16 1C 1D |
| 56 | 80057D64 | func_80057D64 | 1/0 | push 0x64CCC; push 0x39999 | 20 | action exit | C |
| 57 | 80057EDC | func_80057EDC | 0/1 | push 0x60000; launch 0xD, -0xA570A, 0x8EE1 | - | knockdown landing | - |
| 58 | 800584C0 | func_800584C0 | 0/1 | - | 1E | waits | 9 |
| 59 | 800538F0 | func_800538F0 | 1/0 | push -0x2B333 | - | block return | D |
| 5A | 80059070 | func_80059070 | 0/1 | - | 31 | waits | 1B |
| 5B | 8004E12C | func_8004E12C | 2/0 | - | 20 | action exit | - |

## Special-move records

| Table | Record | Masks | Right | Left | Limit | Mode | Test | Entry |
|---|---|---|---|---|---|---|---|---|
| HP | 800B1028 | 10/10 | 9 7 9 | 8 7 8 | 60 | 0 | special_can_scripted_uppercut 8004A514 | special_uppercut_entry 80049BE8 |
| HP | 800B1054 | 10/10 | 8 8 9 | 9 9 8 | 60 | 0 | special_can_spend_full_mana 8004A684 | assembly 8004BD28 |
| HP | 800B1080 | 10/10 | 9 9 7 | 8 8 7 | 60 | 0 | can_freeze_on_contact 8005A9AC | player_freeze_on_contact 8005A7B4 |
| LP | 800B0F0C | 80/80 | 8 7 | 9 7 | 20 | 1 | func_8004A22C 8004A22C | func_8003CF8C 8003CF8C |
| LP | 800B0F38 | 80/80 | 9 7 | 8 7 | 20 | 1 | can_launch_ice_blast 8004A304 | func_80049C34 80049C34 |
| LK | 800B0F68 | 40/40 | 8 7 | 9 7 | 20 | 0 | special_can_ice_down 8004A4A4 | special_ice_down_entry 80049CB0 |
| HK | 800B0F98 | 20/20 | 9 7 | 8 7 | 20 | 0 | special_can_ice_up 8004A434 | special_ice_up_entry 80049C84 |
| unused right | 800B0FC8 | 2000/FFFF | 9 9 | 9 9 | 20 | 0 | func_8004A1DC 8004A1DC | func_8003CF24 8003CF24 |
| unused left | 800B0FF8 | 8000/FFFF | 8 8 | 8 8 | 20 | 0 | func_8004A204 8004A204 | func_8003CF58 8003CF58 |

## Ordinary moves with a strike window

| Move | Routine | Action | Slot | Strike | Period | Polls |
|---|---|---|---|---|---|---|
| 11 | func_8002FBD4 | 104 | E | 1 | 1 | 6 |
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
| 9 | func_8005B000 | throw_victim_launch_15 | 15 + 15 + 15 | 0x56666, -0x5A3D7, 0x7851 |
| C | func_8005B350 | throw_victim_launch_40_short | 40 | 0x48000, -0x5A3D7, 0x7851 |
| D | func_8005B424 | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |
| E | func_8005B2CC | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |
| 11 | func_8005B4D8 | throw_victim_slide_out | 30 | 0x9E666, -0xE199, 0x9666 |
| 12 | throw_player | throw_victim_slide_out | 30 | 0x9E666, -0xE199, 0x9666 |
| 13 | throw_pause_after_first_pose | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |
| 1B | func_8005B584 | throw_victim_launch_40 | 40 | 0x56666, -0x5A3D7, 0x7851 |
| 1C | func_8005B618 | throw_victim_launch_30 | 30 | 0x48000, -0x3C28F, 0x7851 |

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
| 9 | 20 | yes | yes | func_8005B000 | 801AE578 | 801AE578 | 2C084 | 2C108 | 2C18C | 72 | 200 | 6 | 90 | 3 | 150 | 10 |
| A | 16 | - | - | - | 800C2560 | 800C2560 | 20FC8 | 2104C | 210D0 | 6C | 200 | 8 | 90 | 3 | 18 | 10 |
| B | 22 | yes | - | - | 802D0E38 | 802D0E38 | 35E44 | 35F3C | 35E44 | 6C | 300 | 6 | 90 | 3 | A78 | 10 |
| C | 16 | - | - | func_8005B350 | 800C25B4 | 800C25B4 | 57A30 | 57A30 | 57A30 | 6C | 380 | 6 | 90 | 3 | 338 | 10 |
| D | 19 | yes | yes | func_8005B424 | 800C25B8 | 800C25B8 | 33EDC | 33F60 | 33FE4 | 6F | 400 | 4 | 70 | 3 | 300 | 10 |
| E | 18 | yes | - | func_8005B2CC | 802E7DC4 | 802E7DC4 | 25454 | 254D8 | 2555C | 6C | 200 | 6 | 90 | 3 | 960 | 10 |
| F | 16 | - | - | - | 802E83E4 | 802E83E4 | 1C6AC | 1C730 | 1C6AC | 6C | 200 | 6 | 90 | 3 | 70 | 10 |
| 10 | 16 | - | - | - | 802ECD78 | 802ECD78 | 246AC | 24940 | 246AC | 69 | 0 | 8 | 90 | 3 | 0 | 10 |
| 11 | 27 | yes | yes | func_8005B4D8 | 802C1998 | 802C1998 | 3F92C | 3F9E4 | 3FAC4 | 6C | 300 | 6 | 90 | 3 | 300 | 10 |
| 12 | 27 | - | - | throw_player | 802E6E48 | 802E6E48 | 458CC | 45950 | 458CC | 6C | AA | 6 | 90 | 3 | 300 | 10 |
| 13 | 23 | yes | - | throw_pause_after_first_pose | 800C255C | 800C255C | 3AE00 | 3AF08 | 3AF8C | 6C | 400 | 6 | 90 | 3 | 330 | 10 |
| 14 | 18 | - | - | - | 80111528 | 80111528 | 1FA7C | 1FB00 | 1FB84 | 69 | 180 | 6 | 90 | 3 | 60 | 10 |
| 15 | 3 | - | - | - | 80112008 | 80112008 | 1B7DC | 1B884 | 1B7DC | 69 | 1AA | 6 | 90 | 3 | 870 | 10 |
| 16 | 3 | - | - | - | 802C0FA0 | 802C0FA0 | 1C418 | 1C4C0 | 1C418 | 69 | 1AA | 8 | 90 | 3 | 8F0 | 10 |
| 17 | 3 | - | - | - | 80111ED0 | 80111ED0 | 1306C | 13114 | 1306C | 69 | 1AA | 6 | 90 | 3 | 8F0 | 10 |
| 18 | 3 | - | - | - | 802E823C | 802E823C | 19134 | 191B8 | 19134 | 69 | 300 | 6 | 90 | 3 | 8F0 | 10 |
| 19 | - | - | - | - | 0 | 0 | 0 | 0 | 0 | 6C | 100 | 6 | 90 | 3 | 0 | 10 |
| 1A | 16 | - | - | - | 801114C0 | 801114C0 | 1E050 | 1E0D8 | 1E050 | 6C | 180 | 6 | 90 | 3 | 20 | 10 |
| 1B | 29 | yes | yes | func_8005B584 | 802C1BFC | 802C1BFC | 4EA48 | 4EB4C | 4EA48 | 6C | 500 | 6 | 90 | 3 | 300 | 10 |
| 1C | 24 | yes | yes | func_8005B618 | 801AE714 | 801AE714 | 372F8 | 3737C | 372F8 | 6C | 400 | 6 | 90 | 3 | 300 | 10 |
| 1D | 25 | - | - | - | 802C19C0 | 802C19C0 | 2E564 | 2E5E8 | 2E564 | 7E | 600 | 6 | 90 | 3 | A70 | 10 |

## Function index

The 513 rows added by Sigma II. A dash marks a function that keeps its address
label, and *p* a partial row. The contracts are in `config/semantics/sigma2-*.tsv`.

| Subsystem | Functions |
|---|---|
| Actor bounds (5) | 80034AE8 –, 80035088 actor_left_view, 800353D0 point_outside_view, 8004CDB4 –, 8004CF80 – |
| Actor effects (2) | 8005DDF8 –, 8005F368 – |
| Actor lifecycle (5) | 8002E00C – *p*, 8002EE60 – *p*, 8002EF3C player_create_actor, 8002FC24 –, 8002FE20 fighter_set_start_x |
| Actor motion (12) | 8002FF18 fighter_place_on_floor, 800311C4 –, 80031CA8 actor_set_velocity_toward_opponent, 80031EF0 actor_face_opponent, 80031F70 actor_face_x, 80032734 actor_set_velocity_from_opponent, 80033BB4 fighter_hang_or_land, 800341AC fighter_fall_to_floor, 80034B38 actor_reduce_block_push, 80035050 –, 8004D0F0 –, 8005BAE4 – |
| Actor rendering (3) | 8005A3DC –, 8005DA5C –, 8005DC10 – |
| Animation (11) | 8002FF50 fighter_loop_idle, 80030064 –, 80030318 animation_seek_secondary_terminator, 80030400 animation_skip_phases, 80034510 –, 8003D814 –, 8003D840 –, 8003D8DC –, 8004CD7C –, 80054774 –, 8005BAA4 – |
| Audio (10) | 800334F4 –, 800400E4 –, 80057884 –, 800578D8 –, 8005792C –, 80057980 –, 800579D4 –, 80057A28 –, 80057A7C –, 80057AD0 – |
| Collision (2) | 80034C8C actor_wall_distances, 80034D80 – |
| Combat (16) | 8002B74C fighter_show_in_front, 8002BA04 strike_test_contact, 8002E300 player_opponent_in_close_range, 8002E41C –, 80031D00 player_find_nearest_opponent, 80031DDC controller_opponent_side, 80031EBC –, 80034458 player_faces_current, 80034498 actor_faces_actor, 800344F4 actor_history_side, 8004CF3C strike_test_contact_by_index, 8004D18C –, 8004DB90 strike_target_is_airborne, 800532B4 –, 800536F8 history_push_attack, 80055F7C – |
| Combat effects (23) | 8003DEF4 –, 8003E448 –, 8003F3A4 enemy_staged_projectile_impact, 8003FE88 –, 80041328 –, 80042C78 –, 80045048 –, 8004611C –, 8004621C –, 800466C0 –, 80047318 –, 80047BC8 –, 8004BA4C –, 8004F6A0 –, 800504C4 hit_spawn_blood, 8005DEF4 –, 8005DF48 –, 8005E530 –, 8005E7F4 –, 8005EAD4 hit_blood_process, 8005ED88 hit_blood_start, 8005EDD4 –, 8005FEBC – |
| Combat reactions (155) | 8003D350 –, 8003D370 –, 8003E5F8 –, 80040520 –, 800443B0 –, 800447BC –, 80044874 –, 8004E0C0 reaction_wait_for_replacement, 8004E0E8 –, 8004E12C –, 8004E290 –, 8004E2D4 reaction_knockdown_back, 8004E3F0 reaction_knockdown_off_ledge, 8004E530 reaction_light_stagger, 8004E6A8 –, 8004E728 – *p*, 8004E8E4 –, 8004E904 reaction_hazard_hit, 8004EB70 –, 8004EDB8 –, 8004EF08 –, 8004F468 –, 8004F7F8 –, 8004FD64 –, 8004FF60 reaction_high_hit, 80050050 –, 80050198 –, 80050288 –, 80050390 –, 80050590 –, 800506A0 –, 80050CAC –, 80050DBC –, 80050ECC –, 80051028 –, 800510D8 –, 80051218 –, 800513AC –, 800514F0 –, 80051548 –, 800515BC –, 8005163C reaction_run_light_stagger, 800516B4 –, 8005178C –, 800518AC reaction_sweep, 80051B10 reaction_sweep_fall, 80051C90 –, 80051DA0 –, 80051E3C –, 80051EB0 reaction_run_launch, 80051F5C –, 80052064 –, 80052278 –, 8005248C –, 800525E4 reaction_light_hit_airborne, 80052700 reaction_push_attacker_from_corner, 80052788 fighter_wall_behind, 80052810 fighter_wall_ahead, 80052C74 –, 80052CF4 –, 80052D30 –, 80052D54 –, 80052D78 reaction_limit_hit_streak, 80052E40 –, 80052E68 –, 80052E88 –, 80052EA8 action_pushback_process, 80052FD8 –, 800532F8 –, 8005338C –, 800533C8 reaction_airborne_knockdown, 80053410 reaction_knockdown, 800534BC reaction_stumble, 80053674 –, 800536B0 –, 80053758 –, 800537B4 –, 80053828 –, 80053858 –, 80053880 –, 800538A0 reaction_block_standard, 800538F0 –, 80053948 –, 80053988 –, 800539CC –, 80053A08 –, 80053A4C reaction_block_stun, 80053A98 reaction_block_return, 80053BD8 –, 80053C0C reaction_block_shake, 80053CCC –, 80053D28 fighter_fall_and_recover, 80053DA8 –, 80053E8C –, 80054158 fighter_land_hard, 800541D4 fighter_land_knockdown, 80054218 fighter_get_up, 80054650 –, 800546E8 fighter_play_landing_sound, 80054994 –, 80054B20 –, 80054C44 –, 80054D6C –, 80054E94 –, 80054FE8 reaction_held_stagger, 8005507C –, 800551A4 –, 800552FC reaction_heavy_launch, 80055364 –, 8005546C –, 800554F4 –, 800555B4 reaction_long_launch, 80055730 –, 800557E0 –, 80055800 reaction_freeze, 80055B18 reaction_thaw, 80055BD8 –, 80055C60 –, 80055CBC –, 80055D18 –, 80055D78 –, 80055DD8 –, 80055E34 –, 80055E54 –, 80055E9C –, 80055FE0 –, 80057098 fighter_defeat_process, 80057B04 –, 80057C14 –, 80057D64 –, 80057DFC –, 80057EDC –, 80057FE8 –, 80057FF0 –, 80058134 –, 800581E4 –, 80058354 –, 800584C0 –, 8005854C –, 80058660 –, 80058754 –, 80058884 –, 800588F4 –, 80058930 –, 80058BA8 –, 80058C60 –, 80058D88 –, 80058EB0 –, 80058F9C –, 80059208 –, 800592D8 –, 8005938C –, 8005AA00 –, 8005ABD0 –, 8005AC2C – |
| Combos (12) | 8004D280 player_kick_combo, 8004D3A8 player_punch_combo, 8004D4C0 combo_run, 8004D764 combo_match_input, 8004D9A8 combo_select_animation, 8004D9FC combo_clear_presses, 8004DA84 – *p*, 8004DA94 –, 8004DA9C combo_test_back, 8004DAC4 combo_test_up, 8004DAEC combo_test_down, 8004DB14 combo_test_toward |
| Controller input (9) | 8002B16C player_test_block_input, 8002B1F8 player_read_jump_direction, 8002B234 player_wait_jump_direction, 8002B6B0 controller_test_toward_input, 8002B6F4 controller_test_back_input, 8002B72C controller_test_input, 80032C2C input_history_step_back, 80032C5C input_history_press_ring, 80032C98 input_history_release_ring |
| Enemy decisions (5) | 8002F5CC – *p*, 8002F8C4 – *p*, 80054680 – *p*, 80055ED4 –, 80055F08 – |
| Enemy specials (75) | 8003CFF4 enemy_grab_and_throw, 8003D3D4 – *p*, 8003D86C – *p*, 8003D908 –, 8003DA84 enemy_launch_rising_strikes, 8003DB74 enemy_rising_strike_process, 8003E0DC enemy_launch_ground_strike, 8003E170 enemy_ground_strike_process, 8003E2B4 enemy_play_vanish, 8003E2FC enemy_reappear_near_player, 8003F180 –, 8003F5FC enemy_staged_projectile_flight, 8003F820 enemy_launch_ground_projectile, 8003FA08 enemy_launch_raised_projectile, 8003FFC4 –, 80040164 –, 80040224 –, 80040380 enemy_teleport_beside_player, 8004078C –, 80040970 –, 80041094 –, 800412A0 –, 800413DC enemy_spear_process, 80041918 enemy_throw_spear, 80041ABC enemy_teleport_dive, 80041CA4 –, 80041E54 –, 80042590 enemy_throw_looping_projectile, 80042630 –, 80042690 –, 800427A8 –, 800429BC –, 80042DB8 –, 80042FD4 –, 8004319C –, 8004323C –, 800432E0 enemy_projectile_with_rebound, 80043514 –, 800436DC –, 800437D8 –, 800438D4 –, 800439D8 –, 800439E0 –, 80043A10 –, 80043A20 enemy_ground_pound, 80043DD4 –, 80043E00 –, 80043E2C –, 80043E58 –, 80043E84 –, 80043EB0 grunt_shot_process, 80044B34 actor_step_with_partner, 80044BEC –, 80045104 –, 800451B0 –, 80046318 enemy_pulse_attack, 800465E0 –, 80046834 –, 800471C0 shinnok_hover_step, 80047414 –, 80047480 –, 800475D4 –, 80047AD0 –, 80047D20 –, 80048A5C shinnok_turn_to_player, 80048B4C shinnok_adjust_distance, 80048CF0 –, 80048D90 shinnok_decide, 800492DC –, 80049434 –, 80049540 –, 80049668 –, 800498A8 –, 80049940 –, 80049AA8 – |
| Particle effects (1) | 8005F54C – |
| Player moves (54) | 8002B08C – *p*, 8002B2B0 player_rise_from_crouch, 8002B2E4 player_enter_crouch, 8002B344 player_enter_crouch_block, 8002B394 player_directional_jump, 8002B574 player_directional_jump_tick, 8002B640 –, 8002E978 action_run_strike_window, 8002FBD4 –, 80031FB4 fighter_vertical_jump, 800320A4 fighter_land_vertical_jump, 8003278C player_leave_block, 80032810 fighter_enter_block, 80032B48 fighter_land_directional_jump, 80032E9C –, 80032EBC player_move_high_kick, 80032EDC player_move_sweep, 80032EFC player_move_uppercut, 80032F1C player_move_crouch_low_kick, 80032F3C player_move_crouch_high_kick, 80032F5C player_move_crouch_punch, 80032F7C player_move_roundhouse, 80032F9C player_move_low_kick, 80032FBC player_run_move, 80033010 player_crouch_punch, 800330C0 player_crouch_high_kick, 80033174 player_crouch_low_kick, 80033218 player_roundhouse, 800332F8 player_low_kick, 80033384 player_high_kick, 80033408 player_sweep, 8003354C player_uppercut, 80033880 player_run_standing_kick, 800338E8 action_run_recovery, 80033914 player_vertical_jump_attack, 80033CC8 player_somersault_kick, 80033E48 player_somersault_punch, 80033FC8 player_poll_air_strike, 8003BA64 –, 8003CD84 –, 8003CDA4 –, 8003CDC4 –, 8003CDE4 –, 8003CE04 –, 8003CE24 –, 8003CE44 –, 8003CE64 –, 8003CE84 –, 8003CEA4 –, 8003CEC4 –, 80049FF4 –, 8004A0AC fighter_land_and_exit, 8005AAE4 –, 8005AB38 – |
| Player state (12) | 8002B0D4 actor_test_current_kind, 80032880 action_begin, 80034A20 fighter_is_low, 8003CEE4 – *p*, 80049F90 action_begin_special, 8004B558 –, 8004CB94 –, 8004CF28 –, 8004D1BC action_begin_by_mode, 8004D370 –, 80055FBC controller_is_player, 8005ABA0 – *p* |
| Process scheduling (1) | 8005DDC4 – *p* |
| Save storage (6) | 8003C1D0 –, 8003C2E8 save_read_buffer, 8003C42C save_write_buffer, 8003C6D8 –, 8003C748 save_checksum, 8003C780 save_initialize_buffer |
| Special moves (55) | 8003C7E0 –, 8003C7E8 –, 8003C7F0 –, 8003C7F8 –, 8003C820 –, 8003C848 input_high_kick_press, 8003C8AC – *p*, 8003C94C input_low_kick_press, 8003C984 input_block_press, 8003C9F8 special_try_slide, 8003CAF4 special_try_super_slide, 8003CCA8 input_buttons_equal, 8003CCF8 input_test_extra_buttons, 8003CD50 input_action_buttons, 8003CF24 –, 8003CF58 –, 8003CFAC special_slide_entry, 80049BE8 special_uppercut_entry, 80049C84 special_ice_up_entry, 80049CB0 special_ice_down_entry, 80049CDC –, 80049E10 –, 8004A1DC –, 8004A204 –, 8004A434 special_can_ice_up, 8004A4A4 special_can_ice_down, 8004A514 special_can_scripted_uppercut, 8004A684 special_can_spend_full_mana, 8004A744 special_any_opponent_frozen, 8004A888 –, 8004AA20 –, 8004AA4C special_transfer, 8004B1D0 special_air_ice_shot, 8004B524 special_ice_finish, 8004B584 special_ice_point_blank, 8004BB64 special_ice_impact_process, 8004C920 –, 8004C974 –, 8004C9C8 –, 8004C9F0 –, 8004CA70 –, 8004CC50 projectile_run_flight, 8004CE40 –, 8004CE6C – *p*, 8004CEA4 – *p*, 8004D05C projectile_stage_actor, 8005601C – *p*, 80056780 – *p*, 80059670 –, 800598BC special_ice_clone_process, 80059BEC special_ice_clone_shatter, 80059C80 special_ice_clone_shake, 80059FF0 special_slide, 8005A5C0 special_super_slide, 8005A750 special_slide_recover |
| Stage encounters (1) | 8003BE94 – |
| Stage falls (1) | 80036824 – *p* |
| Stage mechanisms (5) | 8003A694 – *p*, 8003A990 –, 8003ABF8 –, 8003ACB0 –, 8003AD68 – |
| Stage setup (5) | 8002EC78 – *p*, 80035578 – *p*, 80035D34 – *p*, 80035F38 stage_reload_with_fade, 8003BF4C fighter_set_checkpoint_position |
| Stage triggers (5) | 80034B6C trigger_contains_actor, 80034BD0 –, 80034C00 trigger_contains_y, 80034C2C –, 80034C60 – |
| Throws (19) | 8002E538 throw_find_target, 8002E884 enemy_try_throw_counter, 8002E944 throw_action_process, 800405CC –, 8005AA28 throw_run_by_kind, 8005ACA0 –, 8005AE80 throw_player, 8005B000 –, 8005B2CC –, 8005B350 –, 8005B424 –, 8005B4D8 –, 8005B584 –, 8005B618 –, 8005B6BC throw_victim_slide_out, 8005B754 throw_victim_launch_15, 8005B828 throw_victim_launch_40_short, 8005B8FC throw_victim_launch_30, 8005B9D0 throw_victim_launch_40 |
| Transform math (3) | 80034E40 –, 80034E58 –, 80037848 vector_normalize_xy |
