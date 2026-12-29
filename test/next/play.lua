-- A probe for look.sh. TE_KEYS "TIME,KEY,LENGTH;..." presses keys, TE_SHOTS "TIME ..." takes pictures,
-- TE_POKES "TIME,NAME,OFFSET,VALUE;..." writes bytes, TE_READ "NAME,LENGTH;..." prints variables each second.
-- Times are seconds from when the program counts its frames, or from the start with TE_ZERO=0.
io.stdout:setvbuf("line")
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local A = {}
for l in io.lines(os.getenv("TE_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then A[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
local ROWS = { Q = { 2, 1 }, W = { 2, 2 }, E = { 2, 4 }, R = { 2, 8 }, T = { 2, 16 }, A = { 1, 1 }, S = { 1, 2 }, D = { 1, 4 }, J = { 6, 8 }, K = { 6, 4 },
    L = { 6, 2 }, M = { 7, 4 }, O = { 5, 2 }, P = { 5, 1 }, N = { 7, 8 }, B = { 7, 16 },
    ["1"] = { 3, 1 }, ["2"] = { 3, 2 }, ["3"] = { 3, 4 }, ["4"] = { 3, 8 }, ["5"] = { 3, 16 }, ["6"] = { 4, 16 }, ["7"] = { 4, 8 }, ["8"] = { 4, 4 },
    ["9"] = { 4, 2 }, ["0"] = { 4, 1 }, SPACE = { 7, 1 }, ENTER = { 6, 1 } }
local fields = {}
for k, v in pairs(ROWS) do
    for tag, port in pairs(m.ioport.ports) do
        if tag:match("LINE" .. v[1] .. "$") then
            for _, f in pairs(port.fields) do if f.mask == v[2] then fields[k] = f end end
        end
    end
end
-- The first joystick: JU, JD, JL, JR and JF.
for _, port in pairs(m.ioport.ports) do
    for name, f in pairs(port.fields) do
        local k = ({ Up = "JU", Down = "JD", Left = "JL", Right = "JR", B = "JF" })[name:match("^Joystick %(L%) (%w+)") or ""]
        if k then fields[k] = f end
    end
end
local function key(k, down) if down then fields[k]:set_value(1) else fields[k]:clear_value() end end
local keys, shots, pokes, reads = {}, {}, {}, {}
for t, k, d in (os.getenv("TE_KEYS") or ""):gmatch("([%d%.]+),(%w+),([%d%.]+)") do keys[#keys + 1] = { tonumber(t), k, tonumber(d) } end
for t in (os.getenv("TE_SHOTS") or ""):gmatch("[%d%.]+") do shots[#shots + 1] = tonumber(t) end
for t, n, o, v in (os.getenv("TE_POKES") or ""):gmatch("([%d%.]+),([%w_]+),(%d+),(%d+)") do pokes[#pokes + 1] = { tonumber(t), n, tonumber(o), tonumber(v) } end
for n, l in (os.getenv("TE_READ") or ""):gmatch("([%w_]+),(%d+)") do reads[#reads + 1] = { n, tonumber(l) } end
local base = os.getenv("TE_ZERO") and 0 or nil
local last
play_sub = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if not base then
        if t < 9 or not A.pictures then return end
        local sp = cpu.state["SP"].value
        if sp < 0xBA00 or sp > 0xBFE0 then return end
        local n = mem:read_u8(A.frames)
        counted = n == ((was or 0) + 1) & 255 and (counted or 0) + 1 or 0
        was = n
        if counted < 5 then return end
        base = t print("play: runs at", t)
    end
    t = t - base
    for _, k in ipairs(keys) do
        if t >= k[1] and t < k[1] + k[3] then key(k[2], true) k[4] = true elseif k[4] and t >= k[1] + k[3] then key(k[2], false) k[4] = nil end
    end
    for _, p in ipairs(pokes) do if t >= p[1] and not p[5] then p[5] = true mem:write_u8(A[p[2]] + p[3], p[4]) end end
    for i = #shots, 1, -1 do if t >= shots[i] then table.remove(shots, i) m.video:snapshot() print("shot", t) end end
    if math.floor(t) ~= last then
        last = math.floor(t)
        local s = string.format("play: %d pc %04x sp %04x pictures %d passes %d", last, cpu.state["PC"].value, cpu.state["SP"].value, mem:read_u16(A.pictures), mem:read_u16(A.passes))
        for _, r in ipairs(reads) do
            s = s .. " " .. r[1]
            for i = 0, r[2] - 1 do s = s .. string.format(" %02x", mem:read_u8(A[r[1]] + i)) end
        end
        print(s)
    end
end)
