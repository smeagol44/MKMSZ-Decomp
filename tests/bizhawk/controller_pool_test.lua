-- From the repository root, run lua5.4 tests/bizhawk/controller_pool_test.lua
-- Synthetic list links only. No BizHawk installation or game data needed.
local data, messages, frame, onload = {}, {}, 0, nil
local function read(p)
    assert(p >= 0 and p < 0x400000)
    return data[p] or 0
end
mainmemory = {getname = function() return "RDRAM" end, read_u16_be=read, read_u32_be=read}
gameinfo = {getromhash = function() return "EF3DF4E1496260D44C44AB7DD145751141F11C60" end}
console = {log = function(s) messages[#messages + 1] = s end}
gui = {text = function(_, _, s) assert(type(s) == "string") end}
event = {onloadstate = function(f) onload = f end}
emu = {framecount = function() return frame end, frameadvance = coroutine.yield}
local script = coroutine.wrap(assert(loadfile("tools/bizhawk/controller_pool.lua")))
local function run(n, match)
    messages = {}
    for _ = 1, n do frame = frame + 1; script() end
    local log = table.concat(messages, "\n")
    if match then assert(log:find(match, 1, true), log) end
    return log
end

local A, F, HEAD, NEXT = 0x111EAC, 0x111DC8, 0x111FC0, 0x2C0F98
local MODE, COUNT = 0x2ECE18, 0x2C1A86
local function slot(i) return 0xEED80 + 0x720*i end
local function ptr(i) return 0x80000000 + slot(i) end
run(1, "Watching")
data[0x28280], data[0xC11D4] = 0x27BDFFE8, 0x800C1310
for i=0,63 do data[slot(i)] = ptr(i+1) end
data[A], data[F], data[COUNT], data[MODE] = ptr(0), ptr(47), 47, 2
data[slot(46)] = 0
data[NEXT] = 0xDEADBEEF  -- ignored without saved_head
run(3, "A47 F18 D0 S0")
data[HEAD], data[NEXT], data[A], data[F] = ptr(47), ptr(0), ptr(47), ptr(48)
data[slot(47)], data[COUNT], data[MODE] = 0, 48, 0x16
data[slot(0)+8], data[slot(0)+12] = 0x800287B8, ptr(0)+0x600
data[slot(0)+0x610] = 0x800291A8
data[slot(1)+8], data[slot(1)+12] = 0x800287B8, 0x80400000
data[0xC11D4], data[0xC1310], data[0xC1312] = 0x800C1314, 40, 11
assert(run(2) == "")
local result = run(1, "INVENTORY")
assert(result:find("A1 F17 D47 S47") and result:find("q=[40,11]", 1, true))
assert(result:find("return=800291A8") and result:find("return=--------", 1, true))
data[MODE] = 2
run(3, "PLAY + GAP")
data[MODE] = 0x1B
run(3, "PAUSE + GAP")
data[MODE], data[HEAD], data[0xC11D4] = 6, ptr(48), 0x800C1332
assert(run(3, "DETACHED"):find("q=[?]", 1, true))
data[HEAD], data[NEXT] = 0, 0
run(3, "A1 F17 D47 S0")
onload()
assert(run(3, "slots=0,1,2"):find("return=800291A8"))
data[slot(47)] = ptr(0)
data[MODE] = 2
run(3, "A48 F17 D0 S0")
data[slot(64)] = ptr(48)
run(1, "list/cycle")
data[slot(64)] = ptr(64)+4
run(1)
data[slot(64)] = 0
data[HEAD] = 0xFFFFFFFF
run(1, "saved list/cycle")
data[HEAD], data[slot(47)] = 0, ptr(48)
run(1, "list overlap")
data[slot(47)], data[COUNT] = ptr(0), 47
run(1, "count 47 + free 17")
frame, data[COUNT] = 0, 48
run(3, "LINKED")
print("PASS: controller pool, transitions, stale roots, bounds, overlap, rewind and load")
