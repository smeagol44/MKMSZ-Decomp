"""Play the stock title, option, password, save, load and note screens with pad tapes.

Every screen runs as original code on original text and tables. The lab
supplies pad words and a model of a sixteen-note accessory, and records what
each frame draws. See frontend_lab.py for the replaced services.

    tools/run_trace.py frontend_menus ROM
"""
import argparse

from unicorn.mips_const import UC_MIPS_REG_A0, UC_MIPS_REG_V0

from layout import read_rom, require
from traces.combat.fight_lab import CLONE, RETURN
from traces.inventory.frontend_lab import (A, B, DOWN, LEFT, RIGHT, SAVE, SAVE_SIZE, START, UP, FrontEnd, Pak, press)

LEGAL, TITLE, OPTIONS, STAGE_SAVE = 0x80079510, 0x80078C40, 0x800762C4, 0x800798A8
CONFIG, SOUND, SETTINGS, PASSWORD = 0x8007739C, 0x80076D74, 0x800766BC, 0x8007550C
LOAD, STATUS, NOTES, NEW_RUN, STAGE_LOADER = 0x8007816C, 0x8007AD84, 0x8007BC44, 0x8000D260, 0x80016080
STAGE, EXPERIENCE, LIVES, CONTINUES, DIFFICULTY = 0x8009A910, 0x8011200C, 0x8010BCFC, 0x801AE45C, 0x800A5FA8
START_LIVES, START_CONTINUES, SFX, MUSIC, STEREO = 0x800A5FAA, 0x800A5FAC, 0x800A5FA4, 0x800A5FA6, 0x800A5FAE
DEMO, BUTTONS, CODE = 0x8009AFF6, 0x801114C8, 0x800AE940
C_LEFT, C_RIGHT = 0x10, 0x40
SAVE_TAPE = press(A, A, gap=20, lead=5)
MESSAGE = 150                                                  # frames of every timed message
GAME, COMPANY = 0x4E4D5945, 0x3544
ACTIONS = ["LOW PUNCH", "LOW KICK", "HIGH KICK", "HIGH PUNCH", "ACTION", "TURN", "BLOCK", "RUN"]
PASSWORDS = {"THWMSB": (1, 50), "ZVRKDM": (2, 260), "CNSZDG": (3, 150), "RGTKCS": (4, 700), "JYPPHD": (5, 500),
             "QFTLWN": (8, 800), "XJKNZT": (9, 2750), "ZCHRRY": (9, 20000)}
GATED = "RGTKCS", "QFTLWN", "XJKNZT", "ZCHRRY"


def lab(rom, **pak):
    front = FrontEnd(rom, Pak(**pak))
    front.call(0x800145D8)                                     # input_setup_buttons
    front.menu = front.call(CLONE, 0x100, RETURN)
    return front


def spans(front):
    """The screens in order, each with the number of frames it stayed."""
    out = []
    for i in range(len(front.frames)):
        words = front.texts(i)
        if out and out[-1][0] == words:
            out[-1][1] += 1
        else:
            out.append([words, 1])
    return out


def has(front, *words, index=-1):
    texts = front.texts(index)
    for word in words:
        require(word in texts, f"{word!r} is missing from {texts}")


def boot(front):
    require(front.play(LEGAL, limit=1000) == ("restart", TITLE), "the logo sequence must hand over to the title")
    legal, *_ = spans(front)
    # The text enters on the second dispatch of each page and leaves with its fade.
    texts = [span for span in spans(front) if span[0]]
    require(len(texts) == 1 and len(texts[0][0]) == 13 and "LICENSED BY NINTENDO" in texts[0][0], "one legal page")
    images = {}
    for index, frame in enumerate(front.frames):
        for item in frame:
            if item[0] == "image":
                images.setdefault(item[1], []).append(index)
    require(sorted(images) == [0x3B2, 0x3B3, 0x3B4, 0x3B5], "two logo pages of two images")
    require(max(images[0x3B4]) < min(images[0x3B2]), "logo order")
    held = lab(front.rom, notes=[(0x800, GAME, COMPANY, b"\x26", b"")])
    held.play(LEGAL, tape=lambda i: START, limit=400)
    require(any("GAME NOTES" in held.texts(i) for i in range(len(held.frames))), "START opens the note manager")
    front.on(0x8000196C, lambda: front.leave(0))
    require(front.play(LEGAL, limit=600) == "limit", "without a controller the message never ends")
    has(front, "THERE IS NO CONTROLLER", "SOCKET 1")
    front.on(0x8000196C, lambda: front.leave(1))
    print("  Boot: one 13-line legal page, two logos, then the title. START opens the note manager.")


