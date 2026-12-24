# Delta XII · Native framework experiments

Isolated tools behind the [Delta XII report](../../docs/campaigns/delta/delta12.md).
Nothing here is linked into `byward/` or `absolute-zero/`, the matching build or CI artifacts.
No external project is vendored: each harness builds against a checkout you
provide at the pinned revision below.

| Directory | What it does |
|---|---|
| `frame/` | Builds one graphics task with the game's own matching display-list emitters (`src/n64/resident/render/*` and four math units, through the host profile; no file under `src/` is edited) compiled for i386, with RDRAM mapped at `0x80000000`. Writes `rdram.bin` (4 MiB, console byte order as 32-bit words) and `task.txt` (the 16 OSTask words). `census.py` walks the task and counts command kinds. |
| `lle/` | Reference renderer: the original boot code and F3DLX.Rej 1.21 microcode run under the cxd4 RSP interpreter; the RDP commands they produce go to paraLLEl-RDP. |
| `rt64/` | Feeds the same RDRAM and task to RT64's HLE interpreter and reads the framebuffer back from RDRAM. |
| `lus/` | Feeds the task to libultraship's Fast3D through an adapter that rewrites it into Fast3D's host format. |
| `compare/` | Decodes RGBA5551 framebuffers and compares them against the reference, per object. |
| `gpu/` | `gpu_probe.c` creates every SDL_GPU backend the SDL build contains, with Aurora's shader formats, and presents frames. |
| `sdk_coverage.py` | Which of the game's 44 public libultra entries each runtime defines. |
| `run.py` | Builds the frame, runs the harnesses you name and writes `results.json`. |

## Pins

| Project | Revision | License | Used for |
|---|---|---|---|
| [RT64](https://github.com/rt64/rt64) | `d9817c68` (submodules recursive) | MIT | `rt64/` |
| [libultraship](https://github.com/Kenix3/libultraship) | `759b1340` | MIT | `lus/` |
| [N64ModernRuntime](https://github.com/N64Recomp/N64ModernRuntime) (ultramodern, librecomp) | `e4342ae0` | **GPL-3.0** | compiled only, for build and coverage measurements; nothing here includes or links it |
| [mupen64plus-rsp-cxd4](https://github.com/mupen64plus/mupen64plus-rsp-cxd4) | `2a4a3009` | CC0 1.0 | `lle/` |
| [parallel-rdp-standalone](https://github.com/Themaister/parallel-rdp-standalone) | `388d70f5` | MIT | `lle/` |
| SDL | 3.4.22, the tarball pinned by `absolute-zero/CMakeLists.txt` | zlib | `lus/`, `gpu/` |

`lle/include/m64p_common.h` is an empty stand-in so cxd4 builds without the
mupen64plus core headers (GPL-2.0). Introducing a GPL dependency needs the
owner's approval (AGENTS.md); none is introduced.

## Run

Linux x86-64, GCC with `-m32` (`gcc-multilib`), CMake, Ninja, a Vulkan driver
and an X server (Xvfb is enough). Mesa llvmpipe works for function but its
timings are CPU rendering, not GPU performance.

```sh
# Media-free: the frame and its census, no microcode or static lists.
python3 experiments/delta12/frame/build.py --out build/delta12/f0
python3 experiments/delta12/frame/census.py build/delta12/f0
PYTHONPATH=tools python3 -m unittest tests.host.test_delta12 -v

# Harnesses (pinned checkouts in $EXT).
RT64=$EXT/rt64 sh experiments/delta12/rt64/build.sh build/delta12/rt64
CXD4=$EXT/cxd4 PRDP=$EXT/prdp sh experiments/delta12/lle/build.sh build/delta12/lle
LUS=$EXT/libultraship SDL3_PREFIX=$SDL3 sh experiments/delta12/lus/build.sh build/delta12/lus

# With your own clean USA Rev. 0 image, read only. The microcode, boot code
# and two static lists are copied into a private RDRAM image under build/.
python3 experiments/delta12/run.py --rom baserom.z64 --out build/delta12/run \
  --lle build/delta12/lle/lle_task --rt64 build/delta12/rt64/rt64_task \
  --lus build/delta12/lus/lus_task --lus-shaders build/delta12/lus/shaders

# Backend probe; SDL_GPU_DRIVER=vulkan forces a backend in Aurora today.
cc -O2 experiments/delta12/gpu/gpu_probe.c $(pkg-config --cflags --libs sdl3) -o gpu_probe
./gpu_probe 60
```

## Media

The frame uses synthetic CI8 and CI4 textures and palettes written by
`framegen.c`. With `--rom`, RDRAM also holds the game's microcode, boot code
and code segment, so `rdram.bin`, every framebuffer and every picture stay
under `build/` and are never committed. `results.json` records hashes and
measurements only.
