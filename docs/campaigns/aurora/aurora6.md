# Aurora VI · The definitive experience

[Play and options](../../../absolute-zero/RUN.md) · [Build and reproduce](../../../absolute-zero/README.md) · [Continuation](aurora6-continuation.md)

Sagat, the game's world-record holder, finished Aurora V with every stage and
boss. That build still had faults that a player sees and hears, drew only what
the console's screen holds and skipped the story. This campaign fixes what he
reported, gives the program its own picture and its own settings, and keeps the
simulation as it was: the four reference digests are those of Aurora V.

## What players reported

### Sounds that never end

**Cause.** The program started and stopped sounds at the moment of the call.
The original driver queues requests until its next tick and answers "does this
still play?" from the last finished one. Several game processes rely on that
order. A loop that was asked for twice before its first stop kept one copy
forever, until all 26 of the driver's slots were taken and new sounds failed.

**Fix.** [The sequencer](../../../byward/audio/sequencer.c) drains a request
queue at its tick, answers status questions from it, pauses and resumes, and
reads events as the stock loader leaves them in memory. A second sequencer
without a synthesizer runs inside the simulation and gives the answers, so that
they never depend on a sound device.

**Evidence.** [live_sounds](../../../absolute-zero/tests/live_sounds.c) plays all
70 placements on random input. Aurora V used up the driver in 5 of them, in
Water, Fire and Bridge. Now there are never more than 4 copies of an endless
sound. The same program charges Polar Blast six times, the power that Sagat
named: one more loop while it charges, none after.
`trace_native_audio.py --scripts` sends random requests to the stock driver
running from the image and to ours. 1,995 of 2,000 scripts agree call for call.
Those of the other five that were looked into resume a sound without a pause
before it, which the game was not seen to do.

### A band of color across the picture

Sagat's picture of Fire shows a band of green and orange over the whole width
while a potion floats below the bars. It lasted one to three frames.

**Cause.** An item that is drawn at any distance was about 32,768 units from the
camera. Corners are 16-bit numbers on the console, so some of them wrap around
and the quad spans the world. On the console the microcode (F3DLX.Rej) drops
triangles that reach beyond four screens. Aurora V drew them. The recorded
campaign has 23 such steps, two in Wind and 21 in Fire, one of them at the
height in the report.

**Fix.** [queue.c](../../../absolute-zero/game/queue.c) drops them by the same
rule. The same step now shows the room without the band.

### Bars beside their frames, a camera too near

Entropy noticed that the health and ice bars of Wind stood 17 pixels above their
frames. The old renderer assumed a focal length of 256. The game keeps its own
at `800BF304` and changes it: Wind uses 200, so everything was drawn 28% too
large there, apart from what is placed on the screen directly. The program reads
the game's value now, and bars, frames and camera agree in every stage.

### Story, ending and credits

Every native build since the first campaign port skipped `8000E000`, which shows
the pages between the stages, the ending and the credits. A finished game went
back to the title without a word. They run in live play now.
`--stage ending` goes straight there. Pages turn by themselves, with Use as in
the original, or with any attack button, which the original doesn't do.
The recordings go on skipping them, since they were made that way.

## Picture

Aurora V drew finished pixels of a 320 x 240 screen. The game's draw queue
now becomes quads in space, which the engine's
[scene pass](../../../byward/render/scene.cpp) draws in the game's own order at
any size. On the way several differences from the console went away:

- colors were doubled a second time and clipped,
- glows were blended instead of added,
- textures bled over the edge of the part that a tile loads,
- texel centers were off by half a texel wherever the console filters.

| Look | What it does |
|---|---|
| *Original* | 240 lines, 4:3, the console's three-point filter where the game asks for it, 30 pictures per second |
| *Enhanced*, the default | Lines of the window, 16:9, square texels with smooth borders, 4x multisampling, motion between two steps |

