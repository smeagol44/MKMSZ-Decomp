-- Absolute Zero | MKMSZ N64 USA Rev 0 and PS1 SLUS-00476 | BizHawk Lua Console
-- Read-only cadence log, one CSV line per emulated frame. See docs/campaigns/prism/prism2-runtime.md.
-- Never writes memory, presses buttons, loads states or changes speed.
local FRAMES = 6000        -- lines to record, then stop
local OUTPUT = "cadence"   -- file name stem, created beside EmuHawk

local LAYOUT = {
    N64 = {
        code = {[0x28610] = 0x27BDFFE8, [0x28614] = 0x3C028011}, ctrl = 0x600,
        extra = 0x2ECD44, mode = 0x2ECE2C, state = 0x2ECE18, stage = 0x9A910,
        demo = 0x9AFF6, demo_index = 0x9AFF8, draw = 0x9A9D0, clock = 0x2C0CE8,
        player = 0x2E73DC, control = 0x2C1AC0, random = 0x2E823A,
    },
    PS1 = {
        code = {[0x387A8] = 0x27BDFFE0, [0x387AC] = 0x3C02800D}, ctrl = 0x300,
        extra = 0xD82CE, mode = 0xD804A, state = 0xD7EEA, stage = 0xD76A8,
        demo = 0xD77F2, demo_index = 0xD77F4, draw = 0xD76D4, clock = 0xD8284,
        player = 0xD7E04, control = 0xD7F88, random = 0xD80DC,
    },
}
local HEADER = "frame,extra,mode,state,stage,demo,demo_index,draw,clock,x,y,z,vx,vy,action,random,stream"

local fmt = string.format
local platform = mainmemory.getname() == "RDRAM" and "N64" or "PS1"
local map = LAYOUT[platform]
local u32, u16, s16, s32
if platform == "N64" then
    u32, u16 = mainmemory.read_u32_be, mainmemory.read_u16_be
    s16, s32 = mainmemory.read_s16_be, mainmemory.read_s32_be
else
    u32, u16 = mainmemory.read_u32_le, mainmemory.read_u16_le
    s16, s32 = mainmemory.read_s16_le, mainmemory.read_s32_le
end

-- The dispatcher must be the stock one. These words appear once the program has loaded.
local function loaded()
    for address, word in pairs(map.code) do
        if u32(address) ~= word then return false end
    end
    return true
end

local function pointer(address)
    local p = u32(address)
    if p >= 0x80000400 and p < 0x80200000 or platform == "N64" and p >= 0x80200000 and p < 0x80400000 then
        return p - 0x80000000
    end
end

local function line(frame)
    local a, c = pointer(map.player), pointer(map.control)
    local function actor(offset) return a and s32(a + offset) or 0 end
    return fmt("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", frame,
        s16(map.extra), s16(map.mode), s16(map.state), s32(map.stage), s16(map.demo),
        u32(map.demo_index), s32(map.draw), u32(map.clock),
        actor(0x2C), actor(0x30), actor(0x34), actor(0x14), actor(0x18),
        c and s16(c + map.ctrl + 0xAA) or -1, u16(map.random),
        a and c and s32(c + map.ctrl + 0xE4) - s32(a + 0x98) or 0)
end

local name = fmt("%s-%s-%d.csv", OUTPUT, platform, emu.framecount())
local file = assert(io.open(name, "w"))
file:write("# ", platform, " ", emu.getsystemid(), " ", gameinfo.getromhash(), "\n", HEADER, "\n")
console.log(fmt("[cadence] %s: recording %d frames to %s", platform, FRAMES, name))
local written, last = 0, nil
while written < FRAMES do
    local frame = emu.framecount()
    if last and frame <= last then
        console.log("[cadence] stopped: time went backwards (state load or rewind)")
        break
    end
    if last and frame ~= last + 1 then console.log(fmt("[cadence] gap before frame %d", frame)) end
    if loaded() then
        file:write(line(frame), "\n")
        written = written + 1
    end
    last = frame
    emu.frameadvance()
end
file:close()
console.log(fmt("[cadence] closed %s after %d lines", name, written))