def title(front):
    seen = []
    for _ in range(3):
        require(front.play(TITLE, limit=1500) == "exit", "an idle title must leave")
        require(STAGE_LOADER in [p for _, p in front.clones] and front.get(DEMO, 2) == 0xFFFF, "demo playback")
        seen.append((len(front.frames), front.get(STAGE)))
        front.put(DEMO, 0, 2)
    require([n for n, _ in seen] == [901] * 3 and [s for _, s in seen] in ([1, 8, 1], [8, 1, 8]), f"attract {seen}")
    front.play(TITLE, limit=3)
    has(front, "START", "OPTIONS")
    require(front.play(TITLE, tape=press(A, A, gap=4), limit=60) == "exit", "START twice must leave")
    has(front, "THE RUMBLE PAK", "CONTROLLER 1", index=3)
    require([p for _, p in front.clones][-1] == NEW_RUN, "START begins a run")
    front.play(TITLE, tape=press(DOWN, A), limit=8)
    has(front, "CONTROLLER CONFIGURATION", "PASSWORD", "GAME SETTINGS")
    print("  Title: 900 idle frames start a demo of stage 1 or 8 in turn. START runs 8000D260.")


def options(front):
    heads = ["CONTROLLER CONFIG", "SOUND CONFIGURATION", "SAVED GAMES", "PASSWORD", "GAME SETTINGS"]
    for index, head in enumerate(heads):
        front.play(OPTIONS, front.menu, tape=press(*[DOWN] * index, A), limit=2 * index + 8)
        has(front, head)
    require(front.play(OPTIONS, front.menu, tape=press(*[DOWN] * 5, A), limit=40) == "return", "EXIT returns")

    front.play(CONFIG, front.menu, limit=3)
    require([t for t in front.texts() if t in ACTIONS] == ACTIONS, "eight stock assignments")
    before = [front.get(BUTTONS + 2 * i, 2) for i in range(8)]
    front.call(0x80077850, 0x807B0000)
    rows = [front.get(0x807B0000 + 2 * i, 2) for i in range(8)]
    require(sorted(rows) == list(range(8)), f"eight buttons hold eight different actions: {rows}")
    front.put(0x807B0000, rows[1], 2)
    front.call(0x80077958, 0x807B0000, 0)
    after = [front.get(BUTTONS + 2 * i, 2) for i in range(8)]
    changed = [i for i in range(8) if before[i] != after[i]]
    require(len(changed) == 1, "one physical button changes")
    front.call(0x80077850, 0x807B0000)
    require(front.get(0x807B0000, 2) == rows[1], "the row reads back what was written")
    front.play(CONFIG, front.menu, limit=3)
    names = [t for t in front.texts() if t in ACTIONS]
    require(len(set(names)) == 7, "one action may sit on two buttons while another has none")
    front.put(0x807B0000, rows[0], 2)
    front.call(0x80077958, 0x807B0000, 0)

    front.put(SFX, 98, 2)
    front.play(SOUND, front.menu, tape=[0, A] + [RIGHT] * 4 + [0, B], limit=20)
    require(front.get(SFX, 2) == 99, "effects volume stops at 99")
    front.play(SOUND, front.menu, tape=press(DOWN, DOWN, A, RIGHT), limit=12)
    has(front, "EFFECTS VOLUME", "MUSIC VOLUME", "SOUND MODE")
    require("MONO" in front.texts() or "STEREO" in front.texts(), "the sound mode")
    front.play(SOUND, front.menu, tape=press(DOWN, DOWN, A, RIGHT), limit=12)

    front.put(DIFFICULTY, 1, 2)
    front.put(START_LIVES, 12, 2)
    front.put(START_CONTINUES, 8, 2)
    require(front.play(SETTINGS, front.menu, tape=press(A, RIGHT, B), limit=20) == "return", "B leaves")
    require([front.get(a, 2) for a in (DIFFICULTY, START_LIVES, START_CONTINUES)] == [2, 6, 4], "the medium caps")
    front.play(SETTINGS, front.menu, limit=3)
    require((front.get(LIVES), front.get(CONTINUES, 2)) == (5, 4), f"run counters {front.get(LIVES)} {front.get(CONTINUES):X}")
    has(front, "MEDIUM", "6", "4")
    print("  Options: five pages. Medium or harder caps the start at 6 lives and 4 continues.")


