-- Absolute Zero | MKMSZ N64 USA Rev 0 | BizHawk Lua Console
-- Read-only, one observation per emulated frame. See docs/campaigns/omega/11/omega11-bizhawk.md.
local SHOW_HUD = true
local LOG_ROSTER = true
local TRACE_FRAMES = false  -- verbose, for short timing experiments only
local TRACE_FIGHT = false   -- XP and actor observations, one line per frame
local STABLE = 3

local fmt = string.format
local hash = "EF3DF4E1496260D44C44AB7DD145751141F11C60"
assert(gameinfo.getromhash():upper() == hash, "Load the unmodified USA Rev 0 .z64 first")
assert(mainmemory.getname() == "RDRAM", "This core needs big-endian N64 RDRAM as main memory")
local u32, u16 = mainmemory.read_u32_be, mainmemory.read_u16_be
local function log(s) console.log("[pool] " .. s) end
local function hud(y, s, color)
    if SHOW_HUD then gui.text(4, y, s, color or 0xFFFFFFFF, 0xC0000000) end
end

local BASE, STEP, SIZE = 0x800EED80, 0x720, 65
local function address(id) return BASE - 0x80000000 + STEP * id end
local function slot(ptr)
    local delta = ptr - BASE
    if delta >= 0 and delta < SIZE * STEP and delta % STEP == 0 then
        return math.floor(delta / STEP)
    end
end

-- Do not follow arbitrary pointers. Saved roots can legitimately run into
-- active or recycled nodes. Detect cycles within each walk independently.
local function walk(ptr, seen)
    local count, path = 0, {}
    while ptr ~= 0 do
        local id = slot(ptr)
        if not id or path[id] then return nil end
        path[id], seen[id] = true, true
        count = count + 1
        ptr = u32(address(id))
    end
    return count
end

