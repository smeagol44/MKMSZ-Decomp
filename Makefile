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
	$(PYTHON) tools/build.py $@ "$(ROM)" $(GHIDRA_ARG)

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