def enter(code, current):
    """Pad words that turn `current` into `code` through the letter wheel, then confirm."""
    letters = [c for c in "BCDFGHJKLMNPQRSTVWXYZ"]
    out = []
    for i, (want, have) in enumerate(zip(code, current)):
        steps = (letters.index(want) - letters.index(have)) % len(letters)
        out += [C_RIGHT] * steps if steps <= len(letters) // 2 else [C_LEFT] * (len(letters) - steps)
        out += [RIGHT] if i < 5 else []
    return press(*out, DOWN, A, A, gap=1)


def passwords(rom):
    front = lab(rom)
    letters = "BCDFGHJKLMNPQRSTVWXYZ"
    text = 0x807B0000
    for step in (1, -1):
        for i, letter in enumerate(letters):
            front.write(text, letter.encode() + b"\0")
            got = chr(front.call(0x80075488, text, 0, step & 0xFFFFFFFF) & 0xFF)
            require(got == letters[(i + step) % len(letters)], f"{letter} {step} gave {got}")
    template = front.read(CODE, 6).decode()

    def play(code, difficulty=2):
        front.write(CODE, template.encode())
        front.put(DIFFICULTY, difficulty, 2)
        front.put(STAGE, 0)
        front.put(EXPERIENCE, 0)
        return front.play(PASSWORD, front.menu, tape=enter(code, template), limit=1000)

    for code, (stage, experience) in PASSWORDS.items():
        require(play(code) == "exit" and [p for _, p in front.clones] == [NEW_RUN], f"{code} starts a run")
        require((front.get(STAGE), front.get(EXPERIENCE)) == (stage, experience), f"{code} state")
        play(code, 1)
        denied = any("YOUR PATH IS DENIED" in " ".join(front.texts(i)) or front.get(STAGE) in (0, 0xFFFFFFFF)
                     for i in range(len(front.frames)))
        require((NEW_RUN not in [p for _, p in front.clones]) == (code in GATED) and denied == (code in GATED),
                f"{code} on an easy setting")
    require(play("BCDFGH") == "return" and front.get(STAGE) == 0xFFFFFFFF, "an unknown code only returns")
    require(play("GTTBHR") == "return" and front.get(START_LIVES, 2) == 1000, "GTTBHR")
    front.put(START_LIVES, 3, 2)
    require(play("TDFCLT") == "return" and front.get(0x8009F740) == 1, "TDFCLT")
    front.put(0x8009F740, 0)
    require(play("NXCVSZ") == "return", "NXCVSZ")
    front.call(0x8007AD4C)                                     # stock_default_inventory_loader
    require([front.get(0x800A600C + 4 * i) for i in range(10)] == [5] * 10, "NXCVSZ fills the default inventory with item 5")
    calls = []
    front.on(0x8000E000, lambda: (calls.append(front.reg(UC_MIPS_REG_A0)), front.leave()))
    require(play("CRVDTS") == "return" and calls == [2], "CRVDTS shows the credits")
    print("  Passwords: eight stages, four of them refused below medium, and four other effects.")


