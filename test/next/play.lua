-- Writes the state, the time and the place of the program each half second (RC2_MAP: the link map).
local pinesy = ...
local at = {}
for l in io.lines(os.getenv("RC2_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*=%s*%$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = io.open(os.getenv("RC2_OUT") .. "/play.txt", "w")
local n = 0
play_watch = emu.add_machine_frame_notifier(function()
    n = n + 1
    if n % 25 ~= 0 then return end
    local function b(a, k) return mem:read_u8(at[a] + (k or 0)) end
    out:write(("t=%.1f pc=%04x frames=%d part=%d cam=%d,%d y=%d legs=%02x body=%02x energy=%d clock=%c:%c%c men=%02x %02x\n"):format(
        manager.machine.time:as_double(), cpu.state["PC"].value, b("frames"), b("part"), b("play") + 256 * b("play", 1),
        b("play", 2) + 256 * b("play", 3), b("play", 5), b("play", 7), b("play", 8), b("energy"), b("play", 25) | 32, b("play", 26) | 32, b("play", 27) | 32, b("men"), b("men", 32)))
    out:flush()
    -- RC2_PAGES: 8K pages to save at the time RC2_AT
    if os.getenv("RC2_PAGES") and manager.machine.time:as_double() >= tonumber(os.getenv("RC2_AT") or "38") and not saved then
        saved = true
        for p in os.getenv("RC2_PAGES"):gmatch("%d+") do
            local f = io.open(os.getenv("RC2_OUT") .. "/page-" .. p .. ".bin", "wb")
            f:write(pinesy.ram_read(0x40000 + tonumber(p) * 0x2000, 0x2000)); f:close()
        end
        local t = {}
        for _, v in ipairs({ "had_clock", "had_ammo", "had_score", "had_lives", "ammo", "score" }) do t[#t + 1] = v .. "=" .. ("%02x %02x %02x"):format(b(v), b(v, 1), b(v, 2)) end
        out:write(table.concat(t, "  "), "\n")
    end
end)
