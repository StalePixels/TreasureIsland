-- The probe of lockstep.py: the state at the start of each pass, with the keys and places of
-- the plan. TI_MAP is the link map, TI_PASSES the plan, TI_OUT the file to write.
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local at = {}
for l in io.lines(os.getenv("TI_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local out = assert(io.open(os.getenv("TI_OUT"), "w"))
local plan = {}
for l in io.lines(os.getenv("TI_PASSES")) do
    local t = {}
    for v in l:gmatch("%S+") do t[#t + 1] = tonumber(v) end
    plan[#plan + 1] = t
end
local g = at.g
local function b(o) return mem:read_u8(g + o) end
local function w(o) return mem:read_u16(g + o) end
-- the places in game_t: 7 bytes, then things of 6 bytes
local JIM, SILVER, GUARD, ITEM, CUT, OWN = 7, 13, 19, 31, 37, 43
local want, count, step, left = 0, 0, 0, 0
local rows = { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }
local function keys(k)
    for r = 0, 7 do rows[r] = 0 end
    if k & 1 ~= 0 then rows[2] = rows[2] | 1 end
    if k & 2 ~= 0 then rows[1] = rows[1] | 1 end
    if k & 4 ~= 0 then rows[5] = rows[5] | 2 end
    if k & 8 ~= 0 then rows[5] = rows[5] | 1 end
    if k & 16 ~= 0 then rows[7] = rows[7] | 4 end
end
local begun
KEYS = ports:install_read_tap(0, 0xFFFF, "keys", function(a, v)
    if a & 255 ~= 0xFE then return v end
    local down = 0
    for r = 0, 7 do if a & (0x100 << r) == 0 then down = down | rows[r] end end
    return v & ~down
end)
PASS = mem:install_write_tap(at.pass_count + 1, at.pass_count + 1, "pass", function(_, v)
    if not begun then return end
    while left == 0 do
        step = step + 1
        local t = plan[step]
        if not t then out:close() m:exit() return end
        left = t[1]
        if t[3] >= 0 then mem:write_u8(g, t[3]) end
        if t[4] >= 0 then mem:write_u8(g + JIM, t[4]) end
        if t[5] >= 0 then mem:write_u8(g + JIM + 1, t[5]) end
        if t[6] >= 0 then mem:write_u8(g + 3, t[6]) mem:write_u8(g + 5, t[6]) mem:write_u8(g + 1, 9) end
        keys(t[2])
    end
    left, count = left - 1, count + 1
    local sum = 0
    for i = 0, 767 do sum = sum + mem:read_u8(at.cells + i) end
    local o = OWN + 6 + 3
    out:write(string.format("%d: %d %d %d %d%d%d %d,%d,%04x cut %d,%d own %d,%d,%d guard %d,%04x silver %d cells %d\n", count, b(0), b(1), b(2), b(3), b(4), b(5),
        b(JIM), b(JIM + 1), w(JIM + 4), b(CUT + 3), b(CUT), b(OWN + 3), b(OWN), b(OWN + 1), b(o + 3), w(GUARD + 4), b(o + 2), sum & 0xFFFF))
end)
local n = 0
FRAME = emu.add_machine_frame_notifier(function()
    if begun then
        if mem:read_u8(g) < 3 then pcall(out.close, out) m:exit() end
        return
    end
    if cpu.state["PC"].value >= 0x8000 and mem:read_u8(at.frames) > 20 and mem:read_u8(g) == 1 then
        n = n + 1
        rows[7] = n % 8 > 4 and 4 or 0
    elseif mem:read_u8(g) == 3 then begun = true keys(0) end
end)
END = emu.add_machine_stop_notifier(function() pcall(out.close, out) end)
