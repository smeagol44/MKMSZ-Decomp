# Aurora I continuation

Resume on `aurora/native-shell` from its published HEAD. Base `3496034`
has 2,254 exact functions and 722,116 / 811,908 matching bytes.
[Delta VII §5](../delta/delta7.md#5-aurora-i-acceptance-criteria) governs
acceptance. Mark reviews independently. Leave the PR unmerged.

Intake complete. No N64 source, build or media changes permitted here.
Use a separate native build, fixed 30 Hz and synthetic inputs only.
Next checkpoints in order of dependency:

1. Test core clock, timestamp queue, replay, interpolation and responsiveness.
2. Run SDL3, GPU, developer overlay, controls and preferences. Package for
   Linux, Deck and Windows. Separate execution from linking.
3. Extend component checks, portable placement and fighter contracts.
4. Verify preservation, refresh tracker and handoff, publish measured
   evidence and hardware checklist in the campaign report.

Keep this file short. Replace completed steps with commands and tested
revision pointers. Never infer physical display latency from a schedule.
