-- The pages: own keys (Z X C V B), the icons, a life lost to hunger and one to
-- the Coyote, the ending and "game over".
local steps = { { 11.4, "2" }, { 11.8, "" }, { 12.4, "Z" }, { 12.7, "" }, { 13, "X" }, { 13.3, "" }, { 13.6, "C" }, { 13.9, "" }, { 14.2, "V" }, { 14.5, "" },
    { 14.8, "B" }, { 15.1, "" }, { 16, "1" }, { 16.4, "" }, { 30, "B" }, { 30.4, "" }, { 33, "B" }, { 33.4, "" } }
local at, done = 1, {}
local function once(t, f) if F.t >= t and not done[t] then done[t] = true f() end end
return function()
    while steps[at] and F.t >= steps[at][1] do F.keys(steps[at][2]) at = at + 1 end
    once(37, function() F.say("scene passes %d keys %s", F.word("game", 11), F.hex("control", 0, 6)) F.put("game", 0, 2) end)     -- hungry
    once(40, function() F.keys("B") end) once(40.4, function() F.keys("") F.put("game", 1, 0) end)
    once(43, function() F.keys("B") end) once(43.4, function() F.keys("") end)
    once(46, function() F.say("lives %d passes %d", F.get("game", 1), F.word("game", 11)) F.put("things", 0x70, 2 * 22 + 2) end)   -- he is here
    once(52, function() F.keys("B") end) once(52.4, function() F.keys("") end)
    once(55, function() F.keys("B") F.put("game", 7, 0) end) once(55.4, function() F.keys("") end)
    once(57, function() F.say("lives %d", F.get("game", 1)) for i, v in ipairs({ 0, 0, 0, 1 }) do F.put("game", v, 6 + i) end end)
    once(66, function() F.keys("B") end) once(66.4, function() F.keys("") end)
    once(68.5, function() F.keys("B") end) once(69, function() F.keys("") end)
end
