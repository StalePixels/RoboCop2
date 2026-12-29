-- The sound player of the original. R: the registers that the last step left, at each new step:
-- C47C-C487, then C489-C493, C0D0, C0D1. T n: a tune starts. E n: an effect starts. X: silence.
-- RC2_TUNE: this tune in place of the one that the game asks for. RC2_EFFECTS=1: all effects in turn.
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = io.open(os.getenv("RC2_OUT") .. "/state.txt", "w")
local tune, all, n = tonumber(os.getenv("RC2_TUNE") or ""), os.getenv("RC2_EFFECTS"), -1
local port = 0
local function hex(a, len)
    local t = {}
    for i = a, a + len - 1 do t[#t + 1] = ("%02x"):format(mem:read_u8(i)) end
    return table.concat(t)
end
taps = {}
taps[1] = cpu.spaces["io"]:install_write_tap(0, 0xffff, "bank", function(a, v) if a & 0xc002 == 0x4000 then port = v end end)
local function at(a, f)
    taps[#taps + 1] = mem:install_read_tap(a, a, "at", function(p, d) if port & 7 == 7 and cpu.state["PC"].value == p then f() end end)
end
at(0xc000, function() if tune then cpu.state["A"].value = tune end; out:write(("T %d\n"):format(cpu.state["A"].value)) end)
at(0xc71b, function() if all then n = (n + 1) % 16; cpu.state["A"].value = n end; out:write(("E %d\n"):format(cpu.state["A"].value)) end)
at(0xc1a3, function() out:write("X\n") end)
at(0xc0d2, function() out:write("R ", hex(0xc47c, 12), hex(0xc489, 11), hex(0xc0d0, 2), "\n") end)
