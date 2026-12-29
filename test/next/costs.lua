-- A probe for look.sh: the time of the parts of a picture, in frames of the display. Drives as play.lua says.
-- TE_FROM, TE_TO: seconds from the first picture of a race. TE_PARTS "NAME ...": functions, without the underscore; the
-- time from the start of each to the start of the next one counts for it.
dofile(os.getenv("TE_TESTS") .. "/play.lua")
local m = manager.machine
local cpu = m.devices[":maincpu"]
local ops = cpu.spaces["opcodes"] or cpu.spaces["program"]
local A = {}
for l in io.lines(os.getenv("TE_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then A[n:sub(2)] = tonumber(a, 16) end
end
local names, sum, count, most = {}, {}, {}, {}
for n in (os.getenv("TE_PARTS") or "race_pass view_pass view_frame ground_all walls_all things_frame dash_frame picture_send"):gmatch("%S+") do
    if A[n] then names[#names + 1] = n sum[n], count[n], most[n] = 0, 0, 0 end
end
local from, to = tonumber(os.getenv("TE_FROM") or "4"), tonumber(os.getenv("TE_TO") or "9")
local mem = cpu.spaces["program"]
local last, since, zero
taps = {}
costs_sub = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if not zero then
        local n = mem:read_u16(A.pictures & 0xFFFF)
        local sp = cpu.state["SP"].value
        if t > 9 and sp > 0xBA00 and sp <= 0xBFE0 and n > 0 and n <= 20 then
            zero = t
            for _, n in ipairs(names) do
                local a = A[n] & 0xFFFF
                taps[#taps + 1] = ops:install_read_tap(a, a, n, function()
                    if A[n] > 0xFFFF and cpu.spaces["program"] then end
                    local now = m.time:as_double()
                    if last and now - zero > from and now - zero < to then
                        local d = (now - since) * 50
                        sum[last] = sum[last] + d count[last] = count[last] + 1
                        if d > most[last] then most[last] = d end
                    end
                    last, since = n, now
                end)
            end
        end
    elseif t - zero > to and not done then
        done = true
        for _, n in ipairs(names) do print(string.format("cost: %-14s %5.2f mean %5.2f most %4d times", n, sum[n] / math.max(1, count[n]), most[n], count[n])) end
    end
end)
