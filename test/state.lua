-- The original's state at the start of each platform pass (B541), and every value that it
-- takes from R. P: pass, time, time of the pass, A600-A93F, AEE2, and the cell and routine of a
-- punch, and the step of the beam. K: the keys of the pass. For test/rules. Uses test/original.lua's keys.
--   RC2_STAGE  the first stage, 0 to 6
local cpu = manager.machine.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = io.open(os.getenv("RC2_OUT") .. "/state.txt", "w")
local first_stage = tonumber(os.getenv("RC2_STAGE") or "0")
local stage = first_stage
local n, last = 0, 0
local function hex(a, len)
    local t = {}
    for i = a, a + len - 1 do t[#t + 1] = ("%02x"):format(mem:read_u8(i)) end
    return table.concat(t)
end
taps = {}
-- M: the cells of the map that have changed since the last pass, as address=value
local map = {}
local function map_changes()
    local t = {}
    for a = 0xe800, 0xf77f do
        local v = mem:read_u8(a)
        if map[a] ~= v then map[a] = v; t[#t + 1] = ("%04x=%02x"):format(a, v) end
    end
    out:write("M ", table.concat(t, " "), "\n")
end
-- RC2_SEED: random keys, and every 90 passes another floor of the stage, with energy, and with
-- the lifts on for half of the time
local seed = tonumber(os.getenv("RC2_SEED") or "0")
local wild = seed > 0
local held, hold = {}, 0
local function rnd(k)
    seed = (seed * 1103515245 + 12345) & 0x7fffffff
    return (seed >> 8) % k
end
local column = ({ [0] = 32, [3] = 48, [6] = 64 })[stage] or 32
local columns = ({ [0] = 110, [3] = 78, [6] = 62 })[stage] or 110
local function w16(a, v) mem:write_u8(a, v & 255); mem:write_u8(a + 1, v >> 8) end
-- RC2_CASE=1: at each new place one of these, in turn: before a switch, a breaking floor under
-- him, the last energy, the thermograph falling, the target, a lift with the lifts on
local cases, case_n = os.getenv("RC2_CASE"), 0
local function find(want, dc, dr)      -- a cell for which want(tile) is true; he stands off by dc, dr
    local t = {}
    for c = 8, columns - 8 do for l = 0, 1 do for r = 8, column // 2 - 2 do
        if want(mem:read_u8(0xe800 + c * column + l * column // 2 + r)) then t[#t + 1] = { c + dc, l * column // 2, r + dr } end
    end end end
    if #t > 0 then return t[1 + rnd(#t)] end
end
-- RC2_CASE=2: every 25 passes a shot is on a switch or on the target, or he stands on a floor
-- that breaks, or in front of a tile that kills
local spots
local function set_spot()
    local st = mem:read_u16(0xa8e8)
    local b = function(i) return mem:read_u8(st + i) end
    if not spots then
        spots = {}
        local floors = {}
        for c = 8, columns - 9 do for l = 0, 1 do for r = 1, column // 2 - 2 do
            local v = mem:read_u8(0xe800 + c * column + l * column // 2 + r)
            local t, kind = v >> 1, nil
            if v == b(26) or v == b(27) then kind = "switch" elseif v == b(28) then kind = "target"
            elseif (t >= b(15) and t < b(16)) or (t >= b(18) and t < b(19)) then kind = "floor"
            elseif v == b(13) then kind = "kills" elseif v == b(14) then kind = "turns" end
            if kind == "floor" then floors[t] = (floors[t] or 0) + 1; if floors[t] > 2 or r < 7 then kind = nil end end
            if kind and v < 0xff then spots[#spots + 1] = { c, l * column // 2, r, kind } end
        end end end
        local rank = { switch = 1, kills = 2, turns = 2, floor = 3, target = os.getenv("RC2_TARGET") and 0 or 4 }
        table.sort(spots, function(x, y) if rank[x[4]] ~= rank[y[4]] then return rank[x[4]] < rank[y[4]] end; return x[1] * 256 + x[2] + x[3] < y[1] * 256 + y[2] + y[3] end)
    end
    if case_n >= 2 * #spots then return end
    local s = spots[case_n % #spots + 1]
    case_n = case_n + 1
    if s[4] == "target" and case_n <= #spots and not os.getenv("RC2_TARGET") then return end        -- it ends the stage: last
    out:write("T\n")
    local up = s[4] == "floor" and 1 or s[4] == "kills" and -1 or s[4] == "turns" and -2 or 0
    w16(0xa90d, (s[1] - 7) * 8 + (s[4] == "turns" and 4 or 0)); 
    local top = math.max(0, (s[3] - 7 - up + (s[4] == "floor" and 1 or 0)) * 16)
    w16(0xa90b, top); mem:write_u8(0xa602, top > 0 and 0x70 or 0x60); mem:write_u8(0xa8da, s[2]); w16(0xa90f, 0)
    for _, a in ipairs({ 0xa8ec, 0xa8ed, 0xa8ee, 0xa8ea, 0xa8eb, 0xa909 }) do mem:write_u8(a, 0) end
    mem:write_u8(0xa8d1, 32)
    if s[4] == "switch" or s[4] == "target" then                    -- x - 8 is in its column
        mem:write_u8(0xa640, 0x58); mem:write_u8(0xa641, 7 * 8 + 8); mem:write_u8(0xa642, s[3] * 16 + 4 - top)
        mem:write_u8(0xa643, 0); mem:write_u8(0xa644, 0); mem:write_u8(0xa647, 0x80); mem:write_u8(0xa648, 0); mem:write_u8(0xa656, 0)
        mem:write_u8(0xa8ed, 5)
    end
end
local function set_case()
    local st = mem:read_u16(0xa8e8)
    local b = function(i) return mem:read_u8(st + i) end
    local floor = b(0)
    local at
    case_n = case_n + 1
    local k = case_n % 6
    if k == 1 then
        at = find(function(v) return v == b(26) or v == b(27) end, 0, 0)
        if at then
            local right = rnd(2)             -- he looks at it and holds fire
            at[1] = at[1] + (right == 1 and -4 or 4)
            mem:write_u8(0xa606, right == 1 and 0 or 0x80)
            for _, f in ipairs(held) do f:clear_value() end
            held, hold = { fields.M }, 30; fields.M:set_value(1)                       -- down to the floor below the switch
            for r = at[3], column // 2 - 1 do
                if mem:read_u8(0xe800 + at[1] * column + at[2] + r) >> 1 < floor then at[3] = r; break end
            end
        end
    elseif k == 2 then
        at = find(function(v) local t = v >> 1; return (t >= b(15) and t < b(16)) or (t >= b(18) and t < b(19)) end, 0, -1)
    elseif k == 3 then mem:write_u8(0xa8d1, 1)
    elseif k == 4 then
        mem:write_u8(0xa880, 0xa8); mem:write_u8(0xa882, 0x50); mem:write_u8(0xa881, 0x50); mem:write_u8(0xa888, 1)
        mem:write_u8(0xa903, 1)          -- its message has been shown
        mem:write_u8(0xa88a, 0xb7); mem:write_u8(0xa88b, 0x7b); w16(0xa8fe, 40)
    elseif k == 0 and first_stage == 3 then   -- under a hook
        local h = 0x78e0 + 13 * rnd(4)
        w16(0xa90d, mem:read_u16(h + 2) - 0x42 + rnd(3)); w16(0xa90b, mem:read_u16(h) - 22 - 0x4c)
        mem:write_u8(0xa602, 0x70); mem:write_u8(0xa8da, 0x18); w16(0xa90f, 0); mem:write_u8(0xa8ec, 0)
        mem:write_u8(0xa8ee, 6)          -- in a jump, or he falls at once
    elseif k == 5 then
        at = find(function(v) return v == b(6) end, 0, 0)
        mem:write_u8(0xa901, 1)
    end
    if at then
        w16(0xa90d, (at[1] - 7) * 8 + (k == 5 and 0 or rnd(8))); w16(0xa90b, (at[3] - 7) * 16)
        mem:write_u8(0xa602, 0x70); mem:write_u8(0xa8da, at[2]); w16(0xa90f, 0)
    end
    out:write("T\n")
end
local function wander()
    if hold == 0 then
        for _, f in ipairs(held) do f:clear_value() end
        held, hold = {}, 4 + rnd(24)
        for _, k in ipairs({ "O", "P", "Q", "A", "M" }) do
            local want = k == "O" and 3 or k == "P" and 3 or k == "M" and 3 or 2
            if rnd(8) < want then held[#held + 1] = fields[k]; fields[k]:set_value(1) end
        end
    end
    hold = hold - 1
    if first_stage == 6 then             -- all codes of the lifts are solved
        for i = 0, 6 do mem:write_u8(0x9aca + 7 * i, 1) end
        if cases and mem:read_u8(0xa917) == 1 then
            if n % 60 == 0 and mem:read_u8(0xa7d3) > 3 then mem:write_u8(0xa7d3, 3); out:write("T\n") end
            if mem:read_u8(0xa8d1) < 16 then mem:write_u8(0xa8d1, 32); out:write("T\n") end
        end
        if cases then
            if n == 20 then
                w16(0xa90d, 0x50); w16(0xa90b, 0); mem:write_u8(0xa602, 0x70); mem:write_u8(0xa8da, 0); w16(0xa90f, 0)
                mem:write_u8(0xa8ec, 0); mem:write_u8(0xa8ee, 0); out:write("T\n")
            end
            return
        end
    end
    if not cases and mem:read_u8(0xa8d1) < 12 then mem:write_u8(0xa8d1, 32); out:write("T\n") end
    if cases == "2" then if n % 25 == 10 and mem:read_u8(0xa8dd) == 0 and mem:read_u8(0xb921) == 0 then set_spot() end; return end
    if cases and mem:read_u8(0xa8d4) < 3 then mem:write_u8(0xa8d4, 3) end
    if n % 90 ~= 60 then return end
    for _, a in ipairs({ 0xa8ea, 0xa8eb, 0xa8ec, 0xa8ed, 0xa8ee, 0xa909, 0xa8dd, 0xb921 }) do
        if mem:read_u8(a) ~= 0 then return end
    end
    if cases then set_case(); return end
    local floor = mem:read_u8(mem:read_u16(0xa8e8))
    for try = 1, 4000 do
        local c, level = 8 + rnd(columns - 16), rnd(2) * column // 2
        local r = 8 + rnd(column // 2 - 9)
        local at = 0xe800 + c * column + level + r
        if mem:read_u8(at) >> 1 < floor and mem:read_u8(at) > 0 and mem:read_u8(at - 1) >> 1 > floor + 12
            and mem:read_u8(at - 2) >> 1 > floor + 12 then
            w16(0xa90d, (c - 7) * 8 + rnd(8)); w16(0xa90b, (r - 7) * 16); mem:write_u8(0xa602, 0x70)
            mem:write_u8(0xa8da, level); mem:write_u8(0xa901, rnd(4) > 0 and 1 or 0); w16(0xa90f, 0)
            out:write("T\n")             -- the script moved the player: do not compare this pass
            break
        end
    end
end
taps[1] = mem:install_read_tap(0xb541, 0xb541, "pass", function(a, d)
    if cpu.state["PC"].value ~= 0xb541 then return end
    local t = manager.machine.time:as_double()
    if wild then wander() end
    map_changes()
    if first_stage == 6 then
        local t = {}
        for _, a in ipairs({ 0x7fe1, 0x7fe8, 0x7f2e, 0x7f2f, 0x7f48, 0x7f49, 0x7f5d, 0x7f5e, 0x7f72, 0x7f73, 0x7df6, 0x7e85, 0x7edf, 0xb74b, 0xb8e4, 0xba99, 0xba9e, 0x7fc4, 0x7fc9 }) do t[#t + 1] = hex(a, 1) end
        out:write("G ", table.concat(t), "\n")
    end
    if first_stage == 3 then out:write("H ", hex(0x78e0, 325), "\n") end
    out:write(("P %d %.4f %.4f %s %02x %04x %04x %02x %s\n"):format(n, t, t - last, hex(0xa600, 0x340), mem:read_u8(0xaee2), mem:read_u16(0xb290), mem:read_u16(0xb296), mem:read_u8(0xb5be),
        hex(0xfc9c, 1) .. hex(0x750e, 1) .. hex(0x7508, 1) .. hex(0x7b5a, 1) .. hex(0x90ce, 1) .. hex(0x90f5, 1) .. hex(0x7680, 1)
        .. hex(0xb6cd, 1) .. hex(0xad44, 1) .. hex(0x90f4, 1) .. hex(0xade0, 1) .. hex(0xb64a, 1) .. hex(0xb921, 1)))
    n, last = n + 1, t
    if n % 50 == 0 then out:flush() end
end)
taps[2] = mem:install_read_tap(0x6beb, 0x6beb, "stage", function(a, d)
    if stage and cpu.state["PC"].value == 0x6beb then mem:write_u8(0xa8d3, stage); stage = nil end
end)
-- the keys, when the player's routine starts to read them
taps[3] = mem:install_read_tap(0xac3c, 0xac3c, "keys", function(a, d)
    if cpu.state["PC"].value ~= 0xac3c then return end
    local io, k = cpu.spaces["io"], ""
    for _, r in ipairs({ { "O", 0xdffe, 2 }, { "P", 0xdffe, 1 }, { "Q", 0xfbfe, 1 }, { "A", 0xfdfe, 1 }, { "M", 0x7ffe, 4 } }) do
        if io:read_u8(r[2]) & r[3] == 0 then k = k .. r[1] end
    end
    out:write("K ", k, "-\n")
end)
-- G: what the last boss does.
-- H: the hooks and mines of stage 3, before the P of the same moment.
-- R: a value that the rules took from the R register, and the address after it
for _, a in ipairs({ 0x7415, 0x7b92, 0xb8db, 0x748c, 0x74a1, 0x7df2, 0x7e98, 0x7f4c, 0x7f61 }) do
    taps[#taps + 1] = mem:install_read_tap(a, a, "random", function(at, d)
        if cpu.state["PC"].value == at then out:write(("R %04x %02x\n"):format(at, cpu.state["A"].value)) end
    end)
end
