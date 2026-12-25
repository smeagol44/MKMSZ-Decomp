"""
Plays whole multiworlds against the real Archipelago: Generate.py makes them, MultiServer.py hosts them, and
archipelago_bot, which is the application's own session and connection, plays every Sub-Zero world by the rules of
what can be reached. The players of other games are played here, sphere by sphere as the generator found them.

At the end every world holds exactly what the multiworld meant it to have, whatever was interrupted on the way.

    python multiworld.py ARCHIPELAGO BOT [--seeds N] [--first N] [--only NAME]

It needs the Python of that Archipelago with its requirements, and archipelago/world/mkmsz in its worlds folder.
"""

from __future__ import annotations

import argparse
import asyncio
import collections
import json
import os
import pathlib
import pickle
import random
import re
import shutil
import socket
import ssl
import subprocess
import sys
import tempfile
import zipfile
import zlib

GAME = "Mortal Kombat Mythologies - Sub-Zero"
PLACES = 92
KEYS, POWER, SINGLE, WAYS, TRAPS = range(11, 32), 10, range(41, 50), range(51, 59), range(71, 74)
OTHERS = ("APQuest", "ChecksFinder")
ENVIRONMENT = {**os.environ, "SKIP_REQUIREMENTS_UPDATE": "1", "PYTHONUNBUFFERED": "1"}


def options(rng: random.Random, name: str, **fixed) -> dict:
    mine = {
        "goal": rng.choice(["fortress", "all_stages"]),
        "required_powers": rng.randint(0, 9),
        "stage_access": rng.choice(["open", "items"]),
        "starting_stages": rng.randint(1, 4),
        "powers": rng.choice(["progressive", "individual", "experience"]),
        "shuffled_power_order": rng.random() < 0.5,
        "shuffled_enemies": rng.random() < 0.5,
        "lives": rng.randint(1, 10),
        "trap_chance": rng.choice([0, 20, 60]),
        "death_link": rng.random() < 0.5,
        "death_link_amnesty": rng.randint(1, 4),
        "progression_balancing": rng.choice([0, 50]),
    }
    return {"name": name, "game": GAME, GAME: {**mine, **fixed}}


def expected(data: dict, slot: int) -> dict[str, int]:
    """What the world of a slot holds once everything was found."""
    items: collections.Counter[int] = collections.Counter(data["precollected_items"][slot])
    for world in data["locations"].values():
        items.update(item for item, receiver, _ in world.values() if receiver == slot)
    rules = data["slot_data"][slot]
    stages = sum(1 << way - WAYS[0] for way in WAYS if items[way]) if rules["stage_access"] else 255
    have = sum(1 << power - SINGLE[0] for power in SINGLE if items[power])
    lives = rules["lives"] - 1 + items[7]
    # Two Herbs and a Potion are there from the start.
    return {
        "received": items.total(),
        "keys": sum(1 << key - KEYS[0] for key in KEYS if items[key]),
        "powers": min(9, items[POWER]) if rules["powers"] == 0 else have.bit_count(),
        "have": have,
        "stages": stages,
        "lives": lives,
        "sparks": min(3, items[8]),
        "consumables": 3 + sum(items[item] for item in (1, 2, 3, 4, 5, 6, 9)),
        "traps": tuple(items[trap] for trap in TRAPS),
    }


def report(text: str) -> dict:
    values = {}
    for key, value in re.findall(r"(\w+)=(\S+)", text):
        if key == "traps":
            values[key] = tuple(int(part) for part in value.split(","))
        else:
            values[key] = int(value, 16 if key in ("keys", "have", "stages") else 10)
    return values


