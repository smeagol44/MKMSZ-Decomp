"""Where the game's library differs from the published libultra 2.0I sources.

The game was linked with a GCC build of libultra that is slightly older than
the revision ultralib reconstructs. Each entry below is one observed
difference, applied in memory to a local checkout before it is compiled. The
checkout is never changed and no SDK source is kept in this repository.

An edit is (pattern, replacement). Patterns are regular expressions that span
lines and have to match, so another ultralib revision fails instead of being
patched silently. `sdk_library.py --ablate` removes one entry at a time and
shows that the target needs each of them.
"""
import re

from layout import require


def clear(ram, value="0"):
    """All 16 words of the PIF buffer, status word included."""
    return f"for (i = 0; i < ARRLEN({ram}.ramarray) + 1; i++) {ram}.ramarray[i] = {value};"


CONT, PFS = "__osContPifRam", "__osPfsPifRam"
STATUS = r"    __osPfsPifRam\.pifstatus = CONT_CMD_EXE;"

# unit: (what the older revision does, edits)
REVISION = {
    "audio/env": ("assertions one line further down", [
        (r"#line 103\b", "#line 104"), (r"#line 350\b", "#line 351")]),
    "audio/reverb": ("assertion one line further down", [(r"#line 74\b", "#line 75")]),
    "audio/save": ("assertion one line further down", [(r"#line 33\b", "#line 34")]),
    "gu/mtxutil": ("divides by 65536 instead of multiplying by its inverse", [
        (r"(?=\nvoid guMtxL2F\()",
         "\n#undef FIX32TOF\n#define FIX32TOF(x) ((float)(x) / 65536.0f)")]),
    "io/aisetnextbuf": ("tests for a buffer end at 0x2000 modulo 0x4000", [
        (r"& 0x1fff\) == 0\)", "& 0x3fff) == 0x2000)")]),
    "io/contreaddata": ("fills the whole buffer before the read and clears the status word", [
        (r"(s32 ret = 0;\n)", r"\1    int i;\n"),
        (r"(?=    ret = __osSiRawStartDma\(OS_READ)",
         f"    {clear(CONT, '0xff')}\n    {CONT}.pifstatus = 0;\n"),
        (r"(i < ARRLEN\(__osContPifRam\.ramarray\))(?=; i\+\+\) \{)", r"\1 + 1")]),
    "io/controller": ("waits half a second of the measured clock, clears the status word too", [
        (r"OS_USEC_TO_CYCLES\(500000\)", "osClockRate / 2"),
        (r"(i < ARRLEN\(__osContPifRam\.ramarray\))", r"\1 + 1")]),
    "io/contramread": ("clears the buffer before packing a command", [
        (r"(void __osPackRamReadData\(int channel, u16 address\) \{.*?)(?=" + STATUS + ")",
         rf"\1    {clear(PFS)}\n")]),
    "io/contramwrite": ("clears the buffer before packing a command", [
        (r"(void __osPackRamWriteData\(int channel, u16 address, u8 \*buffer\) \{.*?)(?=" + STATUS + ")",
         rf"\1    {clear(PFS)}\n")]),
    "io/pfsisplug": ("clears the buffer before packing a command", [
        (STATUS, f"    {clear(PFS)}\n    {PFS}.pifstatus = CONT_CMD_EXE;\n    ptr = (u8*)&{PFS};")]),
    "io/cartrominit": ("leaves the speed field alone", [(r"(PI_DOMAIN1;\n)    CartRomHandle\.speed = 0;", r"\1")]),
    "io/leodiskinit": ("leaves the speed field alone", [(r"    LeoDiskHandle\.speed = 0;\n", "")]),
    "io/epirawread": ("does not switch device timing, assertion two lines higher", [
        (r"EPI_SYNC\(pihandle, stat, domain\)", "WAIT_ON_IOBUSY(stat)"), (r"#line 28\b", "#line 26")]),
    "io/epirawwrite": ("does not switch device timing", [
        (r"EPI_SYNC\(pihandle, stat, domain\)", "WAIT_ON_IOBUSY(stat)")]),
    "io/pfsinitpak": ("checks the ID block without reading it first", [
        (r"    ERRCK\(__osContRamRead\([^;]*PFS_ID_0AREA, temp\)\);\n", "")]),
    "io/pfsdeletefile": ("no bank test after the chain ends", [
        (r"(    if \(next_page\.ipage >= pfs->inode_start_page) && next_page\.inode_t\.bank == bank\) \{",
         r"\1) {")]),
    "io/pfsreadwritefile": ("accepts a directory entry with a zero company or game code", [
        (r"    if \(dir\.company_code == 0 \|\| dir\.game_code == 0\) \{.*?\}\n", "")]),
    "io/pfsgetstatus": ("queries all four ports and picks one", [
        (r"    OSContStatus data;", "    u8 pattern;\n    OSContStatus data[MAXCONTROLLERS];"),
        (r"(#else\n)    __osPfsRequestOneChannel\(channel\);", r"\1    __osPfsRequestData(CONT_CMD_REQUEST_STATUS);"),
        (r"    __osPfsGetOneChannelData\(channel, &data\);", "    __osPfsGetInitData(&pattern, data);"),
        (r"\(data\.", "(data[channel]."),
        (r"(return ret;\n\}\n).*", r"\1")]),
    "io/motor": ("no initialized flags, one detection write, fixed reply checksums", [
        (r"u32 __osMotorinitialized\[.*?;\n", ""),
        (r"    if \(!__osMotorinitialized\[pfs->channel\]\) \{.*?\}\n", ""),
        (r"__osContDataCrc\(\(u8\*\)&_motorstopbuf\) !=", "0 !="),
        (r"__osContDataCrc\(\(u8\*\)&_motorstartbuf\) !=", "0xEB !="),
        (r"temp\[i\] = 254;.*?(?=temp\[i\] = 128;)", ""),
        (r"if \(!__osMotorinitialized\[channel\]\)", ""),
        (r"        __osMotorinitialized\[channel\] = 1;\n", "")]),
    "os/exceptasm": ("SP interrupt path leaves signal 3 set", [
        (r"\(SP_CLR_INTR \| SP_CLR_SIG3\)", "(SP_CLR_INTR)")]),
}


def revise(unit, text, skip=()):
    """The unit as the game's revision has it. skip holds (unit, edit index) pairs."""
    for i, (pattern, replacement) in enumerate(REVISION.get(unit, ("", ()))[1]):
        if (unit, i) in skip:
            continue
        text, count = re.subn(pattern, replacement, text, flags=re.S)
        require(count, f"{unit}: edit {i} found nothing, review the ultralib revision")
    return text
