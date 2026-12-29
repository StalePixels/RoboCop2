-- The puzzle (D6B9) and the shooting range (F54B) of the original, at the start of each pass.
-- Z: pass, time, the field CB00 (176 bytes), FF4B-FF56, score. S: pass, time, F37C-F39C, FF57-FF62, score, F779, F640.
-- K: the keys at that moment. A: the keys when the aim of the range reads them. RC2_STAGE: 1, 2, 4 or 5. RC2_SEED: random keys.
local cpu = manager.machine.devices[":maincpu"]
local mem, io = cpu.spaces["program"], cpu.spaces["io"]
local out = _G.io.open(os.getenv("RC2_OUT") .. "/state.txt", "w")
local stage = tonumber(os.getenv("RC2_STAGE"))
local seed = tonumber(os.getenv("RC2_SEED") or "1")
local n, held, hold = 0, {}, 0
local function rnd(k) seed = (seed * 1103515245 + 12345) & 0x7fffffff; return (seed >> 8) % k end
local function hex(a, len)
    local t = {}
    for i = a, a + len - 1 do t[#t + 1] = ("%02x"):format(mem:read_u8(i)) end
    return table.concat(t)
end
local function keys()
    local k = ""
    for _, r in ipairs({ { "O", 0xdffe, 2 }, { "P", 0xdffe, 1 }, { "Q", 0xfbfe, 1 }, { "A", 0xfdfe, 1 }, { "M", 0x7ffe, 4 } }) do
        if io:read_u8(r[2]) & r[3] == 0 then k = k .. r[1] end
    end
    return k .. "-"
end
local function press()
    if hold == 0 then
        for _, f in ipairs(held) do f:clear_value() end
        held, hold = {}, 3 + rnd(9)
        for _, k in ipairs({ "O", "P", "Q", "A", "M" }) do
            if rnd(8) < 3 then held[#held + 1] = fields[k]; fields[k]:set_value(1) end
        end
    end
    hold = hold - 1
end
taps = {}
local function at(a, f)
    taps[#taps + 1] = mem:install_read_tap(a, a, "at", function(p, d) if cpu.state["PC"].value == p then f() end end)
end
at(0x6beb, function() if stage then mem:write_u8(0xa8d3, stage); stage = nil end end)
at(0xd6b9, function()
    if mem:read_u8(0xa8d3) % 3 ~= 1 then return end
    n = n + 1; press()
    out:write(("Z %d %.4f %s %s %s\nK %s\n"):format(n, manager.machine.time:as_double(), hex(0xcb00, 176), hex(0xff4b, 12), hex(0xa8c7, 4), keys()))
end)
at(0xf54b, function()
    if mem:read_u8(0xa8d3) % 3 ~= 2 then return end
    n = n + 1; press()
    out:write(("S %d %.4f %s %s %s %s\nK %s\n"):format(n, manager.machine.time:as_double(), hex(0xf37c, 33), hex(0xff57, 12), hex(0xa8c7, 4),
        hex(0xf779, 1) .. hex(0xf640, 2), keys()))
end)
at(0xfd14, function() if mem:read_u8(0xa8d3) % 3 == 2 then out:write("A " .. keys() .. "\n") end end)
