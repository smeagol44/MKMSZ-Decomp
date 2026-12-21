# Delta VI native foundations fixtures

Synthetic only, plus one probe that compiles five unmodified `src/` units on a
host. Nothing here is included by `src/`, linked into an N64 build or used by
the matching pipeline. See [Delta VI](../../docs/campaigns/delta/delta6.md).

| File | What it checks | Oracle |
|---|---|---|
| [emit.h](emit.h) | Shared output layer. Hosted builds use stdio. The freestanding i386 profile writes with `int 0x80` and supplies `memcpy` and the 64-bit division helpers, because this host has no 32-bit C library. | none |
| [components.c](components.c) | MIPS fixed-width arithmetic, Sigma's random generator, Prism I's waits, phase rounding, rate timer and latency, Omega's vector root, big-endian access with an explicit record codec, and handle lifetimes under two allocation orders | `tools/delta6_oracles.py`, running the Sigma and Prism I models from their own source |
| [addr_model.c](addr_model.c) | One synthetic world under three memory representations: guest image with `TargetAddr`, native objects with handles and a codec, and host pointers in 32-bit words | same |
| [addr_misuse.c](addr_misuse.c) | Five misuses of address types that must not compile, and do compile with plain typedefs | compiler result |
| [timing.c](timing.c) | Fixed 30 Hz simulation presented at 30 to 1,000 Hz and on a jittered schedule, with interpolation, discrete state, a teleport and timestamped input | same |
| [seedplace.c](seedplace.c) | Seeded placement: SHA-256 Fisher-Yates candidates, a fixed-point reachability solver, explicit policies and a canonical table. Its `compat` lines use the MKMSZR global generator's domain and size | same, plus the MKMSZR Python when a checkout is given |
| [float_probe.c](float_probe.c) | Single-precision normalization and a product chain | IEEE binary32 with every operation rounded. Differences are reported, not failed |
| [production_probe.c](production_probe.c) | Harness for `engine_math.c`, `segment_wp_80015ea4.c`, `segment_wp_80015f80.c`, `random_threshold.c` and `vector_root.c`, compiled as they are | same oracles as the components |

Run `make delta6-experiments`, or `python3 tools/delta6.py --randomizer PATH`
for the MKMSZR comparison. Every fixture is built in every configuration the
host supports. The runner records syntax, object, link, execution and behavior
separately in `build/delta6.json`. Lines that begin with `hazard` depend on
where the host places objects or how it evaluates floating point, so they are
recorded and not compared. Each `DELTA6_MUTANT_*` define breaks one rule on
purpose and must fail the behavior check.
