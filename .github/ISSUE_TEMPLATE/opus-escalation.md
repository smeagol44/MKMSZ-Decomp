---
name: Opus escalation
about: A function the work-package campaign could not match efficiently, handed to Opus
title: "Escalation: <scope>_<address> (<bytes> bytes)"
labels: opus-escalation
---

<!-- Never paste target assembly, hex words, ROM bytes or extracted data here. Describe the diff in words and counts. -->

**Function:** scope (global or overlay name), address, size in bytes.
**Target:** asm sha256 from the work-package manifest, and the private package name (reference only, not published).
**Best candidate:** word edits remaining, compiler profile (gcc2 or ido) and flags tried. The best C may be attached, since it is our own source.
**Remaining diff in words:** how many instructions differ, plus register-allocation or scheduling notes (for example "li a1 is scheduled after the lw of the controller pointer").
**Attempt history:** rounds, attempts per round, and approaches ruled out.
**Reproduce on the ROM host:** `python tools/workpkg.py try <private package> <key> <best.c>`.

**Ownership:** Opus claims by commenting "claimed". The campaign then adds the key to `experiments/workpkg_exclusions.tsv` and stops working on it. Opus delivers through its own PR. The campaign verifies that PR on the ROM and posts the evidence here.
