# Operation Aurora II · First native execution

[PR #171](https://github.com/smeagol44/MKMSZ-Decomp/pull/171) builds on
merged `3c0c3a9`. [Build](../../../absolute-zero/README.md) or extract the
[owner packages](#tested-packages), then follow the
[controls and test route](../../../absolute-zero/RUN.md). Use your own clean
USA Rev. 0 big-endian image.

```sh
./aurora --rom "/path/to/MKMSZ.z64"
```

The window opens on **Sub-Zero in Temple**. Run toward the left wall,
jump into it, turn, crouch and try an uppercut. The wall stops the actor,
the camera follows and the diagnostic overlay shows the current action,
animation cursor, position, contact count and draw-list size. Attacks
change stance and run strike windows. There is no opponent to damage.
This is one controllable section of the stage, with no full level loop.

## Execution path

The question was whether the recovered player could drive the window.
The [Aurora I shell](aurora1.md) already handled input, timing and
presentation. [Delta VIII](../delta/delta8.md) exposed the cost of
linking the entire dependency graph. [Sigma III](../sigma/sigma3.md)
showed how to check a bounded execution against stock instructions.
The resident player offered direct feedback on many interacting functions
without first having to boot an overlay, task scheduler or audio system.

1. [Read](../../../absolute-zero/practice/media.c) a single 16 MiB snapshot,
   authenticate its length and SHA-256, then convert selected big-endian
   tables to owned values. File 87 supplies kind 4's streams, descriptors,
   image models and palette. The movement, input, strike and dispatch
   tables come from the resident region. Files 61, 62, 64 and 65 supply
   the scene, tile references, texture bank and collision records. All
   file numbers here are hexadecimal. The source snapshot is released
   before play. No extracted files, screenshots or media caches are written.
2. [Route](../../../byward/platform/devices.c) time-stamped keys and pad input
   into the 30 Hz tick queue. A separate edge mask preserves a tap released
   within one tick. Input history selects a request via the active map.
   The [player](../../../absolute-zero/practice/player.c) executes the recovered
   [8,480-byte dispatcher](../../../src/n64/resident/combat/player_dispatch.c)
   and its callees until a wait or process transfer. Ordinary waits suspend
   the C stack on one SDL worker. Two semaphores exchange a copied pose
   and the next input. A restart unwinds only that worker's stack. The
   [main thread](../../../absolute-zero/app/training.c) alone owns events,
   decoding visible frames, camera selection and rendering.
3. Advance motion, resolve two real block records and hand control back
   to the waiting process. Select animation frames through the bounded
   interpreter, bind real descriptors and run the recovered type-5 decoder
   whenever the image changes. Presentation can interpolate X and Y.
   The pose, flip bits and attack state remain discrete. The Night Signal
   integrator never advances the fighter.
4. [Build Temple](../../../absolute-zero/practice/temple.c) from 331 object records,
   2,602 unique source faces and 5,283 four-corner lighting records.
   Resolve mesh and lighting sharing separately, index vertices, expand
   indexed texture and palette pairs into a disposable atlas, select the
   camera leaf and project its objects. Cache a view until its integer
   camera position changes. [SDL_GPU](../../../byward/render/renderer.cpp)
   uploads the atlas once, updates the player texture and submits textured
   triangles through the existing ImGui backend. F1 hides diagnostic
   panels without removing the world.

### Which code actually ran

The [address and call ledger](aurora2-calls.tsv) lists **110 distinct
global functions from 70 production units** entered by the Linux
`--verify` run at `70a7f2b`. Each entry resolves to a matching row of
[functions.tsv](../../../config/functions.tsv) on the intake tree.
Counts are calls into build-local projections. They are not independent
unit tests, new exact matches or a measure of full-game coverage.

| Recovered path | Selected entries in the fixed verifier |
|---|---|
| Requests and transitions | 800155C0 input history ×18, 80028F3C player_process ×39, 800328FC action_exit ×20 |
| Movement | 80030178 forward ×2, 80030208 backward ×3, 80031FB4 vertical jump ×2, 8002B394 directional jump ×4 |
| Combat | 80032FBC move selection ×8, 8002E978 strike window ×8, 8003354C uppercut ×1, 80033CC8 and 80033E48 somersault attacks ×1 each |
| Contact | 80025498 actor_resolve_block_contact ×1,850, 80034B38 actor_reduce_block_push ×10 |
| Animation and image | 8003174C rate advance ×516, 8001BDA0 descriptor bind ×299, 80065E00 block decode ×289 |
| Scene | 8007C620 package decoder ×3, 8000353C vertex indexing ×74, 8001A3B0 projection ×8,859 |

Of 101 selected player definitions, 98 ran. The route did not enter
`actor_faces_actor`, `actor_flip_vertical` or `fighter_hang_or_land`.
Eleven scene routines and the image decoder account for the rest. The
decoder counter increments on successful changed-image decodes. Scene
projection counts in a window vary with the camera samples presented.

### Projection and service boundary

[CMake](../../../absolute-zero/CMakeLists.txt) runs
[project.py](../../../absolute-zero/practice/project.py) at configure time. It
reads named definitions from the checked-out matching sources and builds
a static C11 library from private includes. Inspect `player/generated/`
inside the build directory. Changes to inputs trigger reconfiguration.
A future change to the source grammar or a selected function requires
review of the text adaptations and a fresh behavioral comparison.

The host removes register placement and scheduling barriers, checks the
25-entry jump vector and maps it to a standard switch, separates selectors
and callbacks from pointer scratch words and resolves move addresses to
named functions. [Host fields](../../../absolute-zero/practice/host.h) have explicit
value and pointer ownership. The native types never overlay o32 memory.
No target header assertions changed. Unused scheduling locals and some
compiler flow warnings persist in projected C. In particular, the stock
package decoder assumes a valid reset-led stream. Only the fully
authenticated image may reach this decoder in the application.

| Dependency | Current behavior and limit |
|---|---|
| Process and context services | One active player, one history context, fixed RNG seed, wait mailbox, selected installs and restarts. No general scheduler, OS queues or parallel stage processes. |
| Animation VM at 800304C0 | Host reads frame offsets, end, jump, horizontal and vertical flips, immediate frame and a zero callback. Unsupported commands or unexpected transfers stop the session. The separate reference runs the actual assembly. |
| Physics and floor | Identity motion service based on 80017F80 and gravity stepping in 80024BA8. Flat floor 5 refresh and bounds are host policy. Two blocks use actual contact code. No general floor search at 80025ED4, slopes, hazards, doors or moving platforms. |
| Combat and audio | Strike and throw queries return a miss. Special handlers are empty. Audio requests are counted silently. Enemy reward and scripted uppercut paths are explicitly excluded. |
| Presentation | Host camera, visibility list traversal, tint, painter order, UV sampling, actor scale and shadow. No animated stage processes, perspective-correct rasterization, exact clipping, target depth or RSP/RDP execution. Sorting errors, seams and occlusion differences are possible. |
| Platform | One authenticated N64 revision and a fixed file set. No PS1 reader, general symbol resolver, inventory, level progression, game save, Randomizer or character integration. |

## Behavioral evidence

The [31-second route](../../../absolute-zero/practice/route.h) covers walking,
backpedaling, turning, running, jumps, standing and crouching guard,
attacks from multiple stances and an airborne left-wall collision.
`--verify` drives the live input mapper with timestamped keyboard and pad
events. `--replay` supplies button masks directly and exercises the GPU.
Both require the final stance at X = −1102, Y = 0, trace `f33831c0`,
289 decodes, 72 strike queries and 10 side contacts. The trace is a
regression check. It cannot establish console agreement by itself.

**Independent instruction comparison.** At `f388861`, the optional
[stock test](../../../absolute-zero/tests/stock.py) feeds the authenticated
image to [player_trace](../../../absolute-zero/tests/poses.c) through a private
pipe. A bounded Unicorn guest runs original instructions, including the
dispatcher, animation VM, descriptor logic and wall handling. It receives
the next button mask only. It never receives the native pose as input.
Wait and install services, initial state, empty-target policy, silence,
flat floor and identity integration are equivalent by construction.
The two implementations of the scheduler and floor service are fixtures.

Both GCC and sanitized Clang agreed on **931 snapshots × 20 fields**
including tick zero. Fields cover action, position and velocity, image and
stream offsets, period, timer, wait, buttons, flips, anchor deltas,
dimensions, strike queries and contacts. Removing the guest floor refresh
leaves a jump sentinel in place and diverges at tick 158. The test requires
that divergence. This is one scenario, with no full console boot, real
task scheduling, pixel or audio equivalence claim. The application does
not link Unicorn. See the [exact command](../../../absolute-zero/README.md#optional-comparison-with-the-original-instructions).

**Other checks on Linux x86-64.** Seven CTests passed under GCC and
Clang with ASan/UBSan, leak detection off for the sanitizer run. They
include fabricated player and image data, a dictionary and square-mesh
test, SDL events and virtual pad removal. Exploratory local checks covered
121 distinct stock images with a separate decoder, every integer camera
sample along floor 5 and mixed held-input stress. Private inspection
caught two errors that decoder agreement alone missed or could not test.
The source palette uses the high control bit and BGR555 channels, and
the screen projection keeps positive-area faces. A temporary event driver
also exercised a drop into Night Signal, running right with an SDL
virtual pad, unplugging and punching from the keyboard. It recorded
21 contacts and six strike queries. These exploratory runs are separate
from the reproducible route.

| Linux SDL offscreen, Mesa software Vulkan | Frames | Submitted FPS | Final trace |
|---|---:|---:|---|
| ad6dbd5, compact, cap 60 | 1,858 | 59.98 | f33831c0 |
| ad6dbd5, compact, cap 120 | 3,717 | 119.98 | f33831c0 |
| ad6dbd5, compact, cap 144 | 4,411 | 142.37 | f33831c0 |
| Packaged Linux, 1280 × 720, cap 60 | 1,857 | 59.93 | f33831c0 |
| Packaged Steam Runtime on Linux, same | 1,849 | 59.64 | f33831c0 |
| Packaged Linux, compact, cap 144, latest pose, HUD hidden | 4,422 | 142.84 | f33831c0 |

These measurements cover CPU submission only. Physical display cadence
and latency remain unmeasured. Linux GNU, Linux Clang and Steam Runtime executables
produced identical `--verify` output. A wrong file failed verification
and a ROM run refused capture before creating a file.

## Tested packages

[Actions run 51009540978](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51009540978)
built the install trees for `70a7f2b`. Extract the inner tarball from
each Linux artifact. The Windows artifact is already the package.
[The differential driver](https://github.com/smeagol44/MKMSZ-Decomp/actions/runs/51010448611)
builds separately for testing at `f388861`. Each distribution
contains the executable, SDL shared library, two dependency notices and
RUN.md. No game media or generated game assets are included.

| Owner archive | SHA-256 |
|---|---|
| Aurora-II-Linux-x64.tar.gz | `9eca1b70135a31863126e4395ea97b40f1d098d27844d895800e916cc431d4b0` |
| Aurora-II-Steam-Deck.tar.gz | `391489c452c21bbc9a4cbeccac3b37fde7c5b33256347933d85550381b7b311b` |
| Aurora-II-Windows-x64.zip | `7838b281edb4f229f7f2101b55012ede9126b3b2bfcc30646b5c3aaaf64f50ac` |

CI ran the media-free window, replays, pacing and component checks
on Linux, Windows x64 and the Steam Runtime path. The SDK 3 build uses
Runtime 4 for the window test. **Outstanding** are Windows execution
with a local ROM, physical Linux displays and controllers, Steam Deck
Desktop/Gaming Mode, Steam Input, sleep/resume and hardware latency.
Follow [RUN.md](../../../absolute-zero/RUN.md) and report observations without
uploading game content.

## Architecture decision and next work

The [canonical resource map](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/ROM-Overlay-and-Resource-Map.md)
and [encodings](https://github.com/smeagol44/MKMSZ-Randomizer/blob/main/wiki/Data-Structures-and-Encodings.md)
informed the reader. The integration uses existing recovered code, the
SDL3 application and the repository's optional instruction-test tooling.
No project license or new runtime dependency was added.

* [libultraship](https://github.com/Kenix3/libultraship) offers a port
  framework including platform and display-list services. This path
  already has input, a window and a typed draw list. Reconsider it when
  a real display-list producer needs a renderer.
* [ultramodern](https://github.com/N64Recomp/N64ModernRuntime) is a
  candidate for libultra threading and messages. The current waits use
  game process semantics with one active actor. First record two interacting
  process lifetimes and a real OS queue boundary.
* [RT64](https://github.com/rt64/rt64) remains a candidate for guest
  graphics tasks. The reported F3DLX.Rej 1.21 fingerprint match is
  identification evidence. This renderer never feeds RT64 a display
  list. A compatibility decision needs a private graphics-task capture
  with the correct segments, memory, microcode and state, checked against
  reference output. None of these three libraries was runtime-tested here.

Recommended next milestone is one real opponent or stage process on this
same path. Prioritize the player/opponent contact contract, a real floor
probe, process ordering at waits and a repeatable camera reference before
expanding content. Keep the wider clean-unit, ABI, platform service and LTO
work from Delta VIII separate. This assignment chose interactive runtime
integration. No ladder promotion, link-closure count or mutant-tested
unit credit is inferred from the entry ledger.

## Matching preservation

On 22 December 2026 the intake and preservation runs of
`make n64-check ROM="$ROM" ULTRA="$ULTRA"` used the matched
[toolchain](../../targets.md). The second supplied `PREVIOUS` with the
saved intake report. Assembly, mixed and external-SDK images all gave
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`.
Both compiler reports compare byte-for-byte to intake. All 2,255 exact
functions and 723,444 / 811,908 mapped CPU bytes (89.1042%) remain, with
zero maintained nonmatching C and zero new matching credit. Production
inputs are unchanged from `3c0c3a9`. The historical build has no native
application dependency.