def continues(rom):
    """Lives, continues and the two refusals at the end of a run. Fades are answered as finished."""
    def lose(lives, count, tape=(), stage=3, selector=0, difficulty=2, experience=0):
        front = lab(rom)
        front.on(0x80028510, front.leave)                      # controller_find_masked
        front.put(LIVES, lives)
        front.put(CONTINUES, count, 2)
        front.put(STAGE, stage)
        front.put(0x802C18F8, selector, 2)
        front.put(0x802E7DC8, difficulty, 2)
        front.put(EXPERIENCE, experience)
        front.put(START_LIVES, 3, 2)
        reason = front.play(0x80035578, tape=tape, limit=2000)
        return front, reason, [front.get(LIVES), front.get(CONTINUES, 2), front.clones[-1][1]]

    front, reason, after = lose(2, 1)
    require(after == [1, 1, STAGE_LOADER] and not any(front.texts(i) for i in range(2)), "a life is taken")
    front, reason, after = lose(0, 2)
    digits = [span[0][1] for span in spans(front) if len(span[0]) > 1]
    require(digits == list("9876543210") and after == [2, 1, STAGE_LOADER], "the time limit keeps the marked YES")
    front, reason, after = lose(0, 2, [0] * 5 + [DOWN] + [0] * 40 + [A])
    require(after == [0, 2, 0x800144E8] and "GAME OVER" in spans(front)[-2][0], "NO ends the run")
    for arguments, word in ((dict(stage=4, difficulty=1), "HARDER DIFFICULTY"),
                            (dict(stage=9, selector=8, experience=5099), "OF EXPERIENCE")):
        front, reason, after = lose(0, 0, **arguments)
        require(word in spans(front)[0][0] and spans(front)[0][1] == 300 and after[2] == 0x800144E8, word)
    for arguments in (dict(stage=4, difficulty=2), dict(stage=9, selector=8, experience=5100)):
        require(spans(lose(0, 0, **arguments)[0])[0] == [["GAME OVER"], 150], "no refusal")
    front = lab(rom)
    shown = {}
    for stage in (1, 2, 3, 4, 5, 8, 9):
        front.put(STAGE, -stage & 0xFFFFFFFF)
        front.play(0x8007AA44, front.menu, tape=press(A, lead=9), limit=50)
        shown[front.texts(0)[1]] = stage
    require(shown == {code: stage for code, (stage, _) in PASSWORDS.items() if code != "ZCHRRY"}, f"codes {shown}")
    print("  Continues: a ten-count that defaults to YES, two refusal texts and the password of the next stage.")


def saves(rom):
    front = lab(rom)
    front.put(STAGE, 3)
    front.put(EXPERIENCE, 1234)
    front.put(LIVES, 7)
    require(front.play(STAGE_SAVE, tape=SAVE_TAPE, limit=900) == "return", "the first save")
    require([n for _, n in spans(front)[2:4]] == [3, 3], "two three-frame messages")
    require("EARTH00" in spans(front)[4][0], "the label of the first Earth save")
    first = front.pak.image
    declined = lab(rom)
    declined.put(STAGE, 3)
    require(declined.play(STAGE_SAVE, tape=[0] * 5 + press(DOWN, A, gap=4) + [0] * 9 + [A], limit=99) == "return"
            and "CNSZDG" in declined.texts() and declined.pak.image is None, "NO shows the password instead")
    words = [int.from_bytes(first[i:i + 4], "big") for i in range(0, SAVE_SIZE, 4)]
    require(words[0] == 1 and words[1:15] == [0] + [1] * 13, "one save used, thirteen free slots")
    require(words[15:22] == [0, 1, 0, 0, 0, 0, 0], "one label counter for each stage")
    record = words[23:54]
    require((record[1], record[3], record[29]) == (3, 1234, 7), "stage, experience and lives in the first record")
    front.play(STAGE_SAVE, tape=SAVE_TAPE, limit=900)
    require("EARTH01" in spans(front)[4][0], "the second label")

    other = lab(rom)
    other.pak = front.pak
    other.put(LIVES, 0)
    require(other.play(LOAD, other.menu, tape=press(A, A, gap=8, lead=5), limit=60) == "exit", "a load leaves the menu")
    require([p for _, p in other.clones] == [STAGE_LOADER], "a load starts the stage")
    require((other.get(STAGE), other.get(EXPERIENCE), other.get(LIVES)) == (3, 1234, 7), "the run state returns")
    other.play(LOAD, other.menu, limit=6)
    require([t for t in other.texts() if t.startswith("EARTH")] == ["EARTH01", "EARTH00"], "the newest save is first")

    for _ in range(12):                                        # fill the fourteen slots
        front.play(STAGE_SAVE, tape=SAVE_TAPE, limit=900)
    require(front.call(0x80079F04) == 0xFFFFFFFF, "no free slot")
    front.play(STAGE_SAVE, tape=press(A, lead=5), limit=400)
    has(front, "EXIT")
    front.play(0x80079F3C, front.menu, tape=[0] * 151 + press(A, DOWN, A, UP, A), limit=200)
    require(front.reason == "return" and front.reg(UC_MIPS_REG_V0) == 2, "after a delete the caller saves again")
    require(0 <= front.call(0x80079F04) < 14, "the chosen slot is free")

    damaged = lab(rom)
    damaged.pak.image = bytes([first[0] ^ 1]) + first[1:]
    damaged.play(LOAD, damaged.menu, limit=20)
    has(damaged, "HAS BEEN CORRUPTED")
    missing = lab(rom, status=1)
    missing.play(LOAD, missing.menu, limit=20)
    has(missing, "THERE IS NO CONTROLLER PAK")
    print("  Saves: 14 slots, a label counter for each stage, a checksum, and a load that restores the run.")


