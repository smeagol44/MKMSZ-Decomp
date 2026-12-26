#!/usr/bin/env python3
"""Assemble a release candidate from narrowly selected, tested CI artifacts.
No network access, tag creation, or publication happens here.
"""
import argparse
import hashlib
import json
import re
from pathlib import Path
import shutil
import subprocess
import tarfile
import zipfile

from appimage import NOTICES, SOURCES
from contents import check
from version import ROOT, SHA, numeric, dotted, git, tags

NATIVE = "Absolute-Zero-"
LINUX_ARTIFACT = NATIVE + "Linux-x86_64-AppImage"
DECK_ARTIFACT = NATIVE + "SteamDeck-x86_64-AppImage"
WINDOWS_ARTIFACT = NATIVE + "Windows-x64"
AP_ARTIFACT = "mkmsz-apworld"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def files(folder):
    if not folder.is_dir() or folder.is_symlink():
        raise ValueError(f"Missing artifact directory: {folder.name}")
    paths = list(folder.rglob("*"))
    if any(p.is_symlink() or not (p.is_file() or p.is_dir()) for p in paths):
        raise ValueError("Unexpected link or nonregular file in artifact")
    return {p.relative_to(folder).as_posix() for p in paths if p.is_file()}


def expect(folder, expected):
    found = files(folder)
    if found != set(expected):
        raise ValueError(f"{folder.name}: unexpected files {sorted(found - set(expected))}, missing {sorted(set(expected) - found)}")


def source_archive(path):
    prefix = "AppImage-runtime-source/"
    with tarfile.open(path) as archive:
        members = archive.getmembers()
        if any(not m.isfile() for m in members) or sorted(m.name for m in members) != sorted(prefix + n for n in (*SOURCES, *NOTICES)):
            raise ValueError("Unexpected AppImage runtime source archive contents")
        for member in members:
            name = member.name.removeprefix(prefix)
            data = archive.extractfile(member).read()
            if name in SOURCES:
                if hashlib.sha256(data).hexdigest() != SOURCES[name][1]:
                    raise ValueError(f"AppImage runtime source mismatch: {name}")
            elif data != (ROOT / "absolute-zero/package/licenses" / name).read_bytes():
                raise ValueError(f"AppImage runtime notice mismatch: {name}")


def world(folder):
    ap = ROOT / "absolute-zero/archipelago"
    examples = {p.name for p in (ap / "examples").glob("*.yaml")}
    expect(folder, examples | {"mkmsz.apworld"})
    for name in examples:
        if (folder / name).read_bytes() != (ap / "examples" / name).read_bytes():
            raise ValueError(f"YAML mismatch: {name}")
    # The AP packaging scheme adds two keys to the manifest.
    expected = {p.relative_to(ap / "world").as_posix(): p
                for p in (ap / "world/mkmsz").rglob("*")
                if p.is_file() and "__pycache__" not in p.parts and p.suffix != ".pyc"}
    with zipfile.ZipFile(folder / "mkmsz.apworld") as archive:
        if sorted(archive.namelist()) != sorted(expected) or archive.testzip() is not None:
            raise ValueError("Unexpected or damaged AP world contents")
        for name, path in expected.items():
            data = archive.read(name)
            if name.endswith("/archipelago.json"):
                if json.loads(data) != {**json.loads(path.read_text()), "version": 7, "compatible_version": 7}:
                    raise ValueError("AP manifest mismatch")
            elif data != path.read_bytes().replace(b"\r\n", b"\n"):
                raise ValueError(f"AP world mismatch: {name}")
    return examples


def image(path, expected_name):
    if path.name != expected_name or path.stat().st_size < 1024 or path.read_bytes()[:4] != b"\x7fELF":
        raise ValueError("Invalid AppImage artifact")
    # Native CI has already run this exact packed file and checked the inner
    # installation before packing. No untrusted extraction is done here.


