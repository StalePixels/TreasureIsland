-- The probe of next.py. It holds keys and sets variables by the state of the program, and logs.
--   TI_MAP    the link map       TI_OUT   the file to write
--   TI_60     1: a picture of 60 Hz
--   TI_PLAN   lines "WHEN what ...". WHEN is a number of frames after the line before, or
--             "room=N", which waits until the program shows that room and takes keys.
--             keys KEYS | set NAME OFFSET VALUE ... | snap NAME | end
-- The log has a line for each frame: the frame, pass_count, room, x, y, lives, score, over, frames, sends, ready.
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local at = {}
for l in io.lines(os.getenv("TI_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local out = assert(io.open(os.getenv("TI_OUT"), "w"))
local where, rows = {}, { [0] = "^ZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "$LKJH", " #MNB" }
for r = 0, 7 do for b = 1, 5 do where[rows[r]:sub(b, b)] = { r, 1 << (b - 1) } end end
local plan, held = {}, {}
for l in os.getenv("TI_PLAN"):gmatch("[^\n]+") do
    local t, what, rest = l:match("^(%S+) (%a+) ?(.*)$")
    plan[#plan + 1] = { t, what, rest }
end
local function b(name, o) return mem:read_u8(at[name] + (o or 0)) end
KEYS = ports:install_read_tap(0, 0xFFFF, "keys", function(a, v)
    if a & 255 ~= 0xFE then return v end
    local down = 0
    for r = 0, 7 do if a & (0x100 << r) == 0 then down = down | (held[r] or 0) end end
    return v & ~down
end)
local frame, since, begun = 0, 0, false
-- sends: how often the program has sent its sprites. ready: when it was done, in microseconds of its frame
local sends, bytes, ready, start = 0, 0, 0, 0
SEND = ports:install_write_tap(0, 0xFFFF, "send", function(a, v)
    if a & 255 ~= 0x57 then return end
    bytes = bytes + 1
    if bytes == 120 then bytes, sends, ready = 0, sends + 1, math.floor((m.time:as_double() - start) * 1e6) end
end)
FRAME = emu.add_machine_frame_notifier(function()
    if not begun then
        if cpu.state["IM"] and cpu.state["IM"].value ~= 2 then return end
        if mem:read_u8(at.frames) == 0 then return end
        begun = true
    end
    frame, since = frame + 1, since + 1
    start = m.time:as_double()
    if frame == 14 and os.getenv("TI_WHERE") then
        local s = cpu.state
        out:write(string.format("PC %04X SP %04X IX %04X HL %04X IFF %s", s.PC.value, s.SP.value, s.IX.value, s.HL.value, tostring(s.IFF1 and s.IFF1.value)))
        for i = 0, 15 do out:write(string.format(" %04X", mem:read_u16((s.SP.value + 2 * i) & 0xFFFF))) end
        out:write("\n")
    end
    out:write(string.format("%d %d %d %d %d %d %d %d %d %d %d\n", frame, mem:read_u16(at.pass_count), b("g"), b("g", 7), b("g", 8), b("g", 1), b("g", 2), b("g", 6), b("frames"), sends, ready))
    while plan[1] do
        local e = plan[1]
        local r = e[1]:match("^room=(%d+)$")
        if r then
            if b("g") ~= tonumber(r) then break end
        elseif since < tonumber(e[1]) then break end
        table.remove(plan, 1)
        since = 0
        if e[2] == "keys" then
            held = {}
            for c in e[3]:gmatch(".") do local w = where[c] held[w[1]] = (held[w[1]] or 0) | w[2] end
        elseif e[2] == "set" then
            local n, rest = e[3]:match("^(%S+) (.*)$")
            for o, v in rest:gmatch("(%d+)=(%d+)") do mem:write_u8(at[n] + tonumber(o), tonumber(v)) end
        elseif e[2] == "snap" then
            m.screens[":screen"]:snapshot(e[3] .. ".png")
        elseif e[2] == "end" then
            out:close() m:exit()
        end
    end
end)
if os.getenv("TI_60") then                      -- NextReg 5 bit 2, before the program counts the lines
    local n = 0
    SIXTY = emu.add_machine_frame_notifier(function()
        n = n + 1
        if n == 370 then
            ports:write_u8(0x243b, 5)
            ports:write_u8(0x253b, ports:read_u8(0x253b) | 4)
        end
    end)
end