def statuses(rom):
    front = lab(rom)
    timed = {1: "THERE IS NO CONTROLLER PAK", 4: "THE DATA RETRIEVED", 6: "CHECK THE CONNECTION OF THE"}
    for status, text in timed.items():
        require(front.play(STATUS, status, front.menu, limit=400) == "return" and front.reg(UC_MIPS_REG_V0) == 0, "timed page")
        require(len(front.frames) == MESSAGE, f"status {status} stays {len(front.frames)} frames")
        has(front, text)
    for status in (0, 7, 11):
        require(front.play(STATUS, status, front.menu, limit=5) == "return" and front.reg(UC_MIPS_REG_V0) == 0
                and not front.frames, "other codes draw nothing")
    prompts = {2: ("CONNECT AGAIN", "REPAIR"), 3: ("CONTROLLER 1 IS FULL", "DELETE OTHER NOTES"),
               5: ("CONTROLLER 1 HAS CHANGED", "NEW CONTROLLER PAK")}
    for status, text in prompts.items():
        require(front.play(STATUS, status, front.menu, limit=400) == "limit", "a prompt waits for a choice")
        has(front, *text)
        require(front.play(STATUS, status, front.menu, tape=press(A), limit=400) == "return", "a choice ends it")
    front.pak.log = []
    front.play(STATUS, 2, front.menu, tape=press(DOWN, A), limit=400)
    require("repair" in front.pak.log, "REPAIR calls osPfsRepairId")
    print("  Statuses: 1, 4 and 6 are timed messages. 2, 3 and 5 are questions.")


def notes(rom):
    mine, other = (0x800, GAME, COMPANY, b"\x1A\x1B", b""), (0x1000, 0x41424344, 0x3031, b"\x26\x27\x28", b"\x1C")
    front = lab(rom, notes=[mine, None, other], free=0x3000)
    front.call(0x80001C00, 0x801AE688, 0x800A6D34, 0x807B0000, 0x807B0100)
    require([front.get(0x807B0000 + 4 * i) for i in (0, 1, 2, 15)] == [0, 5, 0, 5]
            and front.get(0x807B0100) == 0x3000, "sixteen states and the free bytes")
    pick = [front.call(0x8007C128, *a, 0x807B0000) for a in ((0xFFFFFFFF, 1), (0, 1), (2, 1), (2, 0xFFFFFFFF),
                                                             (0, 0xFFFFFFFF))]
    require(pick == [0, 2, 16, 0, 0], f"next occupied note {pick}")
    front.play(NOTES, limit=3)
    has(front, "GAME NOTES", "EXIT", "AB", "MNO.C", "8", "16", "48")
    front.play(NOTES, tape=press(DOWN, A, RIGHT, A), limit=12)
    require(("delete", 2) in front.pak.log and sorted(front.pak.notes) == [0], "the second note is deleted")
    require(front.play(NOTES, tape=press(DOWN, A), limit=12) == "return", "EXIT returns")
    print("  Notes: the manager lists sixteen notes in 256-byte pages and deletes the chosen one.")


def verify(rom):
    front = lab(rom)
    boot(front)
    title(lab(rom))
    options(lab(rom))
    passwords(rom)
    continues(rom)
    saves(rom)
    statuses(rom)
    notes(rom)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("rom")
    verify(read_rom(parser.parse_args().rom))
