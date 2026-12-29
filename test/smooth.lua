-- Plays scene RR_SCENE to its end and writes, at each frame, what the sprites
-- should show and what they do show. Endless energy.
local scene, seed = tonumber(os.getenv("RR_SCENE") or "0"), 7
local last, frames, most, held, bad, looked = 0, 0, 0, nil, 0, 0
local sets = { "", "O", "P", "O", "P", "A", "Q", "OQ", "PQ", " " }
local function random(n) seed = (seed * 1103515245 + 12345) & 0x7fffffff return (seed >> 8) % n end
return function()
    if F.t < 11 or held then return end
    local n = F.word("game", 11)
    if n == 0 then
        if last > 0 then return end
        F.put("game", scene, 0) F.put("game", 1, 21)
        F.keys(F.frame % 40 < 20 and (F.t < 13 and "1" or " ") or "")
        return
    end
    if last == 0 then late0 = F.word("frames_late") start = F.t end
    frames = frames + 1
    local c = F.get("view_count")
    if c > most then most = c F.say("most sprites %d in pass %d at %.1f", c, n, F.t) end
    -- in the frame after a pass, the last one still shows
    since = n == last and (since or 0) + 1 or 0
    if n > 20 and n % 11 == 0 and since == 1 then
        local function hex(b) return (b:gsub(".", function(c) return string.format("%02x", c:byte()) end)) end
        local d = F.m.devices[":sprites"].items
        local a, p = emu.item(d["0/:sprites:attr_ram"]), emu.item(d["0/:sprites:pattern_ram"])
        F.say("SPRITES %d %s %s %s %s %s", n, F.hex("things", 0, 352), F.hex("last", 0, 48), F.hex("game", 13, 2), hex(a:read_block(0, 128 * 8)), hex(p:read_block(0, 16384)))
    end
    if n ~= last then last = n if random(8) == 0 then F.keys(sets[random(#sets) + 1]) end end
    if F.get("game", 7) == 0 and F.get("game", 8) == 0 and F.get("game", 9) == 0 and F.get("game", 10) < 3 then
        F.say("scene %d: %d passes in %.2f s, %d frames, %d late, most sprites %d, missed %d", scene, n, F.t - start, frames, F.word("frames_late") - late0, most, F.get("view_missed"))
        held = true F.keys("")
    end
end
