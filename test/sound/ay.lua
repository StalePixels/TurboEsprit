-- A probe for look.sh: a line for each change of a tone of the first AY chip: seconds, voice, period, loud.
dofile(os.getenv("TE_TESTS") .. "/play.lua")
local m = manager.machine
local io_ = m.devices[":maincpu"].spaces["io"]
local chip, reg, r = 0, 0, {}
local out = assert(io.open(os.getenv("TE_AY"), "w"))
out:setvbuf("line")
tap1 = io_:install_write_tap(0x0000, 0xffff, "ay", function(a, v)
    if a & 0xC002 == 0xC000 then
        if v >= 0xFC then chip = 255 - v else reg = v end
    elseif a & 0xC002 == 0x8000 and chip == 0 then
        r[reg] = v
        if reg == 8 or reg == 9 then
            local c = reg - 8
            out:write(string.format("%.3f %d %d %d\n", m.time:as_double(), c, (r[2 * c] or 0) + 256 * (r[2 * c + 1] or 0), v))
        end
    end
end)