**Antialiased pixel scaling** fills the window with fewer lines so that pixels
stay square and evenly wide, and only their borders blend. The look is known from
[RT64](https://github.com/rt64/rt64). `cover` in
[scene.hlsl](../../../byward/render/shaders/scene.hlsl) gives each pixel of the
window the average of what it covers, and the comment above it derives the
formula from that alone. [The test](../../../byward/tests/scene.cpp) compares it
with averages of 100 points along each axis of a pixel, at 9 resolutions and at
32 sizes and places of a texture. The same function on texels is the *Clean
pixels* filter.

Until `7f7bde71` this branch followed RT64's own function, which credits
[a Shadertoy entry](https://www.shadertoy.com/view/csX3RH) without its terms. It
was replaced at Mark's request, and RT64's notice left the packages with it.
This is no clean-room version: its author knew the earlier function. Up to one
texel per pixel both compute the same average, so pictures of seven stages differ
by at most one step of 255 in a color.

Motion between two steps follows each object, the camera and the focal length on
their own, instead of blending screen positions.

### Widescreen

The game decides what to draw for 320 pixels: it lists objects by the camera's
place, drops faces outside of the screen and pulls whatever is behind the camera
to its front. Stretching or a wider window on that data leaves holes.
[scenery.c](../../../absolute-zero/game/scenery.c) walks the same objects, faces
and sky layers again after a step, for any width, and puts them where the game
has them in the draw order. **It only reads.** The simulation, enemies, triggers
and random numbers are the same at every width, and a recording made in one
plays in all.

- **Stage ends.** Where a stage ends right outside of the original picture, the
  drawn camera leans away from it, never so far that something of the original
  picture is lost.
- **Sky.** A layer that ends goes on mirrored.
- **Bars and panels.** Health and ice go to the edges of the picture or stay
  where they were, as the player likes. Fades cover the whole width. Pieces of
  panels that the console's screen cuts stay cut.

## Settings

Four pages, the same in the main menu and in the pause menu, saved in
`settings.ini`: video, audio, controls and game. [RUN.md](../../../absolute-zero/RUN.md#options)
lists them. Every action of the pad can have its own key and button. Assigning
one that is taken exchanges the two, so none gets lost. `--set KEY=VALUE` takes
any of them for one start.

**Vibration** follows the game's own calls for the Rumble Pak. The machine still
finds no pak, because one would change the run, and
[pulse.c](../../../absolute-zero/game/pulse.c) keeps the rhythm outside of it.

## Native code in the new paths

The story brought functions into play that no recording had reached. Their
[layouts](../../../absolute-zero/lift/README.md#where-the-rows-come-from) had
places that nothing had proved. `derive.py` could not run since Atlas III and
the new sequencer, because it did not link the engine's sound sources. It does
again, its plays include the story and the ending, and `paired.py` runs 19
routes through them beside the earlier 97.

The rows of `story_play_book` and `panel_fade_in` cover every place now, and a
check on a seed that the derivation did not use finds no difference.

## Verification

Private runs used the owner's image, read-only, on the tree of `d0957f1b`. Of
the program, later commits change only the pixel scaling, one line of its menu
and the list of licenses. After that, CTest, the four digests, the pictures and
the frame rate of the duel were checked again. Nothing from the image is in Git.

| Check | Result |
|---|---|
| CTest with GCC on Linux, and in CI with GCC, Clang, ClangCL and the Steam SDK | 25 of 25 locally, all CI jobs pass |
| `--campaign`, `--temple`, `--duel`, `--solo` with `--verify` | `7dc16d36`, `b1087c80`, `6d82f43a`, `f33831c0`, as before. WESS counts 20 / 12,456 / 27,413 and 4 / 446 / 1,517, as before |
| `campaign_run.py` | 37,376 recorded steps, and 1,300 steps of live play from the end of the first story page, equal the independent lab's rows |
| `temple_run.py --retries`, `temple_live`, `stage_paths` | pass, `2c02fb00` |
| `campaign_paths` | 70 of 70 placements, every stage boundary with its story, and the ending: 15,541 steps by itself, 6,960 with turned pages |
| `live_sounds` | 70 of 70 placements, at most 4 copies of an endless sound, Polar Blast 6 of 6 |
| `paired.py` | 116 of 116 routes on two complete machines match, 387,637 steps. The interpreter ran no recovered function |
| `lift_compare`, strict | Temple 261,259, campaign 5,576,706 and assembly 1,937,576 compared calls, 0 mismatches |
| Interpreted instructions on [both reference routes](../../../tracker/README.md#temple-execution) | 0 and 0 |
| Installed program | accelerated tour leaves an existing save alone, 17 menu pictures, window and pacing checks on software Vulkan |
| Real GPU, NVIDIA RTX 3080 Ti on Linux | pictures of every stage, the story and the ending. In a headless compositor at 1920 x 1080 with a limit of 240: whole campaign 239.89 pictures per second at `7f7bde71`, duel 240.0 with the new pixel scaling, no step late in either |
| Host contracts of matching units, GCC and Clang | pass |
| `src/`, `asm/`, `config/` | no change |

## Limits

* **Outside of 320 pixels the game still decides.** It creates and removes some
  objects right at the edge of its own screen. At 16:9 that happens in sight:
  185 sprite quads in the 37,376 steps of the recorded campaign, mostly thrown
  ice. Flood water starts at the original edge.
* No picture was compared with a console or an accurate emulator pixel by pixel.
  The filters and the reject rule follow the console's documentation and the
  matched code. Dithering, the video interface's own filter and the exact
  rounding of coverage are not reproduced.
* The synthesizer has the [limits](../../../byward/audio/README.md#limits)
  that it had. PCM was not compared with a console.
* **Devices.** The program ran on one Linux computer with an NVIDIA GPU, in CI
  containers and on CI's Windows machine without a game image. Nobody has yet
  tried this version on a Steam Deck, on Windows with a real GPU, with a
  physical gamepad's motors or for display latency.
* The credits can't be skipped, as in the original.
* The D3D12 crash in duel mode from an earlier report is neither reproduced nor
  explained.
* Not taken up: ambient occlusion, new lighting, texture replacement and
  ultrawide menus. The [engine](../../architecture.md#where-later-work-goes) has a
  place for the assets. The others would need depth, which this game doesn't
  provide.
