pico-8 cartridge // http://www.pico-8.com
version 29
__lua__
-- pico-8 memory is little-endian on every machine. checks the
-- bytes behind values fake-08 keeps in memory, so big-endian
-- hosts (ps3) can run it too: fails are counted at 0x9000.
fails = 0
msgs = {}
function check(name, got, want)
	if got != want then
		fails += 1
		add(msgs, name .. ": " .. tostr(got, true))
	end
end

-- camera at 0x5f28 (celeste classic 2 reads it with peek2)
camera(0x1234, -3)
check("cam x lo", peek(0x5f28), 0x34)
check("cam x hi", peek(0x5f29), 0x12)
check("cam x", peek2(0x5f28), 0x1234)
check("cam y", peek2(0x5f2a), -3)
check("cam %", %0x5f28, 0x1234)
poke2(0x5f28, 40)
local cx = camera()
check("cam poked", cx, 40)
camera()

-- line end point at 0x5f3c
line(3, 4, 0x123, -20)
check("line x", peek2(0x5f3c), 0x123)
check("line x lo", peek(0x5f3c), 0x23)
check("line y", peek2(0x5f3e), -20)

-- fill pattern at 0x5f31
fillp(0x1234)
check("fillp lo", peek(0x5f31), 0x34)
check("fillp hi", peek(0x5f32), 0x12)
fillp()

-- rng state at 0x5f44: same bytes as a little-endian pc
srand(42)
rng0 = peek4(0x5f44)
rng1 = peek4(0x5f48)
-- values from fake-08 on a little-endian pc
check("rng 0", rng0, 0x7c93.36ed)
check("rng 1", rng1, 0xb594.6865)
local r = rnd()
srand(7)
poke4(0x5f44, rng0, rng1)
check("rng restored", rnd(), r)

-- poke4 / $ / peek of general memory
poke4(0x4300, 0x1234.5678)
check("poke4 b0", peek(0x4300), 0x78)
check("poke4 b3", peek(0x4303), 0x12)
check("$", $0x4300, 0x1234.5678)
check("peek2", peek2(0x4302), 0x1234)
poke2(0x4310, 0x1234)
check("poke2 b0", peek(0x4310), 0x34)

-- several values at once: 2 and 4 bytes apart
poke2(0x4320, 0x1111, 0x2222)
check("poke2 2nd", peek2(0x4322), 0x2222)
local a, b = peek2(0x4320, 2)
check("peek2 n", b, 0x2222)
poke4(0x4330, 1.5, 2.5)
check("poke4 2nd", $0x4334, 2.5)
local c, d = peek4(0x4330, 2)
check("peek4 n", d, 2.5)

-- cart data
dset(1, 0x1234.5678)
check("dset b0", peek(0x5e04), 0x78)
check("dget", dget(1), 0x1234.5678)

-- numbers
check("tostr hex", tostr(0x1234.5678, true), "0x1234.5678")
check("tonum hex", tonum("0x1234.5678"), 0x1234.5678)
check(">>>", -1 >>> 16, 0x0000.ffff)
check("rotl", rotl(0x1234, 4), 0x2340.0001)

poke(0x9000, fails)

function _draw()
	cls(fails == 0 and 3 or 8)
	print(fails == 0 and "byte order ok" or fails .. " failed", 4, 4, 7)
	for i, m in ipairs(msgs) do
		print(m, 4, 6 + i * 7, 7)
	end
end
