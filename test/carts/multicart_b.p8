pico-8 cartridge // http://www.pico-8.com
version 38
__lua__
-- part 2 of a multicart
function _init()
 b_ran=true
 b_saw=peek(0x8000)
 b_param=stat(6)
end
