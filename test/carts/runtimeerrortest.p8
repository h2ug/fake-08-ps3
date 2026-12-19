pico-8 cartridge // http://www.pico-8.com
version 29
__lua__
-- errors on the third frame: fake-08 goes back to the cart
-- menu and shows the error there
frames = 0
function _update60()
	frames += 1
	if frames == 3 then
		local t = {}
		t.timer += 1
	end
end