class Server:
    def __init__(self, archipelago: pathlib.Path, game: pathlib.Path, folder: pathlib.Path, *extra: str):
        with socket.socket() as free:
            free.bind(("127.0.0.1", 0))
            self.port = free.getsockname()[1]
        self.command = [sys.executable, "MultiServer.py", "--host", "127.0.0.1", "--port", str(self.port), *extra, str(game)]
        self.archipelago, self.log = archipelago, folder / "server.log"
        self.process: subprocess.Popen | None = None

    async def start(self) -> None:
        with self.log.open("ab") as log:
            self.process = subprocess.Popen(self.command, cwd=self.archipelago, env=ENVIRONMENT, stdin=subprocess.PIPE, stdout=log, stderr=log)
        for _ in range(300):
            await asyncio.sleep(0.1)
            if self.process.poll() is not None:
                break
            with socket.socket() as probe:
                if probe.connect_ex(("127.0.0.1", self.port)) == 0:
                    return
        raise SystemExit(f"The server didn't start:\n{self.log.read_text()[-2000:]}")

    async def stop(self) -> None:
        """In good order, so that it saves."""
        assert self.process and self.process.stdin
        self.process.stdin.write(b"/exit\n")
        self.process.stdin.close()
        for _ in range(100):
            if self.process.poll() is not None:
                return
            await asyncio.sleep(0.1)
        self.process.kill()
        self.process.wait()


class Other:
    """A player of another game, who goes by the spheres of the generator."""

    def __init__(self, data: dict, slot: int, address: str, tls: ssl.SSLContext | None, password: str | None):
        self.data, self.slot, self.address, self.tls, self.password = data, slot, address, tls, password
        self.info = data["slot_info"][slot]
        self.items: list[int] = []
        self.checked: set[int] = set()
        self.deaths = 0
        self.lines: list[str] = []

    async def say(self, **command) -> None:
        await self.socket.send(json.dumps([command]))

    async def play(self) -> None:
        from websockets.asyncio.client import connect
        from websockets.exceptions import ConnectionClosed

        while True:
            try:
                self.joined = asyncio.Event()
                async with connect(self.address, ssl=self.tls, max_size=None) as self.socket:
                    listening = asyncio.create_task(self.listen())
                    await self.say(
                        cmd="Connect", game=self.info.game, name=self.info.name, password=self.password, uuid=f"test{self.slot}",
                        version={"major": 0, "minor": 6, "build": 8, "class": "Version"}, items_handling=7, tags=["AP", "DeathLink"],
                        slot_data=False)
                    playing = asyncio.create_task(self.go_on())
                    try:
                        # Without a connection nothing comes that it could wait for.
                        await asyncio.wait({listening, playing}, return_when=asyncio.FIRST_COMPLETED)
                        if playing.done():
                            return playing.result()
                        listening.result()
                    finally:
                        listening.cancel()
                        playing.cancel()
            except (ConnectionClosed, OSError):
                await asyncio.sleep(0.2)

    async def listen(self) -> None:
        async for message in self.socket:
            for command in json.loads(message):
                if command["cmd"] == "Connected":
                    # What was on its way when the server went down has to be sent again.
                    self.checked = set(command["checked_locations"])
                    self.joined.set()
                elif command["cmd"] == "ReceivedItems":
                    if command["index"] == 0:
                        self.items = []
                    assert command["index"] == len(self.items), "the server left something out"
                    self.items += [item["item"] for item in command["items"]]
                elif command["cmd"] == "Bounced" and "DeathLink" in command.get("tags", ()):
                    self.deaths += 1

    async def go_on(self) -> None:
        await self.joined.wait()
        need = len(self.data["precollected_items"][self.slot])
        for sphere in self.data["spheres"]:
            places = sorted(sphere.get(self.slot, ()))
            # Whatever the earlier spheres hold for this world has to be here first.
            while len(self.items) < need:
                await asyncio.sleep(0.01)
            fresh = [place for place in places if place > 0 and place not in self.checked]
            if fresh:
                await self.say(cmd="LocationChecks", locations=fresh)
                self.checked.update(fresh)
            for player, found in sphere.items():
                world = self.data["locations"].get(player, {})
                need += sum(1 for place in found if place in world and world[place][1] == self.slot)
        rest = [place for place in self.data["locations"][self.slot] if place not in self.checked]
        if rest:
            await self.say(cmd="LocationChecks", locations=rest)
        await self.say(cmd="StatusUpdate", status=30)
        await self.say(cmd="Say", text="Everything \u00e9lse is done \U0001f44d \"here\" \\")
        await asyncio.sleep(1)


