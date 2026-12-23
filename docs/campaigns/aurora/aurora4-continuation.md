# Aurora IV · Temple continuation

Branch `aurora/temple` from merged `77c5c0a`. Review by Mark. Do not merge.
Keep the clean USA Rev 0 ROM local. No game data or captures in Git, builds or CI.

* Preserve 2,277 exact functions, 757,136 matching bytes, three byte comparisons and the solo and duel traces.
* First gate is Sigma V's full input tape through the stage handoff, including live scheduling, collisions and resource ownership. Compare individual steps before judging presentation.
* Next connect live state to the native camera, geometry, actors, audio and input. Keep independent presentation and explicit regression modes. Mitigate the reported D3D12 duel failure and separate owner checks from CI.
* Finish with portable packages, stock checks, evidence, instructions and report. See Sigma IV/V, Delta XII/XIII, Echo I and Aurora III. No implementation claims at intake.

## Stage checkpoint

`native/temple` now runs the stock loader, live frame and process scheduler, encounters, stage and handoff. A bounded interpreter reads remaining target code **at runtime**. The existing projected package decoder services file transfers. No firmware, generated game code or new dependency. Build with CMake as in native/README.md and run `python3 native/tests/temple_run.py BUILD/temple/stage_trace "$ROM" --retries` from the repository root. A private scalar trace compared equal to all 4,461 Sigma V samples. All 58 reference events reproduced in the stock lab. This is headless. Next connect actors, geometry, WESS and live input, expand projections, rerun the private comparisons and check installed artifacts.

## Window checkpoint

All five retry starts match the private reference for 420 additional steps each. All three N64 comparisons, all 2,277 matches, the Sigma IV fight tables, 56 overlay scenarios and 12 CTests passed. The default interactive ROM launch and file drop now route to Temple. Explicit `--temple --verify` checks digest `b1087c80`, the step 4,381 transition and live geometry, with 4,054 sprite decodes and zero rejected frames on the tape. Sampled the window privately with SDL offscreen Vulkan. Windows prefers Vulkan with a D3D12 fallback. Owner hardware checks pending. Next connect the audio events, replace additional compatibility paths with checked C, test unscripted play and document remaining visual differences.

## Sound checkpoint

Installed Linux window replays (offscreen Vulkan) submit 119.32 FPS at cap 120 through all 4,461 steps, solo and duel still match. WESS now consumes value snapshots of the game's sound messages. The offline run emitted four music starts, 446 effects and 1,517 tag updates, with nonzero PCM and the same stage digest. Next validate SDL output, broaden native C execution, cover death/retry and improve the background and UI. No hardware claims.

## Native C checkpoint

Twenty-three audited definitions include damage, bounds, animation, random, power tier and three Temple overlay functions. The sound-enabled route recorded 279,035 direct calls across 22 entries (random_step also called internally). The same scalar trace agrees both before and after substitution. ASan and UBSan passed the integrated route with leak detection off (ptrace limitation). A separate installed SDL dummy-audio + Vulkan window replay delivered all messages at cap 144. The credits/title path stays outside the build. A loss transitions to stage −1, distinct from Wind. Next finish the backdrop, owner controls and final verification, then deliver packages and tracker evidence.

## Integrated play checkpoint

Inventory, power panel, difficulty 0–4, retry starts, the crossing backdrop and fixed pickup texture slots 605–614 are in. See native/RUN.md. Repeated the 4,461 + 2,100 comparisons, 13 CTests, offline sound, 17 alternate paths and three inventory/power branches. Clang ASan/UBSan passed (leak detection off). All three stock images compare equal. Next verify packaged binaries and publish the final report, instructions, tracker and device checklist. Keep review on PR #183.
