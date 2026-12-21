"""Run stock voice binding through allocation and the synthesizer's real update queue."""
import argparse
import struct

from engine_contracts import Probe, STACK
from layout import read_rom, require
from traces.audio.trace_wess_pitch import ratio


def check(p, case, kind, bend, priority, stereo, pan, scale):
    track, voice, patch, wave = 0x80300100, 0x80300200, 0x80300300, 0x80300400
    synth, slots, unit, head = 0x80300500, 0x80300600, 0x80300700, 0x80300800
    slot, filt = slots + 2 * 28, unit + 0x8C
    p.fill(0x80300000, 0x1000, 0)
    p.fill(0x800BCCFC, 32, 0xCD)
    p.put(0x800BCA70, 0x80300000)
    p.put(0x800BCA88, 0x80300040)
    p.put(0x800BCA78, track - 80)
    p.put(0x800BA460, slots)
    p.put(0x800A8210, synth)
    p.put(0x800A81EC, 115, 1)
    p.put(0x800A81F0, 127, 1)
    p.put(0x800A81F4, stereo, 1)
    p.put(0x800A8200, 0x3F800000)
    p.put(synth + 28, 160)
    p.put(synth + 68, 32000)
    p.put(unit + 12, filt)
    p.put(filt + 8, 0x8009151C)
    if case == "replace":
        p.put(synth + 12, unit)
        p.put(unit + 4, synth + 12)
        p.put(unit + 8, slots)
        p.put(slots + 8, unit)
        p.put(head, head + 28)
        p.put(head + 28, head + 56)
    elif case != "no unit":
        p.put(synth + 4, unit)
        p.put(unit + 4, synth + 4)
    if case != "no update":
        p.put(synth + 44, head)

    p.put(track + 1, 1, 1)
    p.put(track + 3, kind, 1)
    p.put(track + 6, bend & 65535, 2)
    p.put(track + 12, 13, 1)
    p.put(track + 13, scale, 1)
    p.put(track + 14, 85, 1)
    p.put(voice + 2, 2, 1)
    p.put(patch, priority, 1)
    p.put(patch + 1, scale, 1)
    p.put(patch + 2, pan & 255, 1)
    p.put(patch + 4, 0x3C11, 2)
    p.put(patch + 8, 0x0C02, 2)
    p.put(patch + 12, 25, 2)
    p.put(patch + 18, scale, 1)
    p.put(wave + 20, (-1200) & 0xFFFFFFFF)
    p.put(STACK + 16, 64)
    p.put(STACK + 20, scale)
    p.run(0x80087614, args=(voice, track, patch, wave))

    require(p.get(track + 17, 1) == p.get(0x80300006, 1) == 1, "sequence counts")
    require(p.get(slot + 22, 2) == min(priority, 127) and not p.get(slot + 24), "config")
    require(p.get(0x800BCD11, 3) == 0xCDCDCD, "configuration padding")
    if case == "no unit":
        require(not p.get(slot + 8) and p.get(synth + 44) == head, "empty voice pool")
        return
    require(p.get(slot + 8) == unit and p.get(unit + 8) == slot, "binding")
    if case == "no update":
        require(not p.get(filt + 60) and not p.get(filt + 64), "empty update pool")
        return
    require(p.get(filt + 60) == head and not p.get(synth + 44), "update head")
    if case == "replace":
        require(not p.get(slots + 8), "previous binding")
        for i, event in enumerate((11, 15)):
            node = head + i * 28
            require(p.get(node + 8, 2) == event and p.get(node) == node + 28, "replacement")
    delay = 512 if case == "replace" else 0
    last = head + (56 if delay else 0)
    require(p.get(filt + 64) == last and not p.get(last), "update tail")
    require(p.get(last + 4) == 160 + delay and p.get(last + 8) == 13 << 16, "type 13")
    cents = -1200 + int(bend * (2 if bend > 0 else 12) * 0.0122) + 400 - 17
    volume = (scale**3 * (127 if kind else 115) >> 13) * scale >> 7
    balance = min(127, max(0, 85 + pan - 64)) if stereo else 64
    require(p.get(last + 12) == ratio(cents, 1.0), "pitch")
    require(p.get(0x800BCD00) == volume and p.get(last + 16, 2) == volume & 65535, "level")
    require(p.get(last + 18, 2) == balance * 256 + 13, "pan and track byte")
    require(p.get(last + 20) == 800 and p.get(last + 24) == wave, "timing and waveform")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom")
    probe = Probe(read_rom(parser.parse_args().rom))
    for word in (0x800B3D50, 0x800B3D58):
        require(probe.get(word, 8) == int.from_bytes(struct.pack(">d", 0.0122), "big"),
                "start pitch scale")
    for case in ("free", "replace", "no unit", "no update"):
        for args in ((0, -32768, 64, 1, -127, 96), (1, 0, 127, 0, 127, 127),
                     (2, 32767, 128, 1, 127, 255), (0, -200, 255, 1, 10, 0)):
            check(probe, case, *args)
    print("16 stock voice starts through real allocation and dispatch passed")
