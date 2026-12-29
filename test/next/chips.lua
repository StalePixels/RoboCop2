-- What the program writes to the sound chips, one line for each frame: chip 1 (the tune), chip 2
-- (the effects), registers 0 to 13. With T and the number before the line when a tune starts, and E for an effect.
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = io.open(os.getenv("RC2_OUT") .. "/chips.txt", "w")
local fields = {}
for _, port in pairs(manager.machine.ioport.ports) do
    for name, f in pairs(port.fields) do local k = name:upper():match("^%S+"); fields[k] = fields[k] or f end
end
local asked, started = {}, false
local chip, reg, r, wrote, f = 1, 0, { {}, {} }, false, 0
for c = 1, 2 do for i = 0, 13 do r[c][i] = 0 end end
chips_taps = {}
chips_taps[1] = cpu.spaces["io"]:install_write_tap(0, 0xffff, "ay", function(a, v)
    if a == 0xfffd then
        if v >= 0xfd then chip = v == 0xff and 1 or v == 0xfe and 2 or 3 else reg = v end
    elseif a == 0xbffd and chip < 3 and reg < 14 then r[chip][reg] = v; wrote = true end
end)
for _, n in ipairs({ "ask_tune", "ask_effect" }) do
    chips_taps[#chips_taps + 1] = mem:install_write_tap(at[n], at[n], n, function(a, v)
        -- the interrupt takes a request and puts 0xFF there: that is when it counts
        if v ~= 0xff then asked[n] = v elseif asked[n] and started then out:write(n == "ask_tune" and "T " or "E ", asked[n], "\n"); asked[n] = nil end
    end)
end
chips_tick = emu.add_machine_frame_notifier(function()
    f = f + 1
    if f == 1500 then fields["1"]:set_value(1) elseif f == 1510 then fields["1"]:clear_value() end
    if f > 1700 then fields["M"]:set_value(f % 24 < 6 and 1 or 0) end
    if not wrote then return end
    wrote, started = false, true
    if not dumped then                   -- the player's state before the first tune
        dumped = true
        local d = io.open(os.getenv("RC2_OUT") .. "/page-31.bin", "wb"); d:write(pinesy.ram_read(0x40000 + 31 * 0x2000, 0x2000)); d:close()
    end
    local t = {}
    for c = 1, 2 do for i = 0, 13 do t[#t + 1] = ("%02x"):format(r[c][i]) end end
    out:write("R ", table.concat(t), "\n")
end)
