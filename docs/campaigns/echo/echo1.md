# Echo I — native audio research and handoff

Sagat contributed the [original report](echo1-original.md) and synthetic
[experiments](../../../experiments/echo1/README.md) with Duet. Reviewed
against Absolute Zero main `129359c` on 22 December 2026. This is research.
No mixer, dependency, latency target or change to Aurora has been approved.

## Decision for Aurora

Keep SDL3 as the first output candidate. Prototype a timestamped event queue
between simulation and audio, with output times estimated from the audio
clock. Benchmark short delays for impacts separately from continuous music.
Compare existing recovered routines with a small mixer and optionally
miniaudio before choosing a sequencer. No dependency or license change here.
The contributor's library comparisons and license notes require independent
review before adoption. The archive contains no explicit license grant for
the experiment itself. Confirm reuse terms before shipping its code.

## What we checked privately

The clean USA Rev. 0 big-endian input (SHA-256
`9c18254abf6722b95aa782fcd310bd95f6bcf147da66beb77ce32ca90673ffc6`)
contains SN64 followed by a big-endian 2 at ROM offset `0x947C80`.
Two other strings at `0xB4930` and `0xB4938` lack that following word.
This supports investigating WESS alongside the [matching ledger](../../../config/functions.tsv)
and [WESS selectors](../omega/02/omega2-parameters.md). Confirm the loader,
version interpretation, sample encoding, loop points, output rate and bank
layout before choosing a decoder. [Aurora I](../aurora/aurora1.md) exercised
timing and control behavior through an [audio fixture](../../../tests/host/components/audio.c).
Actual playback remains unverified here.

## Timing evidence

The [contributor tables](../../../experiments/echo1/evidence/summary.md)
cover 33 offline and 18 SDL disk runs. The separate miniaudio logs cover
scheduled starts with pitch enabled and disabled. We reran the 33 offline
cases with GCC 14.2, Python 3.12.16 and NumPy 2.3.5. In the original review
28 metrics records agreed exactly. Five jittered 60 FPS cases differed in
derived device-time nonzero counts and sometimes one truncated frame in
the maximum. Rounded milliseconds agreed. The analyzer counts any nonzero
floating residual and truncates fractional frames. The regression check
uses event counts and frame-domain maxima instead.

Our additional sweep uses the clock-mapped strategy, 30% frame jitter,
48 kHz output and a 480-frame block. Each number is maximum steady spacing
error in ms. Delay starts at the simulation tick boundary.

| Added delay | 30 FPS | 60 FPS | 144 FPS |
|---|---:|---:|---:|
| 0 ms | 33.333 | 20.000 | 10.000 |
| 33.33 ms | 16.667 | 0 | 0 |
| 66.67 ms | 0 | 0 | 0 |

All nine runs retained all events without duplication. Catch-up after the
250 ms stall still produced up to 166.667 ms spacing error. Decide which
stale effects to suppress. Echo drops excess time after ten catch-up ticks,
so recheck behavior under the actual Aurora scheduling policy.

The contributor's long SDL disk run reported 47.8–96.9 ms steady latency
against a nominal 66.7 ms delay. The proposed ±5 ms target remains open.
One 60 FPS push capture differed from disk. Its cause remains uncertain.
No physical latency, stereo compatibility or gameplay fidelity claim follows.
SDL disk and miniaudio results came from Sagat and were not rerun here.

## Next experiment

On a real stereo device, log event positions outside the audible channels.
Move file writes off the callback. Measure callback timing separately from
device latency. Check pause boundaries, rapid restarts, stalled rendering,
voice exhaustion and pitch. Compare impacts with continuous playback.
Keep commercial media, recordings and generated outputs private.
No follow-up is assigned to Sagat.

## Provenance

The report is preserved verbatim. Experiment sources and analyzers retain
their original contents. The runner defaults to a local build directory.
The [compact records](../../../experiments/echo1/evidence/runs.jsonl)
retain metrics, metadata and disk checks. Regenerate repetitive per-event
CSV logs locally. The owner's original files have these SHA-256 digests.

- Echo-I.md — `9fa46f040023eaa23a5bbaba475f1378775109cda9ad030b560d8072bc273e00`
- Echo-I-tests.zip — `cdb43ebf4d2ba401c5a3ab51c7bc5b689d14fe06e01efdba320f8f507c1a1e9f`
