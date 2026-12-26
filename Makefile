PYTHON ?= python3
ROM ?= baserom.z64
PS1 ?= baserom-ps1.zip
MYTH ?= ../MythologyKombat
ULTRA ?= ../ultralib
PSX ?= ../psxrecomp
CORE ?= ../mips-recomp-core
GHIDRA_ARG = $(if $(GHIDRA),--ghidra "$(GHIDRA)")
ANALYZER_ARG = $(if $(ANALYZER),--analyzer "$(ANALYZER)")
.NOTPARALLEL:
.PHONY: verify setup asm mixed matrix test sdk ports behavior analyzer clean

verify: asm mixed
	$(PYTHON) tools/progress.py
	cmp "$(ROM)" build/asm.z64
	cmp "$(ROM)" build/mixed.z64
	sha256sum build/asm.z64 build/mixed.z64

setup:
	bash tools/bootstrap.sh

asm mixed matrix:
	$(PYTHON) tools/build.py $@ "$(ROM)" $(GHIDRA_ARG) --jobs "$(JOBS)"

test:
	PYTHONPATH=tools $(PYTHON) -m unittest discover -s tests -v

sdk:
	$(PYTHON) tools/sdk.py "$(ROM)" "$(ULTRA)"

analyzer:
	bash tools/analyzer.sh "$(PSX)" "$(CORE)"

ports:
	$(PYTHON) tools/ports.py "$(ROM)" "$(PS1)" "$(MYTH)" $(ANALYZER_ARG)

behavior:
	$(PYTHON) tools/behavior.py "$(ROM)" "$(PS1)"

clean:
	rm -rf build

PERMUTER ?= ../decomp-permuter
ifeq ($(origin M2C),default)
M2C = ../m2c
endif
M2C ?= ../m2c
.PHONY: census audit traces refine panel tune drafts

census:
	$(PYTHON) tools/census.py "$(ROM)" $(GHIDRA_ARG)
	$(PYTHON) tools/queue_c.py
	$(PYTHON) tools/restarts.py "$(ROM)"

audit: verify census
	$(PYTHON) tools/units.py
	$(PYTHON) tools/compare_c.py "$(ROM)"
	$(PYTHON) tools/run_trace.py special "$(ROM)"
	$(PYTHON) tools/progress.py --census

traces: audit behavior
	$(PYTHON) tools/run_trace.py pickups "$(ROM)" "$(PS1)"
	$(PYTHON) tools/port_checks.py "$(ROM)" "$(PS1)"
	$(PYTHON) tools/lifecycle.py "$(ROM)" "$(PS1)"

refine: census
	$(PYTHON) tools/ports.py "$(ROM)" "$(PS1)" "$(MYTH)" --analyzer "$(or $(ANALYZER),build/psx-analyze)"
	$(PYTHON) tools/refine.py "$(ROM)" "$(PS1)"

panel:
	$(PYTHON) tools/panel.py "$(ROM)"

tune:
	$(PYTHON) tools/tune.py "$(ROM)" "$(PERMUTER)" experiments/resources.c palette_new palette_acquire

drafts: census
	$(PYTHON) tools/queue_c.py --rom "$(ROM)" --m2c "$(M2C)"

WIKI ?= ../MKMSZ-Randomizer.wiki
.PHONY: wiki
wiki:
	$(PYTHON) tools/pickups.py "$(ROM)" "$(WIKI)"

.PHONY: batch triage
batch: census
	$(PYTHON) tools/batch.py "$(ROM)" "$(M2C)" -j 4
	$(PYTHON) tools/triage.py

triage: census
	$(PYTHON) tools/triage.py

.PHONY: tune-texture
tune-texture:
	$(PYTHON) tools/tune.py "$(ROM)" "$(PERMUTER)" experiments/texture.c texture_acquire

.PHONY: tune-manager
tune-manager:
	$(PYTHON) tools/tune.py "$(ROM)" "$(PERMUTER)" experiments/manager.json pickup_manager

.PHONY: benchmark divergence record-pairs
benchmark: batch
	$(PYTHON) tools/benchmark.py "$(ROM)" "$(M2C)" -j 4

divergence: mixed
	$(PYTHON) tools/divergence.py "$(ROM)"

record-pairs:
	$(PYTHON) tools/record_pairs.py "$(ROM)" "$(PS1)"

JOBS ?= 4
.PHONY: scale scale-live rtl coverage sdk-exact
scale:
	$(PYTHON) tools/scale.py "$(ROM)" "$(M2C)" -j "$(JOBS)"

scale-live: census
	$(PYTHON) tools/frontier.py "$(ROM)"
	$(PYTHON) tools/scale.py "$(ROM)" "$(M2C)" --live -j "$(JOBS)"

rtl:
	$(PYTHON) tools/rtl.py "$(ROM)"

coverage: census
	$(PYTHON) tools/coverage_map.py "$(ROM)"

sdk-exact: sdk
	$(PYTHON) tools/sdk_exact.py "$(ROM)"

