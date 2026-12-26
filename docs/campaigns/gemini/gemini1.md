# Gemini I · Independent fighters and Training

This report records the original #218 build. See [combat stabilization](stabilization.md)
for the current movesets, 1× default, larger arena and simulation 4.
The half-speed start and single specials below still describe simulation 3.

[Player guide](../../../absolute-zero/RUN.md#training) ·
[Reproduce the tests](../../../absolute-zero/README.md#training-and-fighter-ownership) ·
[PR 218](https://github.com/smeagol44/MKMSZ-Decomp/pull/218)

From merged `8efaa05` including #216 and #217. All changes are in Absolute
Zero and its documentation. The matching game and Byward Engine are unchanged.

Choose **Play → Training**. The room starts in Temple with Sub-Zero, a
stationary Monk, infinite health and energy and half speed. **Start** or
**Escape** opens the 14-row pause menu. Set the two characters and rules,
then resume. **R** or the left stick click resets the fight. **F6** or the
right stick click saves a replay for **Extras → Replays**. Both shortcuts
can be rebound.

For a quick comparison, pick Jax and Fast Monk. Stand close and try the
Jax string below on Normal enemy health, then on Infinite. In the controlled
test the fifth hit killed Fast Monk on Normal. On Infinite the sixth hit
launched him and the game awarded 48 XP. Pause to see the last combo on
Resume. Switch both slots to Jax and choose Attack to practice against his
own moves.

## Native capability assessment

The supplied offline TCRF PlayStation article suggested playable kinds and
button sequences. The N64 selection is a different mechanism.
`debug_select_character` writes the choice at `800C1F64`.
[The test arena](../../../src/n64/resident/world/test_arena_create_opponent.c)
uses 25 entries at `8009AC0C` to load a primary file, an optional extra
and an **opponent**. The normal player constructor selects kind 04.
[Sigma II](../sigma/sigma2.md) identified the shared player dispatcher,
[kind tables](../sigma/sigma2-catalog.md#kind-indexed-tables-hexadecimal-values)
and press handlers only for kind 04. The PC roster validates each chosen
row against the N64 file slots. No PS1 address or character code is used.

**Campaign play** continues to support Sub-Zero and installed playable
SOUL characters. **Training** adds 17 human-controlled native guests.
All 18 native players landed a close punch, moved into sustained contact,
jumped and recovered. Each also completed a mirror bout. The opponent list
adds Staff Monk. Both lists include installed playable imports. With 28 clean
Trilogy imports there are 46 player and 47 opponent choices.

The table uses hexadecimal N64 kinds. A throw means the approach and close
low punch can enter a paired ground throw against Monk. A dash leaves the
ordinary punch. Technique means the new standing **Run + High Punch**
binding to an existing resident routine. All seven did damage and returned
to idle in the monitored test. Their inputs are native PC additions.

| Character | Kind | Throw | Technique or limit |
|---|---|---|---|
| Sub-Zero | 04 | Yes | Original player, powers and controls. As a dummy he uses the opponent policy |
| Monk, Earth Monk, Wind Monk, Water Monk | 01, 00, 03, 1A | — | Basic melee and reactions. No original combo roots |
| Strong Monk | 09 | — | Both combo trees. Enemy throw waits for a player-specific response |
| Fast Monk | 0A | — | 41 HP on Normal. No original combo roots |
| Scorpion | 12 | Yes | Shares a base file with Sub-Zero. No native combo root |
| Undead Scorpion | 11 | Yes | Separate body and both combo trees. Neither Scorpion has a player spear binding |
| Guard | 0E | Yes | Projectile `8004319C` |
| Prison Guard | 14 | — | Unarmed melee |
| Water God | 0B | — | Ground projectile `8003F820` |
| Fire God | 0C | Yes | Short flame `80040164` |
| Kia | 0D | Yes | Looping projectile `80042590` |
| Jataaka | 13 | Yes | Strike `80042690`. A punch tree exists, but the three-punch probe did not confirm a combo |
| Sareena | 1C | Yes | Projectile `800498A8` and both combo trees |
| Quan Chi | 1B | — | Flying effect `800453C8`. His enemy throw also waits for the wrong partner |
| Shinnok | 1D | — | Retains ordinary damage immunity on Normal. Walk replaces missing run. Extra hostile proximity job omitted |
| Staff Monk | 02 | — | Opponent only. Can be disarmed. Active decisions first transition to unarmed Monk |

[Native roster and file preparation](../../../absolute-zero/soul/native.c)
copy the original data to private regions. Missing close openers use that
body's ordinary strike. Other empty `800B0E80` normal entries borrow a
copy of the standard player record. Real strikes keep their boxes. Strong
Monk's two-frame jump loop needs bounded phases for missed air attacks.
The player-only contact walk falls back to the body's forward walk.
Unsupported throws are declined before either partner is latched. Passive
dummies do not initiate throw counters.

**Withheld characters**

Fujin (08) has a body and boss logic, but the primary file
lacks common attacks and reactions, including slots 0D–10, 1F and 22–25.
His Wind overlay and flight need separate work. Weapon variants 05, 0F
and 15–18 need their companions and disarm transitions. Kinds 07 and 19
lack usable strike lists. No independent player setup was established
for 06 or 10. Scorpion's original spear sequence targets the player,
so entering it from the player's own controller is unsafe. No guest
has been cleared for campaign climbing, hanging, doors, ladders,
scripted entrances or stage changes. The successful Temple tests show
out-of-stage combat loading. They do not establish every air attack,
reaction, move or environmental animation.

### Verified close inputs

HP, LP, HK and LK mean high punch, low punch, high kick and low kick.
Numbers give simulation ticks between presses. Each press lasted two ticks.
[The private test](../../../absolute-zero/tests/gemini.py) sets a starting
distance of 64 once, then supplies buttons. The last column is the original
counter against a static, infinite-health Monk. It counts registered hits.

| Fighter | Buttons | Interval | Hits / XP |
|---|---|---:|---:|
| Strong Monk | HK, HK | 7 | 2 / 3 |
| Strong Monk | HP, HP, LP, LK, HK | 6 | 5 / 9 |
| Undead Scorpion | HK, HP, HP, HP | 5 | 4 / 7 |
| Quan Chi | HP, HP, back + HP | 7 | 3 / 5 |
| Quan Chi | HK, HP | 5 | 2 / 3 |
| Sareena | HP, down + HP, HP, HP | 7 | 3 / 5 |
| Sareena | HK, HP, HP | 5 | 3 / 5 |
| Jax | HK, HK, down + HP, HP, LP, LP, back + HP | 5 | 6 / 12 |

The Jax sequence left Monk at 30 HP on Normal and 83 on Infinite.
Both showed the same airborne reaction at tick 110, recovery by 155 and
6 hits for 12 XP. With Fast Monk the Normal control stopped at 5 hits
for 20 combo XP. Kind and timing matter. Even the same Strong Monk
five-button string gave only three hits with a five-tick interval.

## Ownership and execution

[Prometheus IV](../prometheus/prometheus4.md) supplies data regions,
rollback and bounded pool growth. The original [SOUL prototype](../../soul-instances.md#first-soul-prototype)
substituted pictures and scripts. An installed **Scorpion in Temple** rival
now has its own compiled attacks, combos and specials. The encounter keeps
its stage responsibilities. In a private Temple checkpoint 3 run, Jax
entered his special against Raiden and took him from 166 HP to 150.
That demonstrates a live replacement. Clearing every story branch with
each rival remains untested. The old mass substitution experiment still
replaces bodies only.

| Responsibility | Owner and review point |
|---|---|
| Loadout | [Build](../../../absolute-zero/soul/build.c) compiles each cast and its file fixups. [The game extension](../../../absolute-zero/randomizer/run.c) builds the pair and copies writable regions for a stage. Character kinds still select native tables |
| Fighter identity | [Fighters](../../../absolute-zero/soul/fighters.h) holds two live slots. Each binding has a controller, actor and generation, its own `ActNotes`, command state, base health and decisions. HP and energy remain controller fields |
| Action | [Dispatch](../../../absolute-zero/soul/fighters.c) resolves the current process before selecting a cast. A grabbed victim runs the other side's program. An animation sound uses the animated side. A child records side and generation when created |
| Lifetime | Exit, removal and reuse clear bindings. A child with an obsolete owner generation exits at dispatch. Replacing an opponent action consumes a pending input. A shot with a live owner may outlast the interrupted move |
| Control | The player uses game inputs. [Drive](../../../absolute-zero/soul/act.c) runs at the opponent's decision point, yielding to hits, throws and recovery. Attack rotates eligible specials and closes in for punches, kicks and combo follow-ups. The private `--pad2` source supplies facing-relative edges and history instead |
| Targeting | Use existing hostile class filters. SOUL shot controllers use 0x700 for the player and 0x800 for the opponent. Opponent nearest-target requests resolve the player. The player's native techniques convert their hostile shot class to friendly |
| Sound | [Sound assembly](../../../absolute-zero/soul/sounds.c) retains existing IDs and extends the session SN64/WESS bank with opposite-side events, patches, parts and samples. Audio and offline sequencing read the same layout. Original scripts can still request global sound IDs |

The player can change normal reach and the shared knockback record.
Protecting just the two files left a real bug. Against a native Sub-Zero,
the end of one string left 112 HP on an imported player. Keeping original
combo roots, normal records and the finisher separate now leaves 115 HP
on Sub-Zero, Jax and Cyrax in that control.

### Same-package proof

Two Jax instances received back, forward, HP on
separate logical pads facing opposite directions. At step 77 both had a
shot in flight and energy was 139 and 140. Sound events 159 and 590
arrived on steps 73 and 74. On step 79 both entered hit reaction 503,
each losing 16 HP from their own 166 and 332. By 90 both shots were gone.
Reverse just the second motion and only the first shot appears. Leave
the first pad neutral and only the second appears. Attack policy can
also launch the second shot. With suspended host stacks disabled, restoring
after speculative wrong inputs every seventh step reproduced the control
memory hash. The event test measures routing. Loudness and voice quality on hardware
remain unverified.

## Room and replay contracts

- Temple supplies the opening room, art, music, floor and ordinary combat.
  Replace the command job with a single spawn, omit unrelated startup jobs,
  automatic pickups, boss cameras and culling. Constrain both actors to the
  continuous floor from −7987 to −7010. Static, Jump, Block, Follow and
  Attack are repeatable policies. No extra full boss AI option is exposed.
- Training uses an isolated Story extension with difficulty 2 and no run,
  campaign save or live service. Start with all powers at 7,354 local XP.
  The Story popup at `80062908` and finalization at `80032D28` provide
  feedback. The cumulative local XP restarts at 7,354 above 18,000 to
  stay in the extended range. No extra combo timer is introduced.
- Infinite restores the meter after each step and gives the damage routine
  headroom for a lethal hit. Recharge adds one point every three steps to
  live health or energy. The opponent spends and regenerates its own energy.
  Defeat starts a fresh pair after about 30 simulation ticks.
- Spawn Item uses the pickup manager and original inventory routines. Eight
  records and managers are reusable. A ninth concurrent item is refused.
  Keys use local inventory insertion without the source stage callback.
  The list contains 30 rewards and excludes the Randomizer power placeholder.
- [Play](../../../absolute-zero/app/play.c) applies edits before the next
  step. Quick Reset rebuilds a clean room with the current choices, including
  clearing inventory changes, loose items, held actions and effects.
  A fighter change builds a new pair before retiring the old one. Reset
  Training restores defaults. Setup advances 42 neutral ticks internally.
  Menu time stays separate from the 15, 30 or 60 simulation ticks per second.
- [Clips](../../../absolute-zero/app/clip.c) retain format 1. Simulation
  1 preserves original pools, 2 preserves expanded-player behavior, and
  3 covers Training or a new independent imported rival. Training begins
  from the defaults, then records tick-indexed edits with both identities
  and package digests, settings, spawns and resets. The same step function
  reconstructs KOs. Playback rebuilds the prefix offline, including changes
  before the last 450 visible ticks. The clip contains no runtime pointers,
  snapshots or character data. Long sessions take longer to prepare.

## Verification record

The runtime checkpoint was [`5626be0`](https://github.com/smeagol44/MKMSZ-Decomp/commit/5626be07b04245278a0a789283b14a100a3b533d),
tree `ed2b1f5222b738e3759b3f6849c82bd84b770e4f`. The final handoff adds
documentation and private Python assertions only. The packaged revision
is the CI merge candidate `b41e64c9f186` against `8efaa05`.

| Evidence | Result and boundary |
|---|---|
| [Native CI](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51953433090) | All six jobs passed, including Byward, GCC, Clang, Windows clang-cl, Linux AppImage and Steam Runtime. GCC ran 37 tests. Window checks include the Training pause view. Tracker, media-free verification and Archipelago also passed on the runtime checkpoint |
| Private gameplay | 131 pairings × 1,451 ticks. Native and imported in both orders, 28 adjacent import pairs, 28 imported mirrors and native opponents including Staff Monk. Largest final region sum 1,458,196 bytes. Separate 18 native mirrors × 2,120 ticks. No missing or unproven calls. These are stability samples |
| Pressure and combat | All 18 players passed sustained walk and run contact. Normal, Infinite, Recharge, chip damage, follow distance, jump, attacking, freeze and thaw, airborne throw and recovery, and the strings above passed. All 30 item choices were spawned and collected individually. Shield and Earth Square reused one manager. Eight simultaneous drops succeeded and the ninth failed |
| Resources | Stock and expanded exhaustion, reuse, reset, suspension and exit passed in strict lift and unthreaded interpreter modes. With unused sprite slots filled, Jax versus Scorpion grew from 1,017,496 to 2,799,048 region bytes. All 1,203 tick digests matched. These sums exclude the image, mixer, host stacks and process overhead |
| [Installed test](../../../absolute-zero/tests/installed.c) | A disposable profile with both original image copies removed. SDL gamepad events traversed Play, pause, item spawn, both character rows, all speeds and reset. Shortcut capture and cold playback passed. Profile hashes stayed unchanged apart from the requested clip and excluded diagnostics. Migration and 7,185 installed character files checked |
| Replacement | Reset during a held throw, recovered from a player KO, changed fighters 16 times with drops and replayed the sequence. A separate Story recording with Cyrax and a Jax rival loaded as simulation 3 in the Linux AppImage and matched 450 checks |
| Replay negatives | A changed opponent digest, an altered item in the hidden prefix and missing installation dependencies each stopped playback. A 730-step Training recording included five edits and matched all 450 visible checks in a fresh process |
| Retained evidence | Earlier campaign checkpoints passed 22 disarm scenes, Sentinel private fault, privacy and replay controls, and both strict stock comparisons with 261,259 and 5,576,706 compared calls and zero mismatches. Subsequent fighter-specific changes leave those stock routes untouched |
| Stock reference | Solo `f33831c0`, duel `6d82f43a`, Temple `b1087c80`, campaign `7dc16d36`. The installed 37,376-step campaign finished with zero missing, mismatched or unproven calls. No console rebuild or matching credit |

### Package playback

The shipped reader ran `--verify-clip FILE FOLDER` on the same three
private recordings. Training was recorded on Linux. The legacy files
came from the retained [Sentinel II exchange](../sentinel/sentinel2.md#replay-exchange).
Each cell counts visible simulation checks.

| Reader | v1 · 840 ticks | v2 · 840 ticks | v3 · 730 ticks |
|---|---:|---:|---:|
| Linux AppImage | 450/450 | 450/450 | 450/450 |
| Windows x64 executable under Wine in offline x64 QEMU | 450/450 | 450/450 | 450/450 |
| Steam Deck AppImage on Linux | 450/450 | 450/450 | 450/450 |

This tests one direction for the new recording. Physical Deck, Windows
gameplay with installed media, physical controllers, display latency and
speaker output were not measured. The AppImages reported real audio
backends. Artifact digests matched CI. The archives contain the application,
dependencies, notices and guide, with corresponding runtime source beside
each AppImage. No original media, resources, characters, replays or profiles
are distributed.

## Gemini II handoff

1. Start with the Jax mirror in `tests/gemini.py`. Keep the one-sided
   negative controls. Give each device a player index on the same tick
   clock and record both logical pads. The private scripted pad covers
   motion inputs, basic attacks and movement. It does not provide human
   parity for every chord, charge, air move, direction change or combo.
2. Separate both players' command and reaction assumptions before adding
   Versus. Today the victim's opposite side identifies the attacker in a
   pair. Global target, combo, lock and camera accesses, effect lookups
   and class-based searches need explicit tests before adding allies or
   more enemies. The second controller cannot be assigned in the UI.
3. Add adversarial recycling cases with a held target or delayed strike
   crossing an owner exit. Test every release path, stale effects, terrain
   edges and simultaneous sounds with different packages. The current
   generation guard and whole-room teardown cover specific boundaries.
   They do not prove arbitrary replacement within a live encounter.
4. Keep the story role separate from the body. Gate additional encounters
   on tested KO, drop, camera, checkpoint and exit scripts. Preserve
   simulation 1–3 playback and repeat a Windows-origin Training exchange
   before extending the replay protocol.
