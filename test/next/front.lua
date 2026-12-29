-- One message screen of the game: the first message becomes RC2_M (an M_* of game.h).
--   RC2_SET  "NAME+OFFSET=VALUE ..." in hex, written at that moment   RC2_TYPE  keys, one each second from the third on
--   RC2_AT   "SECONDS ..." of the snapshots after it. Compare them with the original's: test/front/compare.py
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local cpu = manager.machine.devices[":maincpu"]
local mem, st = cpu.spaces["program"], cpu.state
local fields, todo = {}, {}
for _, port in pairs(manager.machine.ioport.ports) do
    for name, f in pairs(port.fields) do local k = name:upper():match("^%S+"); fields[k] = fields[k] or f end
end
local function now() return manager.machine.time:as_double() end
local function after(t, f) todo[#todo + 1] = { now() + t, f } end
local function press(k, t)
    after(t, function() fields[k]:set_value(1) end); after(t + 0.15, function() fields[k]:clear_value() end)
end
front_tick = emu.add_machine_frame_notifier(function()
    local t = now()
    for i = #todo, 1, -1 do if t >= todo[i][1] then local f = todo[i][2]; table.remove(todo, i); f() end end
end)
front_taps = {}
local function enter(name, f)
    front_taps[#front_taps + 1] = mem:install_read_tap(at[name], at[name], name, function(p)
        if st["PC"].value == p and mem:read_range(p + 1, p + 12, 8) == pinesy.ram_read(0x40000 + 18 * 0x4000 + p + 1 - 0xc000, 12) then f() end
    end)
end
enter("menu_run", function() press("1", 2) end)
local done
enter("message_show", function()
    if done then return end
    done = true
    mem:write_u8(at.message, tonumber(os.getenv("RC2_M")))
    for n, o, v in (os.getenv("RC2_SET") or ""):gmatch("([%w_]+)%+(%x+)=(%x+)") do mem:write_u8(at[n] + tonumber(o, 16), tonumber(v, 16)) end
    local last = 0
    for s in os.getenv("RC2_AT"):gmatch("[%d.]+") do last = tonumber(s); after(last, function() manager.machine.video:snapshot() end) end
    local i = 0
    for k in (os.getenv("RC2_TYPE") or ""):gmatch("%w") do press(k, 3 + i); i = i + 1 end
    after(last + 0.5, function() manager.machine:exit() end)
end)