.PHONY: verify-sdk sdk-library sdk-source
# Fetch the external sources at the pinned commit. They stay outside this repository.
sdk-source:
	git clone --no-checkout https://github.com/decompals/ultralib "$(ULTRA)"
	git -C "$(ULTRA)" checkout --detach "$$(PYTHONPATH=tools $(PYTHON) -c 'import sdk_library; print(sdk_library.COMMIT)')"

# Show that every revision edit is needed, then link and compare the library alone.
sdk-library:
	$(PYTHON) tools/sdk_library.py "$(ROM)" --ultra "$(ULTRA)" --ablate
	$(PYTHON) tools/sdk_library.py "$(ROM)" --ultra "$(ULTRA)"

verify-sdk:
	$(PYTHON) tools/build.py external "$(ROM)" --ultra "$(ULTRA)" $(GHIDRA_ARG) --jobs "$(JOBS)"
	cmp "$(ROM)" build/external.z64
	sha256sum build/external.z64

# Keep the frozen live sweep outside build/scale when updating the live queue.
BASELINE ?= ../task5/build/scale
.PHONY: review review-drafts packages large actor-pair
review:
	@mkdir -p build
	$(PYTHON) tools/review.py "$(ROM)"

review-drafts:
	@mkdir -p build
	$(PYTHON) tools/review.py "$(ROM)" --baseline "$(BASELINE)"

packages:
	@mkdir -p build
	$(PYTHON) tools/packages.py "$(ROM)"

large: census
	$(PYTHON) tools/large.py "$(ROM)" "$(M2C)" --baseline "$(BASELINE)" -j "$(JOBS)"
	$(PYTHON) tools/large_rtl.py "$(ROM)" "$(BASELINE)"

actor-pair:
	$(PYTHON) tools/actor_pair.py "$(ROM)" "$(PS1)"

.PHONY: large-live
large-live: scale-live
	$(PYTHON) tools/large.py "$(ROM)" "$(M2C)" --live -j "$(JOBS)"

.PHONY: replay8a unlinked
replay8a:
	$(PYTHON) tools/replay8a.py "$(ROM)" "$(M2C)" -j "$(JOBS)"

unlinked: census
	$(PYTHON) tools/unlinked.py "$(ROM)" "$(M2C)" -j "$(JOBS)"

# Matching work packages. Packages hold target assembly: keep them outside git.
WP_PLAN ?= experiments/workpkg_batch01.tsv
WP_BATCH ?= batch01
WP_OUT ?= ../mkmsz-packages
.PHONY: workpkg workpkg-selftest workpkg-receipt
# Needs build/scale/live-all.tsv from `make scale-live` so existing exact drafts are screened out.
workpkg: census
	$(PYTHON) tools/workpkg.py export "$(ROM)" "$(WP_PLAN)" --batch "$(WP_BATCH)" --out "$(WP_OUT)" --keep-going

workpkg-selftest:
	$(PYTHON) tools/workpkg.py selftest

# Fresh full-ROM build of the checked-out integration commit: make workpkg-receipt WP_COMMIT=<sha> WP_EXPECT="global_8000E000 ..."
workpkg-receipt:
	$(PYTHON) tools/workpkg.py receipt "$(ROM)" --commit "$(WP_COMMIT)" --expect $(WP_EXPECT) --out "$(WP_OUT)/receipt-$(WP_COMMIT).json"

# Explicit entry points. Keep verify as the first (default) goal.
.PHONY: n64 n64-check ps1 ps1-exe ps1-track ps1-test ps1-prepare ps1-analyze ps1-panel pc
PS1_PYTHON ?= $(PYTHON)
PS1_WORK ?= build/ps1/ghidra
PS1_SCOPE ?= resident
PS1_ANALYSIS = "$(PS1_PYTHON)" ps1/ghidra/psx_analysis.py --work "$(PS1_WORK)"

n64: verify

# The external build overwrites functions-O2.json. Compare it to a
# snapshot taken between builds, then check the pinned digests and images.
OMEGA6 ?= 0
GROWTH_MODE = $(if $(filter 1,$(OMEGA6)),--omega6)
.PHONY: n64-inputs
n64-inputs:
	@test "$(OMEGA6)" = 0 || test "$(OMEGA6)" = 1 || { echo 'OMEGA6 must be 0 or 1'; exit 1; }
	$(PYTHON) tools/verify_growth.py --preflight "$(ROM)" $(GROWTH_MODE) $(if $(PREVIOUS),"$(PREVIOUS)")

# Validate every .data label-vector catalog row against the ROM and list all
# indexed jumps (build/label_vectors.tsv). See docs/campaigns/delta/delta2.md.
.PHONY: label-vectors
label-vectors:
	$(PYTHON) tools/label_vectors.py check "$(ROM)"
	$(PYTHON) tools/label_vectors.py scan "$(ROM)" --out build/label_vectors.tsv

n64-check: n64-inputs census verify label-vectors
	cmp config/census.json build/census.json
	$(PYTHON) tools/progress_dashboard.py --check
	cp build/functions-O2.json build/n64-mixed-report.json
	rm build/functions-O2.json
	$(MAKE) verify-sdk
	cmp build/n64-mixed-report.json build/functions-O2.json
	$(PYTHON) tools/verify_growth.py $(GROWTH_MODE) "$(or $(PREVIOUS),build/n64-mixed-report.json)"

