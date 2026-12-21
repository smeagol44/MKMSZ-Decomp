-- From the repository root, run lua5.4 tests/bizhawk/cadence_test.lua
-- Synthetic memory only. No BizHawk installation or game data needed.
local function run(platform, words)
    local out, messages, frame = {}, {}, 10
    local function read(p)
        assert(p >= 0 and p < 0x400000)
        return words[p] or 0
    end
    local names = {"read_u32", "read_u16", "read_s16", "read_s32"}
    mainmemory = {getname = function() return platform == "N64" and "RDRAM" or "MainRAM" end}
    for _, name in ipairs(names) do
        -- Only the platform's own byte order exists, so a wrong choice fails here.
        mainmemory[name .. (platform == "N64" and "_be" or "_le")] = read
    end
    gameinfo = {getromhash = function() return "0123" end}
    console = {log = function(s) messages[#messages + 1] = s end}
    emu = {framecount = function() return frame end, getsystemid = function() return platform end,
           frameadvance = coroutine.yield}
    local real = io.open
    io.open = function(name) out.name = name
        return {write = function(_, ...) for _, s in ipairs({...}) do out[#out + 1] = s end end,
                close = function() out.closed = true end} end
    local script = coroutine.wrap(assert(loadfile("tools/bizhawk/cadence.lua")))
    return {out = out, messages = messages, step = function(n, hook)
        for _ = 1, n do if hook then hook(frame) end; script(); frame = frame + 1 end
    end, back = function() frame = frame - 5; script() end, restore = function() io.open = real end}
end

local cases = {
    N64 = {code = {0x28610, 0x27BDFFE8, 0x28614, 0x3C028011}, player = 0x2E73DC, control = 0x2C1AC0,
           extra = 0x2ECD44, stage = 0x9A910, ctrl = 0x600},
    PS1 = {code = {0x387A8, 0x27BDFFE0, 0x387AC, 0x3C02800D}, player = 0xD7E04, control = 0xD7F88,
           extra = 0xD82CE, stage = 0xD76A8, ctrl = 0x300},
}
for platform, c in pairs(cases) do
    local words = {}
    local t = run(platform, words)
    t.step(3)
    assert(#t.out == 9 and t.out[9] == "\n", "nothing is logged before the program loads")
    words[c.code[1]], words[c.code[3]] = c.code[2], c.code[4]
    words[c.extra], words[c.stage] = 1, 8
    t.step(1)
    assert(t.out[10] == "13,1,0,0,8,0,0,0,0,0,0,0,0,0,-1,0,0", t.out[10])
    words[c.player], words[c.control] = 0x80100000, 0x80101000
    words[0x100000 + 0x2C], words[0x100000 + 0x14] = -512, 0x30000
    words[0x100000 + 0x98] = 0x80140000
    words[0x101000 + c.ctrl + 0xAA], words[0x101000 + c.ctrl + 0xE4] = 0x303, 0x80140468
    t.step(1)
    assert(t.out[12] == "14,1,0,0,8,0,0,0,0,-512,0,0,196608,0,771,0,1128", t.out[12])
    words[c.player] = 0xDEADBEEF
    t.step(1)
    assert(t.out[14]:find(",%-1,") == nil and t.out[14]:find(",0,0,0,0,0,771,"), t.out[14])
    t.back()
    assert(t.out.closed and t.messages[#t.messages - 1]:find("backwards"))
    t.restore()
end
print("cadence logger: ok")
