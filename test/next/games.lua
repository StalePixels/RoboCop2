-- The puzzle and the range at their speed. RC2_STAGE: 1, 2, 4 or 5. Output: games.txt, the passes in
-- each second (25 in the puzzle, 16 or 17 in the range), and three snapshots.
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = io.open(os.getenv("RC2_OUT") .. "/games.txt", "w")
local fields = {}
for _, port in pairs(manager.machine.ioport.ports) do
    for name, f in pairs(port.fields) do local k = name:upper():match("^%S+"); fields[k] = fields[k] or f end
end
local stage = tonumber(os.getenv("RC2_STAGE"))
local frame, menu, start, n, count, keys = 0, nil, nil, 0, 0, { "P", "M", "O", "Q", "M", "A" }
games_taps = {}
local function enter(name, f)           -- bank 18 must be there: the start-up code runs at the same addresses
    games_taps[#games_taps + 1] = mem:install_read_tap(at[name], at[name], name, function(p)
        if cpu.state["PC"].value == p and mem:read_range(p + 1, p + 12, 8) == pinesy.ram_read(0x40000 + 18 * 0x4000 + p + 1 - 0xc000, 12) then f() end
    end)
end
enter("menu_run", function() menu = frame end)
enter("message_show", function() if menu and not start then mem:write_u8(at.stage_n, stage) end end)
enter((stage == 1 or stage == 4) and "puzzle_play" or "range_play", function() start = frame end)
games_taps[#games_taps + 1] = mem:install_read_tap(at.clock_pass, at.clock_pass, "pass", function(p)
    if start and cpu.state["PC"].value == p then n = n + 1 end
end)
games_tick = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    if not menu then return end
    if not start then                   -- 1 in the menu, then fire through the orders
        local t = frame - menu
        local f = t < 160 and fields["1"] or fields.M
        if t % 40 == 30 then f:set_value(1) elseif t % 40 == 36 then f:clear_value() end
        return
    end
    local t = frame - start
    local k = keys[(t // 12) % #keys + 1]
    if t % 12 == 1 then fields[k]:set_value(1) elseif t % 12 == 7 then fields[k]:clear_value() end
    if t % 50 == 0 and t > 0 then out:write(n - count, " "); count = n; out:flush() end
    if t == 210 or t == 330 or t == 445 then manager.machine.video:snapshot() end
    if t > 600 then out:write("\n"); out:close(); manager.machine:exit() end
end)
