"""Private Linux test. python installation.py BUILD MKMSZ.z64 TRILOGY.z64 [packaged-executable]

All sources, extractions, captures and profile edits used by clients are in a
temporary directory. Only the two copies are unlinked, never the originals.
"""
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

build, game, donor, *package = map(lambda arg: Path(arg).resolve(), sys.argv[1:])
app = package[0] if package else build / "absolute-zero"
probe = build / "installed_test"


def fingerprint(path):
    return hashlib.sha256(path.read_bytes()).digest()


def catalog(folder):
    return {str(p.relative_to(folder)): fingerprint(p) for p in folder.rglob("*") if p.is_file()}


with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    folder = root / "AbsoluteZero"
    cast = folder / "characters"
    cast.mkdir(parents=True)
    extras = folder / "randomizer"
    extras.mkdir()
    original = root / "old-game.z64"
    trilogy = root / "old-donor.z64"
    shutil.copyfile(game, original)
    shutil.copyfile(donor, trilogy)
    env = dict(os.environ, XDG_DATA_HOME=tmp, HOME=tmp, SDL_AUDIODRIVER="dummy", APPIMAGE_EXTRACT_AND_RUN="1")
    env.pop("ROM", None)
    env.pop("DONOR", None)

    def run(*args, succeeds=True):
        done = subprocess.run(args, cwd=folder, env=env, stderr=subprocess.STDOUT, stdout=subprocess.PIPE,
                              text=True, timeout=240)
        if (done.returncode == 0) != succeeds or done.returncode < 0:
            raise RuntimeError(f"{args}: {done.returncode}\n{done.stdout[-1200:]}")
        if succeeds:
            print(done.stdout.strip().splitlines()[-1:] or ["OK"], flush=True)
        return done.stdout

    game_pack, bank = folder / "mythologies.azr", folder / "trilogy.azr"
    # A real imported fighter, with a local edit, and an existing save marker.
    run(build / "soul", "extract", trilogy, root / "reference")
    shutil.copytree(root / "reference/cyrax", cast / "cyrax")
    move = cast / "cyrax/moves/net.json"
    move.write_text(json.dumps(dict(json.loads(move.read_text()), title="My Net"), indent=2))
    save = bytearray(2048)
    struct.pack_into(">II", save, 0x5c, 3, 3)
    (folder / "campaign.sav").write_bytes(save)
    (extras / "campaign.sav").write_bytes(save)
    (folder / "settings.ini").write_text(f"rom={original}\nvolume=65\nfuture_key=keep\n")
    (extras / "extras.txt").write_text(f"seed=Atlas V\ndonor={trilogy}\n")
    keep = [move, folder / "campaign.sav", extras / "campaign.sav", folder / "settings.ini"]
    before = {p: fingerprint(p) for p in keep}
    run(probe, "migrate")
    first = [fingerprint(p) for p in (game_pack, bank)]
    assert game_pack.read_bytes().startswith(b"AZR1GAME") and bank.read_bytes().startswith(b"AZR1CAST")
    run(app, "--install", trilogy, succeeds=False)
    run(app, "--install-trilogy", original, succeeds=False)
    assert [fingerprint(p) for p in (game_pack, bank)] == first
    # A damaged set recovers via the old settings. Stranded scratch files
    # are never selected. A full replacement must also succeed.
    bank.write_bytes(bank.read_bytes()[:100])
    bad = bytearray(game_pack.read_bytes())
    bad[len(bad) // 2] ^= 1
    game_pack.write_bytes(bad)
    (folder / "mythologies.azr.incomplete.tmp").write_bytes(b"incomplete")
    run(app, "--rom", game_pack, "--campaign", "--verify", succeeds=False)
    run(probe, "recover")
    assert [fingerprint(p) for p in (game_pack, bank)] == first
    # SOUL must accept a new image with no bank or remembered source,
    # and prepare voices now even if that image is gone on next launch.
    bank.unlink()
    (extras / "extras.txt").unlink()
    run(probe, "independent", trilogy)
    assert fingerprint(bank) == first[1]
    run(app, "--install", original)
    run(app, "--install-trilogy", trilogy)
    assert fingerprint(game) == fingerprint(original) and fingerprint(donor) == fingerprint(trilogy)
    original.unlink()
    trilogy.unlink()
    print("Both original locations are now absent.", flush=True)
    output = run(probe, "play")
    assert output.count("840 live ticks") == 4
    run(build / "instant_test", game_pack, "record")
    def profile():
        return {p: fingerprint(p) for p in folder.rglob("*") if p.is_file() and
                "diagnostics" not in p.parts and p != folder / "training.azclip"}

    before_training = profile()
    run(probe, "training")
    assert before_training == profile()
    run(probe, "combat")
    run(probe, "local")
    run(probe, "versus")
    run(probe, "interactions")
    run(probe, "traverse")
    stable = {p: fingerprint(p) for p in folder.rglob("*") if p.is_file() and "diagnostics" not in p.parts}
    run(probe, "watch")
    run(probe, "watch-training")
    assert "450 checks matched" in run(app, "--verify-clip", "training.azclip", folder)
    run(app, "--verify-clip", "training.azclip", extras, succeeds=False)
    assert "450 checks matched" in run(app, "--verify-clip", "combat.azclip", folder)
    assert "450 checks matched" in run(app, "--verify-clip", "local.azclip", folder)
    for arena in range(3):
        assert "450 checks matched" in run(app, "--verify-clip", f"versus{arena}.azclip", folder)
    run(build / "instant_test", game_pack, "watch")
    assert stable == {p: fingerprint(p) for p in folder.rglob("*") if p.is_file() and "diagnostics" not in p.parts}
    print("Cold playback of four existing modes and Training passed without changing any player files.", flush=True)
    report = (folder / "diagnostics" / "diagnostics.txt").read_text()
    for mode in ("mode=stock", "mode=story", "fighter=cyrax", "mode=randomizer", "mode=archipelago"):
        assert mode in report, mode
    for private in ("Atlas V", "localhost", "0123456789ABCDEF", str(root), ".z64", ".azr"):
        assert private not in report, private
    print(output.strip(), flush=True)
    assert all(fingerprint(p) == digest for p, digest in before.items())
    # Check all fighters except the one intentionally edited.
    actual = catalog(cast)
    for file, digest in catalog(root / "reference").items():
        if not file.startswith("cyrax/"):
            assert actual.get(file) == digest, file
    run(probe, "restart")
    assert all(fingerprint(p) == digest for p, digest in before.items())
    print(f"Preserved player files and checked {len(actual)} character files.", flush=True)
    run(app, "--rom", game_pack, "--stage", "temple", "--at", "580", "--capture", root / "live.png")
    assert (root / "live.png").stat().st_size > 1024
    run(app, "--rom", game_pack, "--solo", "--verify")
    run(app, "--rom", game_pack, "--duel", "--verify")
    run(build / "temple_live", game_pack)
    replay = run(app, "--rom", game_pack, "--campaign", "--verify")
    assert "digest=7dc16d36" in replay and "dropped=0" in replay
    print(replay.strip())