ps1: ps1-exe

ps1-exe:
	"$(PS1_PYTHON)" ps1/baseline.py --exe-only "$(PS1)"

ps1-track:
	"$(PS1_PYTHON)" ps1/baseline.py "$(BIN)" "$(PS1)" "$(MYTH)" --cue "$(CUE)"

ps1-test:
	"$(PS1_PYTHON)" ps1/ghidra/test_analysis.py
	"$(PS1_PYTHON)" -m unittest discover -s ps1 -p test_correspondences.py -v

ps1-prepare:
	$(PS1_ANALYSIS) prepare "$(PS1)"

ps1-analyze:
	$(PS1_ANALYSIS) analyze "$(PS1_SCOPE)"

# Replay the Task 1 selection against its historical ranking input.
ps1-panel:
	mkdir -p build/ps1
	git show 69bf2a5dc2f90e4c1aebdfc5b31e59da5d3836fc:config/functions.tsv > build/ps1/task1-functions.tsv
	"$(PS1_PYTHON)" ps1/panel.py "$(ROM)" "$(PS1)" "$(MYTH)" --task1-manifest build/ps1/task1-functions.tsv
	cmp ps1/panel.tsv build/ps1/panel-task1.tsv

pc:
	@echo "The pc target is reserved. The PC application is a CMake project of its own, see docs/targets.md." >&2
	@exit 2

.PHONY: quality constraints source-audit portability
quality: constraints source-audit portability

constraints:
	$(PYTHON) tools/register_constraints.py

source-audit:
	$(PYTHON) tools/source_audit.py $(if $(AUDIT_BASE),--against "$(AUDIT_BASE)")

portability:
	$(PYTHON) tools/portability.py $(if $(HOST_GCC),--cc "$(HOST_GCC)")

# Delta IV host diagnostics. Media-free. layout-probe also needs make setup.
# delta6-experiments runs after portability-audit so its production ladder can
# read the audit receipts. RANDOMIZER=<checkout> adds the MKMSZR comparison.
.PHONY: host-diagnostics portability-audit layout-probe portability-experiments delta6-experiments delta7-experiments aurora-prototypes native-readiness dependency-core platform-identity platform-foundations target-arith
host-diagnostics: portability-audit layout-probe portability-experiments delta6-experiments delta7-experiments native-readiness dependency-core

portability-audit: portability
	$(PYTHON) tools/portability_audit.py --objects $(if $(HOST_GCC),--cc "$(HOST_GCC)")

layout-probe:
	$(PYTHON) tools/layout_probe.py $(if $(HOST_GCC),--cc "$(HOST_GCC)")

portability-experiments:
	$(PYTHON) tools/portability_experiments.py $(if $(HOST_GCC),--cc "$(HOST_GCC)")

delta6-experiments: | portability-audit
	$(PYTHON) tools/delta6.py $(if $(RANDOMIZER),--randomizer "$(RANDOMIZER)")

# Delta VII production probes, scheduling and lifetime fixtures. The Aurora
# prototypes are separate because they need optional SDL2 and Dear ImGui.
delta7-experiments:
	$(PYTHON) tools/delta7.py

aurora-prototypes:
	$(PYTHON) tools/aurora_proto.py

# Delta VIII: compile, link and verified levels for every unit. Media-free; Clang adds target layouts.
native-readiness:
	$(PYTHON) tools/native_readiness.py $(if $(HOST_GCC),--cc "$(HOST_GCC)")

# Delta IX: the dependency core per function, blockers classified. Media-free.
dependency-core:
	$(PYTHON) tools/dependency_core.py $(if $(HOST_GCC),--cc "$(HOST_GCC)")

# Delta IX: check the platform identities against your own ROM (nothing is written).
platform-identity:
	$(PYTHON) tools/platform_identity.py --rom $(ROM) --scan

# Delta X: host ABIs, the compatibility layer on every ABI, host profile v3 and record accessors.
# Needs Clang, LLD and Node.js. Media-free.
platform-foundations:
	$(PYTHON) tools/platform_foundations.py --all $(if $(HOST_GCC),--cc "$(HOST_GCC)")

# Delta X: the target's 64-bit division helpers from your own ROM against their contract (nothing is written).
target-arith:
	$(PYTHON) tools/target_arith.py --rom $(ROM)

# Native synthetic fixtures only. Keep the reserved pc goal separate.
PICKUP_CC ?= gcc
.PHONY: pickup-predict
pickup-predict:
	$(PYTHON) tools/pickup_replay.py --cc "$(PICKUP_CC)"

.PHONY: pickup-replay
pickup-replay:
	$(PYTHON) tools/pickup_reference.py "$(ROM)" --cc "$(PICKUP_CC)"

# Private N64 site replays and paired particle data. See docs/campaigns/omega/12/omega12-low-access.md.
.PHONY: target-access
target-access:
	$(PYTHON) tools/target_access.py "$(ROM)" "$(PS1)"
