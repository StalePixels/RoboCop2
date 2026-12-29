-- The speed of a platform stage: for each picture the video lines from the last one's end to when
-- it is ready, and the frames since the last. In the busiest scene that the rules allow: three
-- enemies, all shots, a pick-up, and the camera that moves across and down.
-- RC2_MAP: the link map. RC2_STAGE. RC2_HZ=60: the display runs at 60 Hz.
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local cpu = manager.machine.devices[":maincpu"]
local mem, st = cpu.spaces["program"], cpu.state
local out = io.open(os.getenv("RC2_OUT") .. "/speed.txt", "w")
local stage = tonumber(os.getenv("RC2_STAGE") or "0")
local fields = {}
for _, port in pairs(manager.machine.ioport.ports) do
    for name, f in pairs(port.fields) do local k = name:upper():match("^%S+"); fields[k] = fields[k] or f end
end
local rate
local open, f, frames_now, pictures, worst, sum, from, last = false, 0, 0, 0, 0, 0, nil, nil
local late, passes = {}, 0
local function b(n, k) return mem:read_u8(at[n] + (k or 0)) end
local function put(n, k, v) mem:write_u8(at[n] + k, v) end
speed_taps = {}
local function enter(name, bank, g)
    speed_taps[#speed_taps + 1] = mem:install_read_tap(at[name], at[name], name, function(p, d)
        if st["PC"].value == p and mem:read_range(p + 1, p + 12, 8) == pinesy.ram_read(0x40000 + bank * 0x4000 + p + 1 - 0xc000, 12) then g() end
    end)
end
local function crowd()                   -- keep the scene full
    local codes = { 0x38, 0x5c, 0x3c, 0x60, 0x40, 0x70 }
    for i = 0, 5 do
        local o = 32 * i
        if b("men", o) == 0xff then
            for k = 0, 31 do put("men", o + k, 0) end
            put("men", o, codes[i + 1]); put("men", o + 1, 30 + 14 * i); put("men", o + 2, i % 2 == 0 and 0x70 or 0x5c); put("men", o + 3, 1)
            put("men", o + 10, 0xea); put("men", o + 11, 0x76); put("men", o + 19, 9); put("men", o + 24, 0xf0); put("men", o + 25, 0x10); put("men", o + 27, 0x58); put("men", o + 17, 0x56); put("men", o + 18, 0x78); put("men", o + 12, 0xcc); put("men", o + 13, 0xba)
        end
    end
    for i = 0, 11 do
        local o = 32 * i
        if b("shots", o) == 0xff then
            for k = 0, 31 do put("shots", o + k, 0) end
            put("shots", o, i % 3 == 0 and 0xc5 or 0x58); put("shots", o + 1, 20 + 7 * i); put("shots", o + 2, 0x20 + 6 * i); put("shots", o + 3, i % 3 == 0 and 0 or 2); put("shots", o + 8, i % 3 == 0 and 3 or 0)
        end
    end
    if b("men", 192) == 0xff then put("men", 192, 0x94); put("men", 193, 60); put("men", 194, 0x20); put("men", 200, 0) end
    put("energy", 0, 32); put("shield", 0, 0)
end
enter("stage_open", 17, function() mem:write_u8(at.stage_n, stage); open = true; fields["1"]:clear_value(); fields["M"]:clear_value() end)
enter("rules_run", 16, function() if pictures > 20 then crowd(); passes = passes + 1 end end)
local function line() return manager.machine.screens[":screen"] and manager.machine.screens[":screen"]:vpos() or 0 end
local shown
-- where the time goes, in lines of the picture (64 us): each part, on average and at worst
local spent, part_now, part_from = {}, nil, 0
local function part(name)
    local t = manager.machine.time:as_double()
    if part_now and pictures > 30 then
        local e = spent[part_now] or { 0, 0, 0 }; local d = (t - part_from) / 64e-6
        e[1] = e[1] + 1; e[2] = e[2] + d; if d > e[3] then e[3] = d end; spent[part_now] = e
    end
    part_now, part_from = name, t
end
enter("view_show", 17, function()
    part("show")
    local t = manager.machine.time:as_double()
    if shown then
        local n = math.floor((t - shown) * rate + 0.5); pictures = pictures + 1
        if pictures > 30 then late[n] = (late[n] or 0) + 1 end
    end
    shown = t
end)
local made
enter("view_make", 17, function() part("make") end)
enter("view_look", 17, function() part("look") end)
enter("rules_run", 16, function() part("rules") end)
-- the loop waits for the next frame: the picture is made
speed_taps[#speed_taps + 1] = mem:install_read_tap(at.frames, at.frames, "wait", function() if part_now == "make" and st["SP"].value > 0 and st["PC"].value < 0xc000 then part(nil) end end)
local hz60, first_pass, first_at = os.getenv("RC2_HZ") == "60", nil, nil
rate = hz60 and 60 or 50
speed_tick = emu.add_machine_frame_notifier(function()
    f = f + 1
    if hz60 and f == 380 then            -- NextReg 5, bit 2, before the program starts
        local io = cpu.spaces["io"]
        local old = io:read_u8(0x243b); io:write_u8(0x243b, 5); io:write_u8(0x253b, io:read_u8(0x253b) | 4); io:write_u8(0x243b, old)
    end
    if not open then
        if f > 700 then local k = f % 60 < 30 and "1" or "M"; fields[k]:set_value(f % 30 < 8 and 1 or 0) end
        return
    end
    if f % 100 == 0 then fields["O"]:clear_value(); fields["P"]:set_value(1) elseif f % 100 == 50 then fields["P"]:clear_value(); fields["O"]:set_value(1) end
    if f % 40 == 0 then fields["Q"]:set_value(1) elseif f % 40 == 8 then fields["Q"]:clear_value() end
    if f % 250 == 0 then
        local t = {}
        for k, v in pairs(late) do t[#t + 1] = k .. " frames: " .. v end
        table.sort(t); for k, v in pairs(spent) do t[#t + 1] = ("%s %.0f/%.0f"):format(k, v[2] / v[1], v[3]) end
        local now = manager.machine.time:as_double()
        if passes > 0 and not first_pass then first_pass, first_at = passes, now end
        out:write(("%.1f pictures %d, passes %d, %.2f passes a second, 60 Hz %d, sprites %d; %s\n"):format(now, pictures, passes,
            first_at and now > first_at and (passes - first_pass) / (now - first_at) or 0, b("is_60hz"), b("count"), table.concat(t, ", "))); out:flush()
    end
end)
