#pragma once

#include <string>

#ifndef VER_STR
#define VER_STR "v0.0.0.0"
#endif


const char * fake08SettingsP8 = R"#(
pico-8 cartridge // http://www.pico-8.com
version 33
__lua__

--showpackinoptions = true

function _init()
	if not __getsetting then
		printh('not in fake-08 (or unimplemented...), stubbing get and set functions!')
		function __getsetting(sn)
			printh('trying to get setting ' .. sn)
			return 0
		end
		
		function __setsetting(sn,v)
			printh('trying to set setting ' .. sn .. ' to '..v)
		end
		
		function refreshcolors()
			pal(1, 1)
			pal(7, 7)
		end
		
	else
		function refreshcolors()
			pal(1, __getsetting('p8_bgcolor'))
			pal(7, __getsetting('p8_textcolor'))
		end
	end
	refreshcolors()
	
	settinglist = {'kbmode','resizekey','stretch','menustyle','bgcolor','cursorspeed','crt','showfps'}
	settings = {}
	for i,v in ipairs(settinglist) do
		settings[v] = __getsetting(v) + 1
	end
	
	list = {
		{name='input',ops = {
			{
				name = 'keyboard mode',
				vn = 'kbmode',
				ch ={'emoji','lowercase'}
			}
		}},
		{name='audio',ops = {
			
		}},
		{name='video',ops = {
			{
				name = 'enable resize hotkeys',
				vn = 'resizekey',
				ch ={'no','yes'}
			},
			{
				name = 'stretch mode',
				vn = 'stretch',
				ch ={'pixel perfect','pixel perfect stretch','stretch to fit','overflow stretch','alt screen pixel perfect','alt screen stretch'}
			}
		}},
		{name='menu',ops = {
			{
				name = 'menu style',
				vn = 'menustyle',
				ch ={'classic','visual'}
			},
			{
				name = 'bg color',
				vn = 'bgcolor',
				ch ={'gray','black','blue','green','purple','white'}
			}
		}}
	}
	
	
	-- right-stick cursor for mouse carts (ps3 only: elsewhere the host returns -1)
	if settings['cursorspeed'] > 0 then
		add(list[1].ops, {
			name = 'cursor speed',
			vn = 'cursorspeed',
			ch ={'very slow','slow','normal','fast','very fast'}
		})
	end
	
	-- crt filter (also r3) and picture size for crt tvs whose overscan hides the
	-- edges: ps3 only, elsewhere the host returns -1
	if settings['crt'] > 0 then
		add(list[3].ops, {
			name = 'crt filter (r3)',
			vn = 'crt',
			ch ={'off','on'}
		})
	end
	-- frames per second and how busy each frame is, in the top right corner
	if settings['showfps'] > 0 then
		add(list[3].ops, {
			name = 'show fps',
			vn = 'showfps',
			ch ={'off','on'}
		})
	end
	if __getsetting('screenw') > 0 then
		settings['screenw'] = __getsetting('screenw')
		settings['screenh'] = __getsetting('screenh')
		add(list[3].ops, {name='screen size (overscan)', edges=true, ops = {
			{name = 'width', vn = 'screenw', slider = {70,100}},
			{name = 'height', vn = 'screenh', slider = {70,100}}
		}})
	end
	
	if showpackinoptions then
		add(list,
			{name='pack-in carts',ops = {
				{
					name = 'install pack-in carts',
					func = function() __installpackins() end,
					ret = true
				},
				
				{name='credits',ops = {
					{name = 'buzzsaw cat by dps2004', ret = true},
					{name = '', ret = true},
				}}
			}}
			
			
		)
	
	end
	
	path = {}
	
	menuspace = 10
	indent = 10
	basex = 10
	basey = 20
	
	cursorpos = 1
	
	cpath = nil
	sectionname = nil
	numitems = nil
	inoption = false
	cvariable = nil
	cvalue = nil
	
	refreshinfo()
	
end
-->8

function refreshinfo()

	cpath = list
	sectionname = 'main'
	showedges = false
	local oldcpath = list
	local oldsectionname = 'main'
	for i,v in ipairs(path) do
		oldcpath = cpath
		oldsectionname = sectionname
		cpath = cpath[v]
		sectionname = cpath.name
		cvariable = cpath.vn
		cvalue = settings[cvariable]
		showedges = cpath.edges
		if cpath.ops then
			cpath = cpath.ops
			inoption = false
		end
		if cpath.ch then
			cpath = cpath.ch
			inoption = true
		end
		if cpath.func then
			cpath.func()
		end
		if cpath.ret then
		
			deli(path)
			cpath = oldcpath
			sectionname = oldsectionname
		end
	end

	numitems = #cpath + 1
