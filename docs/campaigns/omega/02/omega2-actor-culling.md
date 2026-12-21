# Omega II · Resident actor bounds check

At 98372be the direct-call census covers the entire resident interval
80063748–80063A5C (788 bytes, zero shared). The preceding function
ends at the entry and the following match starts after the return and
delay slot. [80063C3C](../../../../src/n64/resident/actors/segment_wp_80063c3c.c) calls at 80063C6C,
80063C88 and 80063CA4 for controller types 2, 3 and 4 respectively. The
caller checks both the player controller and each search result.
The function expects live character actors. [Character setup](../../../../src/n64/resident/actors/character_spawn.c)
sets the controller actor and copies the tag into actor +0xF8. As in the
MKMSZ-Randomizer Wiki *Data Structures and Encodings* stream description,
slots at 801AE720 have stride eight. Preserve the signed index load and
the separate halfword updates at +0 and +4.

The distance and bounds tests operate in different units. Only the
latter shift the actor coordinates right eight. Preserve both tests,
including the repeated 0x502 comparison on the same action halfword.
An actor can pass the distance test and then run a second removal path.
[80024B00](../../../../src/n64/resident/mixed/actors.c) and [80028408](../../../../src/n64/resident/mixed/controller.c) relink
list entries without clearing the actor pointer, position or slot.
There is no wait or intervening allocation. A second removal can thus
update the slot again even though the searches no longer find the
released records. This is static control-flow evidence.

```sh
make census
python3 tools/trial.py baserom.z64 actor_culling
python3 tools/trial.py baserom.z64 segment_wp_80063c3c
```