class Game:
    def __init__(self, arguments: argparse.Namespace, folder: pathlib.Path, players: list[dict], seed: int):
        self.archipelago, self.bot, self.folder = arguments.archipelago.resolve(), arguments.bot.resolve(), folder
        import yaml

        (folder / "players").mkdir(parents=True)
        for number, player in enumerate(players):
            (folder / "players" / f"{number}.yaml").write_text(yaml.safe_dump(player, allow_unicode=True), encoding="utf-8")
        made = subprocess.run(
            [sys.executable, "Generate.py", "--player_files_path", str(folder / "players"), "--outputpath", str(folder), "--seed", str(seed)],
            cwd=self.archipelago, env=ENVIRONMENT, stdin=subprocess.DEVNULL, capture_output=True, text=True)
        self.archive = next(folder.glob("AP_*.zip"), None)
        if made.returncode or not self.archive:
            raise SystemExit(f"Generate.py failed:\n{made.stdout[-3000:]}{made.stderr[-3000:]}")
        from MultiServer import Context

        with zipfile.ZipFile(self.archive) as archive:
            name = next(name for name in archive.namelist() if name.endswith(".archipelago"))
            self.data = Context.decompress(archive.read(name))
            # The server saves next to it.
            self.file = folder / name
            self.file.write_bytes(archive.read(name))
        self.mine = [slot for slot, info in self.data["slot_info"].items() if info.game == GAME]
        self.others = [slot for slot, info in self.data["slot_info"].items() if info.game != GAME]

    def rename(self, name: str) -> None:
        """As if its generator had happened on the name of another multiworld."""
        packed = self.file.read_bytes()
        whole = pickle.loads(zlib.decompress(packed[1:]))
        whole["seed_name"] = name
        self.file.write_bytes(packed[:1] + zlib.compress(pickle.dumps(whole)))

    async def run_bot(self, slot: int, server: str, *extra: str, environment: dict | None = None, folder: str = "") -> tuple[int, str]:
        name = self.data["slot_info"][slot].name
        home = self.folder / f"home{slot}{folder}"
        home.mkdir(exist_ok=True)
        process = await asyncio.create_subprocess_exec(
            str(self.bot), server, name, f"{home}{os.sep}", *extra, env={**ENVIRONMENT, **(environment or {})},
            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        out, errors = await process.communicate()
        with (self.folder / f"bot{slot}.log").open("ab") as log:
            log.write(errors + out)
        return process.returncode or 0, out.decode()

    def check(self, slot: int, code: int, text: str) -> dict:
        name = self.data["slot_info"][slot].name
        have, want = report(text), expected(self.data, slot)
        wrong = {key: (have.get(key), value) for key, value in want.items() if have.get(key) != value}
        if code or have.get("found") != PLACES or wrong:
            raise SystemExit(f"{name} in {self.folder}: code {code}, {text.strip()}\nhave and should have: {wrong}\n"
                             f"{(self.folder / f'bot{slot}.log').read_text()[-1500:]}")
        return have


async def interrupted(game: Game, slot: int, server: str, rng: random.Random, *extra: str) -> tuple[int, str]:
    """Closed, killed and cut off again and again, and then to the end."""
    for _ in range(rng.randint(3, 6)):
        how = rng.choice(["stop", "quit"])
        code, text = await game.run_bot(slot, server, f"{how}={rng.randint(1, 25)}", f"drop={rng.randint(5, 20)}", f"pace={rng.randint(0, 20)}", *extra)
        if code == 0:
            break
        if code != {"stop": 3, "quit": 4}[how]:
            return code, text
    return await game.run_bot(slot, server, "drop=15", *extra)


async def scenario(name: str, arguments: argparse.Namespace, folder: pathlib.Path, seed: int) -> str:
    rng = random.Random(f"{name} {seed}")
    others = [{"name": f"Other{i}", "game": other, other: {}} for i, other in enumerate(OTHERS)
              if (arguments.archipelago / "worlds" / other.lower()).exists()]
    names = ["Kuai", "Bi-Han", "Zoë & Co \"\\", "Sub-Zero"]
    password, tls, extra, server_extra, environment = None, None, [], [], {}
    # So that other people's items keep coming for all of them.
    if name == "plain":
        players = [options(rng, player) for player in names[: rng.randint(1, 4)]] + others[: rng.randint(0, 3)]
    elif name == "interruptions":
        players = [options(rng, player) for player in names[:3]] + others[:2]
    elif name == "password and TLS":
        password = "ice \"and\" sn\u00f6w"
        players = [options(rng, names[2]), options(rng, names[3])] + others[:1]
        extra, server_extra = [f"password={password}"], ["--password", password]
        key, certificate = folder / "key.pem", folder / "certificate.pem"
        subprocess.run(["openssl", "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-keyout", key, "-out", certificate, "-days", "2",
                        "-subj", "/CN=localhost", "-addext", "subjectAltName=DNS:localhost"], check=True, capture_output=True)
        server_extra += ["--cert", str(certificate), "--cert_key", str(key)]
        environment = {"SSL_CERT_FILE": str(certificate)}
        tls = ssl.create_default_context(cafile=str(certificate))
    elif name == "DeathLink":
        players = [options(rng, player, death_link=True, death_link_amnesty=1 + i) for i, player in enumerate(names[:2])] + others[:1]
        extra = ["fall=4", "drop=0"]
    elif name == "one slot twice":
        players = [options(rng, "Kuai")] + others[:1]
    elif name == "another multiworld":
        # The first begins alone, so something has to be within reach.
        players = [options(rng, player, stage_access="open") for player in names[:2]] + others[:1]
    elif name == "release and collect":
        # One empties the other's stages by collecting. Each still has to clear its own.
        players = [options(rng, "Kuai"), options(rng, "Bi-Han", goal="all_stages")]
        server_extra = ["--release_mode", "auto", "--collect_mode", "auto"]
    else:
        players = [options(rng, player) for player in names[:2]] + others[:1]

    game = Game(arguments, folder, players, seed)
    server = Server(game.archipelago, game.file, folder, *server_extra)
    await server.start()
    address = f"localhost:{server.port}"
    scheme = "wss" if tls else "ws"
    others_play = [Other(game.data, slot, f"{scheme}://{address}", tls, password) for slot in game.others]
    tasks = [asyncio.create_task(other.play()) for other in others_play]
    note = ""
    try:
        if name == "refusals":
            slot = game.mine[0]
            for given, want in (("Nobody", "Nobody in this multiworld has the name"), (game.data["slot_info"][game.others[0]].name, "plays another game")):
                process = await asyncio.create_subprocess_exec(str(game.bot), address, given, f"{folder}{os.sep}", stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
                out = (await process.communicate())[0].decode()
                if process.returncode != 5 or want not in out:
                    raise SystemExit(f"{given}: {out}")
            code, text = await game.run_bot(slot, "localhost:1", folder="nowhere")
            if code != 5:
                raise SystemExit(f"a server that isn't there: {code} {text}")
            # 127.1 is this computer as well, but the client takes it for one far away. There it wants TLS.
            code, text = await game.run_bot(slot, f"127.1:{server.port}", "password=secret", folder="bare")
            if code != 5 or "no encrypted connection" not in text:
                raise SystemExit(f"a server without TLS: {code} {text}")
            code, text = await game.run_bot(slot, f"ws://127.1:{server.port}", "password=secret", "stop=1", folder="bare")
            if code != 3:
                raise SystemExit(f"without TLS, as the player wants it: {code} {text}")
            shutil.rmtree(folder / f"home{slot}bare")
        if name == "password and TLS":
            for wrong, want in (([], "needs a password"), (["password=no"], "password is wrong")):
                code, text = await game.run_bot(game.mine[0], address, *wrong, environment=environment, folder="wrong")
                if code != 5 or want not in text:
                    raise SystemExit(f"{wrong}: {code} {text}")
            code, text = await game.run_bot(game.mine[0], address, *extra, folder="distrust")
            if code != 5 or "certificate" not in text:
                raise SystemExit(f"a certificate that nobody knows: {code} {text}")
        if name == "another multiworld":
            # The room is gone after some finds. At its address is another one with the same name, and the first is back later at another address.
            slot = game.mine[0]
            code, before = await game.run_bot(slot, address, "quit=12", "pace=20")
            if code != 4:
                raise SystemExit(f"the beginning: {code} {before}")
            await server.stop()
            another = Game(arguments, folder / "another", players, seed + 1000)
            another.rename(game.data["seed_name"])
            intruder = Server(another.archipelago, another.file, folder / "another")
            intruder.command[intruder.command.index(str(intruder.port))] = str(server.port)
            intruder.port = server.port
            await intruder.start()
            code, text = await game.run_bot(slot, address)
            await intruder.stop()
            if code != 5 or "Another multiworld" not in text:
                raise SystemExit(f"another multiworld with the same name: {code} {text}")
            with socket.socket() as free:
                free.bind(("127.0.0.1", 0))
                moved = free.getsockname()[1]
            server.command[server.command.index(str(server.port))] = str(moved)
            server.port = moved
            address = f"localhost:{moved}"
            for other in others_play:
                other.address = f"{scheme}://{address}"
            await server.start()
        if name in ("interruptions", "server restarts"):
            bots = [asyncio.create_task(interrupted(game, slot, address, random.Random(rng.random()), "time=120")) for slot in game.mine]
        else:
            bots = [asyncio.create_task(game.run_bot(slot, address, *extra, environment=environment)) for slot in game.mine]
        if name == "one slot twice":
            # Somebody else plays the same world on another computer.
            bots.append(asyncio.create_task(game.run_bot(game.mine[0], address, "pace=5", folder="second")))
        if name == "server restarts":
            for _ in range(2):
                await asyncio.sleep(rng.uniform(0.3, 1.5))
                await server.stop()
                await asyncio.sleep(0.5)
                await server.start()
        results = await asyncio.wait_for(asyncio.gather(*bots), 240)
        for slot, (code, text) in zip(game.mine + game.mine, results):
            have = game.check(slot, code, text)
            note += f"{have['received']} "
        if name == "DeathLink":
            sent = sum((PLACES + 1) // 4 // (1 + i) for i in range(2))
            if others_play and not 0 < others_play[0].deaths <= sent:
                raise SystemExit(f"{others_play[0].deaths} deaths came, up to {sent} were sent")
            note += f"items, {others_play[0].deaths if others_play else '?'} shared deaths "
        await asyncio.wait_for(asyncio.gather(*tasks), 60)
    finally:
        for task in tasks:
            task.cancel()
        await server.stop()
    # The server's own view: everybody has reached the goal.
    saved = pickle.loads(zlib.decompress(game.file.with_suffix(".apsave").read_bytes()))
    status = {slot: int(state) for (_, slot), state in dict(saved["client_game_state"]).items()}
    if any(status.get(slot) != 30 for slot in game.mine):
        raise SystemExit(f"{name}: not everybody's goal arrived: {status}")
    return f"{len(game.mine)} of this game, {len(game.others)} others, items {note.strip()}"


SCENARIOS = ("plain", "interruptions", "server restarts", "password and TLS", "DeathLink", "one slot twice", "release and collect", "refusals", "another multiworld")


async def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("archipelago", type=pathlib.Path)
    parser.add_argument("bot", type=pathlib.Path)
    parser.add_argument("--seeds", type=int, default=1)
    parser.add_argument("--first", type=int, default=0)
    parser.add_argument("--only", choices=SCENARIOS)
    parser.add_argument("--jobs", type=int, default=2)
    arguments = parser.parse_args()
    sys.path.insert(0, str(arguments.archipelago.resolve()))
    os.environ["SKIP_REQUIREMENTS_UPDATE"] = "1"
    few = asyncio.Semaphore(arguments.jobs)

    async def one(name: str, seed: int) -> None:
        async with few:
            folder = pathlib.Path(tempfile.mkdtemp(prefix="multiworld-"))
            print(f"{name}, seed {seed}: {await scenario(name, arguments, folder, seed)}", flush=True)
            shutil.rmtree(folder)

    names = [arguments.only] if arguments.only else list(SCENARIOS)
    await asyncio.gather(*(one(name, seed) for seed in range(arguments.first, arguments.first + arguments.seeds) for name in names))
    print("multiworlds: every item arrived once")


if __name__ == "__main__":
    asyncio.run(main())
