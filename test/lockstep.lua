-- Plays scene RR_SCENE with random keys, and writes each pass for lockstep.py.
-- RR_CHEAT=1: endless energy, so that the scene goes to its end.
local seed, scene, cheat = tonumber(os.getenv("RR_SEED") or "1"), tonumber(os.getenv("RR_SCENE") or "0"), tonumber(os.getenv("RR_CHEAT") or "0")
local last, sets = 0, { "", "O", "P", "O", "P", "A", "Q", "OQ", "PQ", " ", "O ", "P " }
local function random(n) seed = (seed * 1103515245 + 12345) & 0x7fffffff return (seed >> 8) % n end
return function()
    if F.t < 11 then return end
    local n = F.word("game", 11)
    if n == 0 then
        if last > 0 then return end
        F.put("game", scene, 0) F.put("game", cheat, 21)
        F.keys(F.frame % 40 < 20 and (F.t < 13 and "1" or " ") or "")
        return
    end
    if n == last then return end
    if last == 0 then F.say("SCENE %d 8 3 %d", scene, cheat) end
    last = n
    F.say("PASS %d %d %d %s %s", n, F.get("rule_noise"), F.get("pass_keys"), F.hex("things", 0, 352), F.hex("game", 2, 1) .. F.hex("game", 4, 3))
    if random(8) == 0 then F.keys(sets[random(#sets) + 1]) end
end