local function census()
    local live, free, saved, missing, ids = {}, {}, {}, {}, {}
    local a = walk(u32(0x111EAC), live)
    local f = walk(u32(0x111DC8), free)
    if not a or not f then return nil, "list/cycle" end
    local head = u32(0x111FC0)
    -- Rejoin clears saved_head only. saved_next may now refer to anything.
    if head ~= 0 and (not walk(head, saved) or not walk(u32(0x2C0F98), saved)) then
        return nil, "saved list/cycle"
    end
    local hidden = 0
    for id = 0, SIZE - 1 do
        if live[id] and free[id] then return nil, "list overlap" end
        if not live[id] and not free[id] then
            missing[#missing + 1] = id
            ids[#ids + 1] = tostring(id)
            if saved[id] then hidden = hidden + 1 end
        end
    end
    local count = u16(0x2C1A86)
    if count + f ~= SIZE then return nil, fmt("count %d + free %d", count, f) end
    return {a=a, f=f, count=count, head=head, hidden=hidden, missing=missing, live=live,
            key=table.concat(ids, ",")}
end

-- Only decode a return address for controller_wait's specific stack frame.
local function describe(id)
    local p = address(id)
    local pc, sp = u32(p + 8), u32(p + 12) - 0x80000000
    local caller = "--------"
    if pc == 0x800287B8 and sp % 4 == 0 and sp >= p + 0x18 and sp + 0x14 <= p + 0x628 then
        caller = fmt("%08X", u32(sp + 0x10))
    end
    return fmt("#%02d type=%04X wait=%04X pc=%08X return=%s +6E0=%08X", id,
        u16(p + 0x6D8), u16(p + 0x6DA), pc, caller, u32(p + 0x6E0))
end

-- A controller's +6E0 is also inherited scratch. Decode actor coordinates
-- only for pool-shaped pointers, without asserting that the actor is live.
local function fight(c)
    local fields = {}
    local function signed(n) return n < 0x80000000 and n or n - 0x100000000 end
    for id = 0, SIZE - 1 do
        if c.live[id] then
            local p = address(id)
            local ref = u32(p + 0x6E0)
            local delta = ref - 0x8010BD20
            local class = u16(p + 0x6D8)
            if (p + 0x80000000 == u32(0x2C1AC0) or class == 2 or class == 3)
                and delta >= 0 and delta < 80 * 0x118 and delta % 0x118 == 0 then
                local a = ref - 0x80000000
                fields[#fields + 1] = fmt("#%02d class=%X action=%X +656=%X kind=%X tag=%X x=%d y=%d phase=%d",
                    id, class, u16(p + 0x6AA), u16(p + 0x656), u16(a + 0x78), u16(a + 0x72),
                    signed(u32(a + 0x2C)), signed(u32(a + 0x30)), signed(u32(a + 0x18)))
            end
        end
    end
    return fmt("XP=%d %s", u32(0x11200C), table.concat(fields, " "))
end

local function queue()
    local n = u32(0xC11D4) - 0x800C1310
    if n < 0 or n > 32 or n % 2 ~= 0 then return "?" end
    local ids = {}
    for off = 0, n - 2, 2 do ids[#ids + 1] = tostring(u16(0xC1310 + off)) end
    return table.concat(ids, ",")
end

local last, pending, stable, previousKey, history, warning, previousFrame, previousVI
local function reset()
    last, pending, stable, previousKey, history, warning = nil, nil, 0, nil, {}, nil
    previousFrame, previousVI = nil, nil
end
reset()
event.onloadstate(function()
    reset()
    log("State loaded, starting a new observation")
end, "Absolute Zero pool")

local function observe()
    local frame, vi = emu.framecount(), u32(0x2E7DC0)
    if previousFrame and (frame < previousFrame or vi < previousVI) then reset() end
    previousFrame, previousVI = frame, vi
    if u32(0x28280) ~= 0x27BDFFE8 then
        hud(4, "Waiting for resident code")
        return
    end
    local c, reason = census()
    if not c then
        if warning ~= reason then log(fmt("f=%d incomplete sample (%s)", frame, reason)) end
        warning, pending, stable = reason, nil, 0
        hud(4, "Pool sampling: " .. reason, 0xFFFFCC66)
        return
    end
    warning = nil
    local mode, sched = u16(0x2ECE18), u16(0x2ECE2C)
    local stage, sel = u32(0x9A910), u16(0x2C18F8)
    if stage == 0xFFFFFFFF then stage = -1 end
    local status, color = "LINKED", 0xFF9FE6BB
    if #c.missing > 0 then
        status, color = "DETACHED", 0xFFFF9B72
        if mode == 0x16 and c.hidden == #c.missing then
            status, color = "INVENTORY", 0xFF9BD8FF
        elseif mode == 2 then status = "PLAY + GAP"
        elseif mode == 0x1B then status = "PAUSE + GAP" end
    end
    local key = table.concat({stage, sel, mode, sched, status, c.hidden, c.key}, "/")
    if key ~= pending then pending, stable = key, 0 end
    stable = stable + 1
    local pendingIDs = queue()
    local line = fmt("f=%d tick=%d stage=%d.%d mode=%02X/%d extra=%d raw=%04X map=%04X pad=%04X q=[%s]",
        frame, vi, stage, sel, mode, sched, u16(0x2ECD44), u16(0x2C1950),
        u32(0x9A5A0), u16(0xBF2EE), pendingIDs)
    if #pendingIDs > 11 then pendingIDs = pendingIDs:sub(1, 10) .. "+" end
    local counts = fmt("A%d F%d D%d S%d", c.a, c.f, #c.missing, c.hidden)
    hud(4, counts .. " " .. (stable < STABLE and "..." or status), color)
    hud(21, fmt("%d.%d %02X/%d pad %04X q[%s]", stage, sel, mode, sched, u16(0xBF2EE), pendingIDs))
    if TRACE_FRAMES then log(line .. " " .. counts) end
    if TRACE_FIGHT then log(fmt("f=%d %s %s", frame, counts, fight(c))) end
    if stable == STABLE and key ~= last then
        local change = c.key ~= previousKey
        if not TRACE_FRAMES and #c.missing > 0 then
            for _, row in ipairs(history) do log(row) end
        end
        log(fmt("%s %s %s count=%d saved=%08X next=%08X%s", status, line, counts, c.count,
            c.head, u32(0x2C0F98), change and #c.missing > 0 and " slots=" .. c.key or ""))
        if LOG_ROSTER and change then
            for _, id in ipairs(c.missing) do log(describe(id)) end
        end
        last, previousKey = key, c.key
    end
    history[#history + 1] = line .. " " .. counts
    if #history > 12 then table.remove(history, 1) end
end

log("Watching USA Rev 0. A active F free D absent from both S saved subset of D")
while true do
    observe()
    emu.frameadvance()
end
