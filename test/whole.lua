-- A whole game as a player has it: the menu, all 8 scenes, the scene after each
-- run, the end, and the title again. Endless energy, and a short clock.
-- It writes each page and scene that it sees.
local seen, tries, said = {}, 0, {}
local function say(s) if said[#said] ~= s then said[#said + 1] = s F.say("%6.1f %s", F.t, s) end end
local function map(row, from, n)          -- a row of the tilemap as text
    local b = F.pinesy.ram_read(0x40000 + 11 * 0x2000 + ((row + 4) * 40 + from + 4) * 2, n * 2)
    local t = {}
    for i = 1, n do local c = b:byte(i * 2 - 1) t[i] = c >= 33 and c < 127 and string.char(c) or " " end
    return (table.concat(t):gsub("%s+", " "))
end
local scene, passes = -1, 0
return function()
    if F.t < 11 then return end
    if F.frame % 5 ~= 0 then return end
    local n, s = F.word("game", 11), F.get("game", 0)
    F.put("game", 1, 21)
    if n ~= passes and n > 0 then
        passes = n
        if s ~= scene and n > 0 then scene = s say("play scene " .. s) end
        if n % 40 < 5 and F.get("game", 8) > 0 then F.put("game", 0, 8) F.put("game", 5, 9) end      -- 5 seconds left
        F.keys("")
        return
    end
    local text = ""
    for row = 0, 23 do local t = map(row, 0, 32) if #t > 2 then text = text .. t .. "|" end end
    if #text > 6 and text:match("%u%u%u") and not text:match("TIME") then
        local key = text:sub(1, 70)
        if not seen[key] then seen[key] = true say("page " .. #text .. " letters, scene " .. s) end
    end
    F.keys(F.frame % 60 < 20 and (F.t < 14 and "1" or " ") or "")
end
