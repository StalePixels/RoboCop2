-- The running game on the Next: all state before and after each pass of the rules, and random
-- keys. RC2_MAP: the link map. RC2_STAGE: the stage. RC2_SEED.
-- Output: replay.bin, for each pass twice: main memory from `lo` to `hi`, page 24. replay.txt: lo hi.
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local lo, hi = 0xffff, 0
for l in io.lines(os.getenv("RC2_NAMES")) do
    local n, size = l:match("(%S+) (%d+)")
    if not at[n] then error("no " .. n) end
    lo = math.min(lo, at[n]); hi = math.max(hi, at[n] + tonumber(size))
end
local cpu = manager.machine.devices[":maincpu"]
local mem, st = cpu.spaces["program"], cpu.state
local out = io.open(os.getenv("RC2_OUT") .. "/replay.bin", "wb")
local seed, stage = tonumber(os.getenv("RC2_SEED") or "1"), tonumber(os.getenv("RC2_STAGE") or "0")
local n, held, hold = 0, {}, 0

local fields = {}
for _, port in pairs(manager.machine.ioport.ports) do
    for name, f in pairs(port.fields) do local k = name:upper():match("^%S+"); fields[k] = fields[k] or f end
end
local function rnd(k) seed = (seed * 1103515245 + 12345) & 0x7fffffff; return (seed >> 8) % k end
local function keep()
    out:write(mem:read_range(lo, hi - 1, 8)); out:write(pinesy.ram_read(0x40000 + 24 * 0x2000, 0x2000))
end
local function press()
    if hold == 0 then
        for _, f in ipairs(held) do f:clear_value() end
        held, hold = {}, 4 + rnd(20)
        for _, k in ipairs({ "O", "P", "Q", "A", "M" }) do
            if rnd(8) < 3 then held[#held + 1] = fields[k]; fields[k]:set_value(1) end
        end
    end
    hold = hold - 1
end
replay_taps = {}
local function tap(a, f)
    replay_taps[#replay_taps + 1] = mem:install_read_tap(a, a, "replay", function(p, d) if st["PC"].value == p then f() end end)
end
-- other banks have code at the same addresses: is it this bank's code that is there now? The
-- first byte is left out: to read it would start this script again.
local function mine(name, bank)
    return mem:read_range(at[name] + 1, at[name] + 12, 8) == pinesy.ram_read(0x40000 + bank * 0x4000 + at[name] + 1 - 0xc000, 12)
end
local inside, back = false, nil
tap(at.rules_run, function()
    if inside or not mine("rules_run", 16) then return end
    if not back then
        back = mem:read_u16(st["SP"].value)
        tap(back, function() if inside then inside = false; keep(); n = n + 1 end end)
    end
    inside = true
    press()
    if mem:read_u8(at.energy) < 10 and rnd(4) > 0 then mem:write_u8(at.energy, 32) end
    keep()
end)
-- through the menu and the message, with 1 and then fire
local open, f = false, 0
replay_tick = emu.add_machine_frame_notifier(function()
    f = f + 1
    if open or f < 700 then return end
    local k = f % 60 < 30 and "1" or "M"
    fields[k]:set_value(f % 30 < 8 and 1 or 0)
end)
tap(at.stage_open, function()
    if not mine("stage_open", 17) then return end
    mem:write_u8(at.stage_n, stage)
    open = true; fields["1"]:clear_value(); fields["M"]:clear_value()
end)
local info = io.open(os.getenv("RC2_OUT") .. "/replay.txt", "w")
info:write(lo, " ", hi, "\n"); info:close()
