pico-8 cartridge // http://www.pico-8.com
version 29
__lua__
-- like picohot: 0x5f30 every frame, start opens the menu through extcmd
updates = 0
cart_saw_start = 0
function _update60()
	poke(0x5f30, 1)
	updates += 1
	if btnp(6) then
		cart_saw_start += 1
		if (use_extcmd) extcmd("pause")
	end
end
function _draw()
	cls(1)
end
