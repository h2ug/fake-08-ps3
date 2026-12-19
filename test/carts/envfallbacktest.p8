pico-8 cartridge // http://www.pico-8.com
version 29
__lua__
-- a missing field of an ordinary table is nil, even when a
-- global of that name exists (celeste classic 2 crashed when
-- berry.collected came back as its global collected table).
-- names read through a replaced _ENV still find the globals.
collected = {}
fails = 0
msgs = {}
function check(name, ok)
	if not ok then
		fails += 1
		add(msgs, name)
	end
end

local t = {}
check("plain table", t.collected == nil)
check("plain table, api name", t.spr == nil and t.t == nil)
local function upvalue_table() return t.collected end
check("upvalue table", upvalue_table() == nil)
obj = setmetatable({}, {__index = function(self, k) return nil end})
check("__index nil", obj.collected == nil)

-- local _ENV: globals are still found
bullet = {x = 3}
function with_local_env()
	local _ENV = bullet
	return x == 3 and collected ~= nil and type(add) == "function"
end
check("local _ENV", with_local_env())

-- _ENV assigned (ex-terra)
function with_upvalue_env()
	local g = _ENV
	_ENV = bullet
	local ok = x == 3 and collected ~= nil
	_ENV = g
	return ok
end
check("_ENV =", with_upvalue_env())

-- _ENV as a parameter (shrinko8 output) and as a loop variable
function with_env_param(p, _ENV)
	return x == 3 and collected ~= nil and p == 1
end
check("_ENV param", with_env_param(1, bullet))
local seen = 0
for _ENV in all({bullet}) do
	if (x == 3 and collected ~= nil) seen += 1
end
check("for _ENV", seen == 1)

function _draw()
	cls(fails == 0 and 3 or 8)
	print(fails == 0 and "env fallback ok" or fails .. " failed", 4, 4, 7)
	for i, m in ipairs(msgs) do
		print(m, 4, 6 + i * 7, 7)
	end
end
