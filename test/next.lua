-- Reads the program's variables by name, from the link map, and does what the
-- Lua code in RR_DO says at each frame. pinesy-harness runs it as a probe.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local out = assert(io.open(os.getenv("RR_LOG"), "w"))
-- a name of the link map to its place in RAM: main memory is pages 4 and 5 at
-- 0x8000, a bank is 16K at 0xC000, and an 8K page is one half of a bank
local address, place = {}, {}
for l in io.lines(os.getenv("RR_MAP")) do
    local n, a, rest = l:match("^_([%w_]+)%s+= %$(%x+)(.*)")
    if not n then n, a, rest = l:match("^%w+_c__([%w_]+)%s+= %$(%x+)(.*)") end      -- a static
    if n then
        a = tonumber(a, 16)
        address[n] = a & 0xFFFF
        local bank, half = rest:match("BANK_(%d+)_?([LH]?)")
        if bank then
            place[n] = 0x40000 + tonumber(bank) * 0x4000 + (half == "" and a & 0x3FFF or (a & 0x1FFF) + (half == "H" and 0x2000 or 0))
        elseif a & 0xFFFF >= 0x8000 and a & 0xFFFF < 0xC000 then
            place[n] = 0x40000 + (a & 0x7FFF) + 0x8000
        end
    end
end
local ram = emu.item(m.devices[":ram"].items["0/m_pointer"])
F = { t = 0, m = m, cpu = cpu, mem = mem, pinesy = pinesy, address = address, frame = 0 }
function F.at(n, o) return assert(place[n], n) + (o or 0) end
function F.bytes(n, o, len) return pinesy.ram_read(F.at(n, o), len) end
function F.get(n, o) return F.bytes(n, o, 1):byte() end
function F.word(n, o) local b = F.bytes(n, o, 2) return b:byte(1) + 256 * b:byte(2) end
function F.put(n, v, o) ram:write(F.at(n, o), v) end
function F.hex(n, o, len) return (F.bytes(n, o, len):gsub(".", function(c) return string.format("%02x", c:byte()) end)) end
-- F.keys("QP"): these keys are down until the next call
local held, field = {}, {}
for line, row in ipairs({ "^ZXCV", "ASDFG", "QWERT", "12345", "09876", "POIUY", "~LKJH", " $MNB" }) do
    for bit = 1, 5 do
        for _, f in pairs(m.ioport.ports[":LINE" .. line - 1].fields) do
            if f.mask == 1 << (bit - 1) then field[row:sub(bit, bit)] = f end
        end
    end
end
function F.keys(s)
    for _, f in ipairs(held) do f:clear_value() end
    held = {}
    for c in s:gmatch(".") do field[c]:set_value(1) held[#held + 1] = field[c] end
end
function F.say(...) out:write(string.format(...), "\n") out:flush() end
function F.type(s) pinesy.type(s) end
-- RR_DO is code, or @FILE: a file in test/ that returns a function
local code = os.getenv("RR_DO")
local act = code:sub(1, 1) == "@" and dofile(os.getenv("RR_DIR") .. "/test/" .. code:sub(2)) or assert(load(code))
notifier = emu.add_machine_frame_notifier(function()
    F.t = m.time:as_double()
    F.frame = F.frame + 1
    local ok, e = pcall(act)
    if not ok then F.say("ERR %s", e) act = function() end end
end)
