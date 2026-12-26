# Absolute Zero release management — Atlas IV

Mark manages releases only on an explicit owner instruction such as
**"Publish a release"** or **"Publish v0.8.0"**. A merge, successful test,
schedule, dry run or comment from another agent is never publication approval.
Do not manually tag or publish a release as part of routine development.

## Versions

`absolute-zero/VERSION` is the minimum current development target (0.7.0).
The first formal release is intended to be **v0.7.0**. A default release is
the greater of that target and the next patch after the highest stable v-tag;
use an explicit higher SemVer for a minor or major change. Versions already
tagged and versions below the target are refused. Release tags are stable
`vMAJOR.MINOR.PATCH`; pre-release channels are not in scope.

The build identity is generated from the actual checkout on every build.
The menu has a quiet version line; `absolute-zero --version` prints version,
kind and full source revision without SDL startup, a ROM or a display.
The startup log and diagnostic overlay include the identity. Windows
resources use the numeric version and the full descriptive identity.

- Ordinary builds: `v0.7.0-dev+g<revision>` (tracked changes add `.dirty`).
- Pull request builds: `v0.7.0-pr.<number>+g<revision>`.
- Release rehearsals: `v0.7.0-dryrun+g<revision>`.
- Official release candidates built by the explicitly authorized workflow:
  `v0.7.0`, with the exact full Git revision. Clean local builds at a stable tag
  report `v0.7.0-tagged+g<revision>` rather than implying a published package.
  An unpacked source tree without Git metadata
  reports revision unknown and is never eligible for the release workflow.

The numeric target can be raised in a normal reviewed PR when work warrants
a new minor/major version. No additional version bump commit is necessary
for a release; a later main build computes the next patch target from tags.
Metadata is not a signature: the published release page and SHA256SUMS are
the distribution source of truth.

## Run the workflow

In GitHub Actions, select **Absolute Zero release**, **Run workflow**, choose
`main`, optionally enter a stable version and custom **summary**, and leave **publish** unchecked
for a rehearsal. An actual release requires explicit owner authorization
and `publish=true` on the canonical repository's main. Mark should record
the requested version and check the run's actual revision before dispatch.
PRs touching the release system, including the shared build cache action,
automatically run the same read-only rehearsal. Ordinary CI continues
independently. Both rehearsal and publication use fresh compiler work and
new console reports. They may restore [hash-checked downloads](engineering/ci.md#build-inputs-and-test-scheduling).
A passing PR package is never substituted for a release build.

A nonempty custom summary replaces the automatic change subjects in both the
GitHub Release body and the packaged `RELEASE-NOTES.md`. Only numbered links
are extracted from squash-commit suffixes; PR titles are not copied. An empty
summary retains the existing automatic changelog. Release rehearsals on PRs
exercise the custom summary path. Use this option for a surprise-feature
release; repository history and linked PRs remain public.

The workflow pins one exact revision, runs the existing ROM-free Verify,
native Linux/Windows/Steam Runtime, Archipelago and tracker checks, assembles
only the named passed-run artifacts, generates release notes and prints
checksums. Build jobs have only contents:read. No original game files are
present on runners. The publish job is the only contents:write job; it
cannot run on a PR or with publish unchecked. It rejects a stale main or a
reused tag; creates a tag atomically at the tested revision, creates a draft for that tag, uploads the verified
assets, downloads and checks the checksums again, then publishes the draft
as latest. Never bypass a failed check or silently move a tag. If publishing
fails after tag or draft creation, leave both for review; inspect the tag target
and any uploaded assets before resuming with the owner. The next workflow preflight
compares all stable Git tags against published releases and refuses incomplete
state (including an orphan tag or visible draft); it will not silently skip
v0.7.0 or allow an explicit higher version to bypass this check.
Do not delete tags or releases
without explicit authorization.

A rehearsal publishes only a time-limited Actions artifact named
`distribution-dry-run-vX.Y.Z`. It makes no GitHub Release, tag or change to
main; the binaries say dry-run and the notes are visibly marked. A later
real release rebuilds the same pipeline as an official release, rather
than promoting a rehearsal artifact.

## Distribution

- Versioned Linux AppImage and Steam Deck AppImage (the existing older
  ABI builds and tested runtime paths).
- Versioned Windows x64 portable ZIP: extract and launch
  `absolute-zero.exe` next to its bundled `SDL3.dll`. No installer or
  separately installed Visual C++ runtime required; keep the DLL and notices.
- `mkmsz.apworld` and `Archipelago-examples.zip`, kept separate from the
  application. The room's generator installs the world, not the guest.
- `INSTALL.md`, `BUILD.json`, `RELEASE-NOTES.md`, `SHA256SUMS.txt`,
  dependency notices within the native packages, and the pinned
  `AppImage-runtime-source.tar` required by the runtime license.

Only the exact allowlisted outputs from the verification run are eligible.
Never upload ROMs, extracted assets, player saves, diagnostic captures,
personal session files, or locally produced private regression artifacts.
The user supplies their own compatible game image. Verify private media
locally when appropriate; never upload it or claim a ROM-free CI run proved
console/PC parity. Physical controller, Deck, full manual campaign and
public Archipelago room verification remain separate work.

Find the most recent published build at
[Latest release](https://github.com/smeagol44/MKMSZ-Decomp/releases/latest),
or browse [release history](https://github.com/smeagol44/MKMSZ-Decomp/releases).
The README and tracker link there without hand-maintained version numbers.