def notes(version, revision, kind, summary=""):
    prior = tags("--merged", revision)
    tag = "v" + dotted(prior[-1]) if prior else None
    span = f"{tag}..{revision}" if tag else revision
    changes = git("log", "--first-parent", "--format=%s", "-n", "50", span).splitlines()
    heading = f"# Absolute Zero v{version}\n\n"
    if kind != "release":
        heading += "**DRY RUN — not an official release.**\n\n"
    body = f"Source revision: `{revision}`.\n\n"
    if tag:
        body += f"Changes since {tag}.\n\n"
    elif summary:
        body += "First formal release of Absolute Zero.\n\n"
    else:
        body += "First formal release of Absolute Zero: Story, Randomizer, imported fighters and Archipelago multiworlds.\n\n"
    body += "## Install\n\nUse the Linux or Steam Deck AppImage, or extract the Windows ZIP and launch absolute-zero.exe beside SDL3.dll. Supply your own clean N64 USA Rev. 0 ROM; no game media is distributed. See INSTALL.md. For Archipelago, the host installs the matching mkmsz.apworld and uses the example YAMLs.\n\n"
    body += "## Verification\n\nThe release workflow builds and tests the pinned revision without original game media, including Linux, Windows, Steam Runtime, Archipelago and repository checks. Physical hardware and full manual multiplayer testing are separate.\n\n"
    if summary:
        body += "## What's new\n\n" + summary.strip() + "\n\n"
        # Squash commits contain the PR number at the end of the subject.
        # Never copy a subject or title into the custom-summary path.
        numbers = dict.fromkeys(match.group(1) for line in changes
                                if (match := re.search(r"\(#([1-9][0-9]*)\)$", line)))
        if numbers:
            body += "## Related pull requests\n\n" + ", ".join(
                f"[#{number}](https://github.com/smeagol44/MKMSZ-Decomp/pull/{number})" for number in numbers) + "\n"
    else:
        body += "## Recent changes\n\n" + "\n".join("- " + line for line in changes if line) + "\n"
    return heading + body


def assemble(incoming, output, version, revision, kind, summary=""):
    if summary and not summary.strip():
        raise ValueError("Custom release summary must not be whitespace only")
    version = dotted(numeric(version))
    if kind not in {"release", "dry-run"} or not SHA.fullmatch(revision) or git("rev-parse", "HEAD") != revision:
        raise ValueError("Release assembly must use the planned exact revision")
    if output.exists():
        raise ValueError("Output directory must be new")
    linux, deck, win, ap = (incoming / x for x in (LINUX_ARTIFACT, DECK_ARTIFACT, WINDOWS_ARTIFACT, AP_ARTIFACT))
    linux_name, deck_name = NATIVE + "x86_64.AppImage", NATIVE + "SteamDeck-x86_64.AppImage"
    runtime = "AppImage-runtime-source.tar"
    expect(linux, {linux_name, runtime})
    expect(deck, {deck_name, runtime})
    image(linux / linux_name, linux_name)
    image(deck / deck_name, deck_name)
    source_archive(linux / runtime)
    source_archive(deck / runtime)
    check(win)
    examples = world(ap)
    output.mkdir(parents=True)
    prefix = f"Absolute-Zero-v{version}"
    shutil.copyfile(linux / linux_name, output / f"{prefix}-Linux-x86_64.AppImage")
    shutil.copyfile(deck / deck_name, output / f"{prefix}-SteamDeck-x86_64.AppImage")
    for path in output.glob("*.AppImage"):
        path.chmod(0o755)
    shutil.copyfile(linux / runtime, output / runtime)
    with zipfile.ZipFile(output / f"{prefix}-Windows-x64.zip", "w", zipfile.ZIP_DEFLATED) as archive:
        for name in sorted(files(win)):
            archive.write(win / name, name)
    shutil.copyfile(ap / "mkmsz.apworld", output / "mkmsz.apworld")
    with zipfile.ZipFile(output / "Archipelago-examples.zip", "w", zipfile.ZIP_DEFLATED) as archive:
        for name in sorted(examples):
            archive.write(ap / name, name)
    shutil.copyfile(ROOT / "absolute-zero/RUN.md", output / "INSTALL.md")
    (output / "RELEASE-NOTES.md").write_text(notes(version, revision, kind, summary), encoding="utf-8")
    (output / "BUILD.json").write_text(json.dumps({"version": "v" + version, "kind": kind, "revision": revision}, indent=2) + "\n")
    (output / "SHA256SUMS.txt").write_text("".join(f"{digest(p)}  {p.name}\n" for p in sorted(output.iterdir())))
    return output


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("incoming", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--version", required=True)
    parser.add_argument("--revision", required=True)
    parser.add_argument("--kind", choices=("release", "dry-run"), required=True)
    parser.add_argument("--summary", default="", help="Custom public notes; replaces commit subjects with PR links")
    args = parser.parse_args()
    try:
        assemble(args.incoming, args.output, args.version, args.revision, args.kind, args.summary)
    except (ValueError, OSError) as exc:
        parser.exit(1, f"Release: {exc}\n")


if __name__ == "__main__":
    main()
