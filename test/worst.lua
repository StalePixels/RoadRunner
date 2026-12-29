-- The worst scene: all 14 places have the largest picture, and all move.
local scene, held, start = tonumber(os.getenv("RR_SCENE") or "7"), false, nil
return function()
    if F.t < 11 or held then return end
    local n = F.word("game", 11)
    if n == 0 then
        F.put("game", scene, 0) F.put("game", 1, 21)
        F.keys(F.frame % 40 < 20 and (F.t < 13 and "1" or " ") or "")
        return
    end
    F.keys("")
    if n > 60 and not start then start = { n = n, late = F.word("frames_late"), t = F.t } end
    for i = 2, 15 do
        local o = i * 22
        if F.get("things", o) & 1 == 0 or n < 60 then
            for k, v in ipairs({ 0xA1 | (i % 2) * 16, 6, 20 + i * 13, 32, (i * 29) % 100, 14, 0, 0x3A, 0x7D, 4, 0, 2 - i % 2, 0, 0, 0, 0, 0 }) do F.put("things", v, o + k - 1) end
        end
    end
    if n > 600 then
        held = true
        F.say("worst: scene %d, %d passes in %.2f s, %d late, sprites %d, missed %d", scene, n - start.n, F.t - start.t, F.word("frames_late") - start.late, F.get("view_count"), F.get("view_missed"))
    end
end
