-- The message screens of the original. At the first platform pass the pass becomes a jump to RC2_AT, and from then on
-- each new picture of the screen, 6912 bytes at 4000, goes to screen-N.bin.
--   RC2_AT     address, in hex
--   RC2_HL     HL at that moment, in hex
--   RC2_POKES  "ADDRESS=VALUE ..." in hex, before it
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out, going, last, n, ticks = os.getenv("RC2_OUT"), false, "", 0, 0
local function go()
    for a, v in (os.getenv("RC2_POKES") or ""):gmatch("(%x+)=(%x+)") do mem:write_u8(tonumber(a, 16), tonumber(v, 16)) end
    local to, hl = tonumber(os.getenv("RC2_AT"), 16), tonumber(os.getenv("RC2_HL") or "0", 16)
    -- LD HL, JP in place of the pass: the next pass goes there
    for i, v in ipairs({ 0x21, hl & 255, hl >> 8, 0xc3, to & 255, to >> 8 }) do mem:write_u8(0xb540 + i, v) end
end
taps = { mem:install_read_tap(0xb541, 0xb541, "at", function(p, d) going = going or cpu.state["PC"].value == p end) }
frames = emu.add_machine_frame_notifier(function()
    if not going then return end
    if ticks == 0 then go() end         -- between two passes, not in the middle of the instruction
    ticks = ticks + 1
    if ticks % 10 ~= 0 then return end
    local s = mem:read_range(0x4000, 0x5aff, 8)
    if s ~= last then
        last, n = s, n + 1
        local f = io.open(("%s/screen-%03d.bin"):format(out, n), "wb"); f:write(s); f:close()
    end
end)
