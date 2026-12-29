-- Writes what goes to the AY chips, one line for each chip and tick: for chips.py.
local chip, reg, ay, n = 0, 0, { [0] = {}, {}, {} }, 0
taps = taps or {}
local io = F.cpu.spaces["io"]
local plan = tonumber(os.getenv("RR_SCENE") or "0")
taps[1] = io:install_write_tap(0xFFFD, 0xFFFD, "select", function(a, v)
    if v >= 0xFC then chip = 0xFF - v else reg = v end
end)
taps[2] = io:install_write_tap(0xBFFD, 0xBFFD, "data", function(a, v)
    ay[chip][reg] = v
    if reg == 10 and F.t > 11 then
        local t = {} for i = 0, 10 do t[#t + 1] = string.format("%02x", ay[chip][i] or 0) end
        F.say("AY %d %.4f %s", chip, m and 0 or F.m.time:as_double(), table.concat(t))
    end
end)
return function()
    if F.t < 11 then return end
    F.keys(F.t < 13 and F.frame % 40 < 20 and "1" or F.t > 45 and F.frame % 40 < 20 and " " or "")
end
