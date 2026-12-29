-- Three moments for the screenshots: a shot at two gunmen in stage 0, the brewery with its hooks and
-- mines, and the scene before a stage. RC2_MAP: the link map. RC2_STAGE: 0, 3 or 6.
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local cpu = manager.machine.devices[":maincpu"]
local mem, st = cpu.spaces["program"], cpu.state
local stage = tonumber(os.getenv("RC2_STAGE") or "0")
local fields = {}
for _, port in pairs(manager.machine.ioport.ports) do
    for name, f in pairs(port.fields) do local k = name:upper():match("^%S+"); fields[k] = fields[k] or f end
end
local open, f, passes = false, 0, 0
local function put(n, k, v) mem:write_u8(at[n] + k, v) end
local function man(slot, legs, body, x, y, dx, face)
    local o = 64 * slot
    for k = 0, 63 do put("men", o + k, 0) end
    put("men", o, legs); put("men", o + 32, body); put("men", o + 1, x); put("men", o + 2, y); put("men", o + 3, dx & 255); put("men", o + 6, face)
    put("men", o + 10, 0xea); put("men", o + 11, 0x76); put("men", o + 19, 1); put("men", o + 24, 0xf0); put("men", o + 25, 0x10); put("men", o + 15, 0xe0); put("men", o + 27, 0x58)
    put("men", o + 17, 0x56); put("men", o + 18, 0x78); put("men", o + 12, 0xcc); put("men", o + 13, 0xba); put("men", o + 14, 0x68)
end
shots_taps = {}
local function enter(name, bank, g)
    shots_taps[#shots_taps + 1] = mem:install_read_tap(at[name], at[name], name, function(p, d)
        if st["PC"].value == p and mem:read_range(p + 1, p + 12, 8) == pinesy.ram_read(0x40000 + bank * 0x4000 + p + 1 - 0xc000, 12) then g() end
    end)
end
local function camera(x, y, level) put("play", 0, x & 255); put("play", 1, x >> 8); put("play", 2, y & 255); put("play", 3, y >> 8); mem:write_u8(at.level, level) end
enter("stage_open", 17, function() mem:write_u8(at.stage_n, stage); open = true; fields["1"]:clear_value(); fields["M"]:clear_value() end)
enter("rules_run", 16, function()
    passes = passes + 1
    mem:write_u8(at.energy, 26); mem:write_u8(at.shield, 0)
    local p = passes % 40
    if p == 1 then
        if stage == 0 then camera(96, 128, 16); man(0, 0x38, 0x5c, 96, 112, -1, 0x80); man(1, 0x38, 0x60, 26, 112, 1, 0)
        elseif stage == 3 then camera(120, 112, 24)
        else camera(120, 384, 32); man(0, 0x38, 0x6c, 92, 112, -1, 0x80); man(1, 0x38, 0x64, 30, 112, 1, 0) end
        put("score", 1, 0x12); put("score", 2, 0x45)
    end
    fields["M"]:set_value((p > 4 and p < 9) and 1 or 0)
end)
shots_tick = emu.add_machine_frame_notifier(function()
    f = f + 1
    if not open and f > 700 then local k = f % 60 < 30 and "1" or "M"; fields[k]:set_value(f % 30 < 8 and 1 or 0) end
end)
