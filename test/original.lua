-- Runs the original on a +3: presses keys, writes RAM dumps and a log.
--   RC2_OUT    folder for the output
--   RC2_KEYS   "FRAME:KEY[:FRAMES] ..."  KEY as MAME names it, e.g. "ENTER", "0"
--   RC2_DUMPS  "FRAME FRAME ..."  128K of RAM to ram-FRAME.bin, and a snapshot
local out = os.getenv("RC2_OUT")
local cpu = manager.machine.devices[":maincpu"]
local log = io.open(out .. "/log.txt", "w")
fields = {}
local dumps, keys, frame = {}, {}, 0
for f in (os.getenv("RC2_DUMPS") or ""):gmatch("%d+") do dumps[tonumber(f)] = true end
for f, k, n in (os.getenv("RC2_KEYS") or ""):gmatch("(%d+):([^%s:]+):?(%d*)") do
    keys[#keys + 1] = { tonumber(f), k, tonumber(n) or 5 }
end
for _, port in pairs(manager.machine.ioport.ports) do
    for name, field in pairs(port.fields) do
        fields[name:upper():match("^%S+")] = fields[name:upper():match("^%S+")] or field
    end
end
local port7, port1 = 0, 0
io_tap = cpu.spaces["io"]:install_write_tap(0, 0xffff, "paging", function(a, v)
    if a & 0xc002 == 0x4000 then
        if v ~= port7 then log:write(("%d 7ffd=%02x pc=%04x\n"):format(frame, v, cpu.state["PC"].value)) end
        port7 = v
    elseif a & 0xf002 == 0x1000 then port1 = v end
end)
if os.getenv("RC2_STATE") then assert(loadfile(os.getenv("RC2_STATE"), "t", _ENV))() end
tick = emu.add_machine_frame_notifier(function()
    frame = frame + 1
    for _, k in ipairs(keys) do
        local f = fields[k[2]]
        if f and frame == k[1] then f:set_value(1) end
        if f and frame == k[1] + k[3] then f:clear_value() end
    end
    if frame % 50 == 0 then
        log:write(("%d pc=%04x sp=%04x i=%02x im=%d 7ffd=%02x 1ffd=%02x\n"):format(frame, cpu.state["PC"].value,
            cpu.state["SP"].value, cpu.state["I"].value, cpu.state["IM"].value, port7, port1))
        log:flush()
    end
    if dumps[frame] then
        local ram = manager.machine.devices[":ram"]
        local f = io.open(("%s/ram-%05d.bin"):format(out, frame), "wb")
        f:write(ram.items and emu.item(ram.items["0/m_pointer"] or 0):read_block(0, 131072) or "")
        f:close()
        manager.machine.video:snapshot()
    end
end)
