-- The probe of sound.py: writes the pages with the levels of the sounds, once they are made.
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at = {}
for l in io.lines(os.getenv("TI_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local pinesy = ...
FRAME = emu.add_machine_frame_notifier(function()
    if mem:read_u8(at.frames) < 5 or mem:read_u8(at.g) ~= 1 then return end
    local f = assert(io.open(os.getenv("TI_OUT"), "wb"))
    f:write(pinesy.ram_read(0x40000 + 24 * 0x2000, 5 * 0x2000))
    f:close()
    manager.machine:exit()
end)
