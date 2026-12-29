-- The whole game, from the menu to the ending. The script plays each part for some seconds, then
-- brings its end near by writing the state: the time, the target that explodes, a goal.
-- RC2_MAP: the link map. Output: whole.txt, and a snapshot at each step (snap-N in the log).
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local cpu = manager.machine.devices[":maincpu"]
local mem, st = cpu.spaces["program"], cpu.state
local out = io.open(os.getenv("RC2_OUT") .. "/whole.txt", "w")
local function b(n, k) return mem:read_u8(at[n] + (k or 0)) end
local function put(n, v, k) mem:write_u8(at[n] + (k or 0), v) end
local function now() return manager.machine.time:as_double() end
local shots = 0
local function log(s, snap)
    if snap then shots = shots + 1; manager.machine.video:snapshot(); s = s .. "  snap " .. shots end
    out:write(("%.2f %s  stage=%d lives=%d score=%02x%02x%02x%02x\n"):format(now(), s, b("stage_n"), b("lives"), b("score"), b("score", 1), b("score", 2), b("score", 3))); out:flush()
end
local fields = {}
for _, port in pairs(manager.machine.ioport.ports) do
    for name, f in pairs(port.fields) do local k = name:upper():match("^%S+"); fields[k] = fields[k] or f end
end
local todo = {}                          -- what to do and when
local function after(t, f) todo[#todo + 1] = { now() + t, f } end
local function press(k, t, len)
    after(t, function() fields[k]:set_value(1) end); after(t + (len or 0.15), function() fields[k]:clear_value() end)
end
whole_tick = emu.add_machine_frame_notifier(function()
    local t = now()
    for i = #todo, 1, -1 do if t >= todo[i][1] then local f = todo[i][2]; table.remove(todo, i); f() end end
end)
whole_taps = {}
local function enter(name, bank, f)
    whole_taps[#whole_taps + 1] = mem:install_read_tap(at[name], at[name], name, function(p, d)
        if st["PC"].value == p and mem:read_range(p + 1, p + 12, 8) == pinesy.ram_read(0x40000 + bank * 0x4000 + p + 1 - 0xc000, 12) then f() end
    end)
end
local menus, CLOCK = 0, 25               -- play.clock
enter("menu_run", 18, function()
    menus = menus + 1; log("menu")
    after(2, function() log("the menu", true) end)
    if menus == 1 then press("6", 3); after(4.5, function() log("the scores", true) end); press("M", 6); press("1", 9) else after(12, function() log("END"); manager.machine:exit() end)
        for i = 0, 7 do press("K", 1.5 + 0.6 * i) end
        after(8, function() log("a new name", true) end)
    end
end)
enter("message_show", 18, function()
    local m = b("message"); log("message " .. m)
    after(1.2, function() log("message " .. m, true) end)
    if m == 4 then after(5, function() log("the ending", true) end) end
    for i = 1, 9 do press("M", 2 + 1.5 * i) end
end)
local plays = 0
enter("stage_open", 17, function()
    log("a platform stage")
    press("P", 1, 2.5); press("M", 2, 0.2); press("Q", 2.6, 0.3); press("M", 3.4, 0.2)
    after(1.5, function() log("play", true) end); after(3.2, function() log("play", true) end)
    after(4.5, function() log("play", true)
        if b("stage_n") == 6 then put("finale", 60) else put("blast", 60) end end)
    after(5.2, function() log("the target explodes", true) end)
end)
enter("puzzle_play", 18, function()
    log("a puzzle"); press("O", 3.5, 0.1); press("Q", 3.8, 0.1); press("P", 4.1, 0.1)
    after(3.3, function() log("puzzle", true) end); after(5, function() log("puzzle", true) end)
    -- stage 1: all goals but one of the last round are done, and he stands on a goal. Stage 4: no time is left
    for i = 0, 5 do after(5.5 + i, function() if b("stage_n") == 4 then put("puzzle", 1, 176 + 6) elseif b("stage_n") == 1 then
        put("puzzle", b("puzzle", 176 + 3), 176 + 2); put("puzzle", b("puzzle", 176 + 4) - 1, 176 + 5)
        put("puzzle", 0, b("puzzle", 177) * 11 + b("puzzle", 176)) end end) end
    after(8.5, function() log("the end of the puzzle", true) end)
end)
enter("range_play", 18, function()
    log("the shooting range"); press("P", 2, 0.4); press("M", 2.6, 0.1); press("O", 3, 0.6); press("M", 3.8, 0.1); press("M", 4.4, 0.1)
    after(2.8, function() log("range", true) end); after(4.5, function() log("range", true) end)
    after(5, function() put("play", 48, CLOCK); put("play", 48, CLOCK + 1); put("play", 49, CLOCK + 2) end)
    after(9.5, function() log("the result", true) end); press("M", 11); press("M", 12.5)
end)
