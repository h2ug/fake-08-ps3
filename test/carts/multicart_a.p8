pico-8 cartridge // http://www.pico-8.com
version 38
__lua__
-- part 1 of a multicart: leaves data in upper memory, then loads part 2.
-- load() must not return, so the poke after it must never run.
function _init()
 poke(0x8000,42)
 load("multicart_b.p8",nil,"from a")
 poke(0x8001,99)
end