end

function updatecursor()
	-- left / right move a slider (its value is the setting itself, not a choice index)
	local item = not inoption and cpath[cursorpos]
	if item and item.slider then
		local d = (btnp( ➡️ ) and 1 or 0) - (btnp( ⬅️ ) and 1 or 0)
		local v = mid(item.slider[1], settings[item.vn] + d, item.slider[2])
		if v != settings[item.vn] then
			settings[item.vn] = v
			__setsetting(item.vn, v)
		end
	end

	cursorpos -= 1
	if btnp( ⬆️ ) then
		cursorpos -= 1
	end
	if btnp( ⬇️ ) then
		cursorpos += 1
	end
	cursorpos = (cursorpos % numitems) + 1
	
	if btnp( ❎ ) or btnp ( 🅾️ ) then
		if cursorpos == numitems then -- back
			cursorpos = deli(path)
			if not cursorpos then
				--exit to bios
				__loaddefaultcart()
			end
		else
			if inoption then
				settings[cvariable] = cursorpos
				__setsetting(cvariable,cursorpos-1)
				if cvariable == 'bgcolor' then
					refreshcolors()
				end
			elseif not cpath[cursorpos].slider then
				add(path,cursorpos)
			end
		end
		refreshinfo()
	end
end

function _update60()
	-- r3 can switch the crt filter while this menu is open
	-- (every 15 frames: each __getsetting call writes to the log)
	crtpoll = ((crtpoll or 0) + 1) % 15
	if settings['crt'] > 0 and crtpoll == 0 then
		settings['crt'] = __getsetting('crt') + 1
		if cvariable == 'crt' and inoption then
			cvalue = settings['crt']
		end
	end
	
	updatecursor()
	
end
-->8

function drawitem(n,y,x)
	local yoffset = (menuspace*y)
	color(7)
	print(n,x,20+yoffset)
	color(6)
	line(4,22+yoffset,x-2,22+yoffset)
	line(4,22+yoffset,4,22)
	if cvalue == y then
		line(x,18+yoffset,x + (4 * #n) - 2,18+yoffset)
		line(x,26+yoffset,x + (4 * #n) - 2,26+yoffset)
	end
end

function drawslider(item,y)
	local lo,hi = item.slider[1],item.slider[2]
	local v = settings[item.vn]
	local ly = 22 + menuspace*y
	local x0,x1 = 50,94
	line(x0,ly,x1,ly,6)
	local kx = x0 + (v-lo)*(x1-x0)/(hi-lo)
	rectfill(kx-1,ly-2,kx+1,ly+2,7)
	print(v..'%',100,20+menuspace*y,7)
end

function drawcursor()
	if cursorpos then --unknown why this matters?
		spr(5,13,18+(menuspace*cursorpos),1,2)
	end
end

function _draw()
	cls()
	rectfill(0,0,128,128,1)
	spr(0,1,1,5,1)
	

	color(7)
	drawitem(sectionname,0,10)
	
	local lasti = 0
	if inoption then
		for i,v in ipairs(cpath) do
			drawitem(v,i,20)
			lasti = i
		end
	else
		for i,v in ipairs(cpath) do
			drawitem(v.name,i,20)
			if v.slider then
				drawslider(v,i)
			end
			lasti = i
		end
	end
	lasti += 1
	drawitem('back',lasti,20)
	drawcursor()
	if showedges then
		-- the picture's edges, to line them up with what the tv shows
		rect(0,0,127,127,8)
		print('⬅️➡️ to adjust',36,118,6)
	end
end
__gfx__
77777077777077007077777000000077770077771110000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77000077077077077077000000000770770770771771000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777077777077770077770077770770770777770117100000000000000000000000000000000000000000000000000000000000000000000000000000000000
77000077077077077077000000000770770770770001710000000000000000000000000000000000000000000000000000000000000000000000000000000000
77000077077077007077777000000777700777700000071000000000000000000000000000000000000000000000000000000000000000000000000000000000
00000000000000000000000000000000000000000001710000000000000000000000000000000000000000000000000000000000000000000000000000000000
00000000000000000000000000000000000000000117100000000000000000000000000000000000000000000000000000000000000000000000000000000000
00000000000000000000000000000000000000001771000000000000000000000000000000000000000000000000000000000000000000000000000000000000
00000000000000000000000000000000000000001110000000000000000000000000000000000000000000000000000000000000000000000000000000000000

)#";