#pragma once

#include <string>

#ifndef VER_STR
#define VER_STR "v0.0.0.0"
#endif

//from PicoLove api.lua
//this shouldn't really count as the bios
//this is the cart loader cart

const char * fake08DefaultCart = R"#(
pico-8 cartridge // http://www.pico-8.com
version 35
__lua__
--all themes

--start customizable per platform
cartpath = "sdmc:/p8carts/"
selectbtn = "a"
pausebtn = "start"
versionstr = ")#" VER_STR  R"#("
exitbtn = "l + r"
sizebtn = "select to cycle screen sizes"
switchbtn = ""
--end customizable per platform

darkenpal = {0,0,1,1,5,5,13,5,5,13,13,13,1,13,13}
darkenpal[0] = 0

-- pico8-compatible helper to find last occurrence of a character
function findlastchar(s, c)
	local lastidx = nil
	for i = 1, #s do
		if sub(s, i, i) == c then
			lastidx = i
		end
	end
	return lastidx
end
-->8
--classic

function classic_init()

	carts={}
	numcarts = 0
	dirs={}
	numdirs = 0
	currentdirname = ""
	
	if __getsetting then
			pal(1, __getsetting('p8_bgcolor'))
			pal(7, __getsetting('p8_textcolor'))
	else
		carts = {'cart1.p8','cart2.p8.png','thirdcart.p8'}
		numcarts = 3
	end
	
	
	cidx=0  -- cart index (left/right)
	didx=0  -- dir index (up/down): 0=pwd, 1=cd .., 2+=dirs
	mode=0  -- 0=cart mode, 1=dir mode
	carttoload = ""
	t=0
	linebuffer=""
	
	bgcolor=1
	runcmd=false
	cdcmd=false

	if __listcarts then
		carts = __listcarts()
		numcarts = #carts
	end
	
	if __listdirs then
		dirs = __listdirs()
		numdirs = #dirs
	end
	
	-- get current directory name (just the last component)
	if __pwd then
		local fullpath = __pwd()
		local lastslash = findlastchar(fullpath, "/")
		if lastslash then
			currentdirname = sub(fullpath, lastslash + 1)
		else
			currentdirname = fullpath
		end
	end

	if __getbioserror then
		linebuffer = __getbioserror()
	end
end

function classic_refreshlists()
	if __listcarts then
		carts = __listcarts()
		numcarts = #carts
	end
	if __listdirs then
		dirs = __listdirs()
		numdirs = #dirs
	end
	-- refresh current directory name
	if __pwd then
		local fullpath = __pwd()
		local lastslash = findlastchar(fullpath, "/")
		if lastslash then
			currentdirname = sub(fullpath, lastslash + 1)
		else
			currentdirname = fullpath
		end
	end
	cidx = 0
	didx = 0
end

function classic_update()
	t+=1
	
	-- left/right: navigate carts
	if btnp(1) then
		mode = 0
		cidx = min((cidx + 1), numcarts)
	end
	if btnp(0) then
		mode = 0
		cidx = max((cidx - 1), 1)
	end
	
	-- up/down: navigate directories
	if btnp(2) then
		mode = 1
		didx = max((didx - 1), 0)
	end
	if btnp(3) then
		mode = 1
		didx = min((didx + 1), numdirs + 1)
		-- +1 because: 0=pwd, 1=cd .., 2+ = actual dirs
	end

	if btnp(4) then
		linebuffer = ""
	end
	if btnp(5) then
		linebuffer = ""
		if mode == 0 then
			runcmd = true
		else
			cdcmd = true
		end
	end
	
	-- update linebuffer based on mode
	if mode == 0 then
		-- cart mode
		if cidx > 0 and cidx <= numcarts then
			carttoload = carts[cidx]
			local lastslashidx = findlastchar(carttoload, "/")
			local dispstr = carttoload
			if lastslashidx ~= nil and lastslashidx > 0 then
				dispstr = sub(dispstr, lastslashidx + 1)
			end
			linebuffer = "load " .. dispstr
		else
			carttoload = ""
			if numcarts < 1 then
				linebuffer = "(no carts in directory)"
			end
		end
	else
		-- dir mode
		if didx == 0 then
			if __pwd then
				linebuffer = "pwd: " .. __pwd()
			else
				linebuffer = "pwd"
			end
		elseif didx == 1 then
			linebuffer = "cd .."
		else
			local dirIdx = didx - 1
			if dirIdx <= numdirs then
				linebuffer = "cd " .. dirs[dirIdx]
			end
		end
	end
	
	if runcmd then
		runcmd = false
		if load and carttoload then
			load(carttoload)
		end
	end
	
	if cdcmd then
		cdcmd = false
		if didx == 0 then
			-- pwd: just show, do nothing
		elseif didx == 1 then
			-- cd ..
			if __cd then
				__cd("..")
				classic_refreshlists()
			end
		else
			local dirIdx = didx - 1
			if dirIdx <= numdirs and __cd then
				__cd(dirs[dirIdx])
				classic_refreshlists()
			end
		end
		mode = 0
		linebuffer = ""
	end
		
end

function classic_draw()
	cls()
	rectfill(0,0,128,128,bgcolor)
	spr(128, 1, 5, 6, 1)
	color(7)
	cursor(0, 6*3)
	print("welcome to fake-08")
	print("a homebrew pico-8 emulator")
	print("currently in alpha (" .. versionstr .. ")")
	print("")
	print("dir: " .. currentdirname)
	print("⬅️➡️ load carts (" .. numcarts .. " found)")
	print("⬆️⬇️ cd dirs (" .. numdirs .. " found)")
	print("🅾️ (" .. selectbtn .. ") to execute")
	print(exitbtn .. " to exit")
	if switchbtn != "" then
		print(switchbtn .. " for the visual menu")
	else
		print("")
	end
	-- 18 pixels from cursor() call, then 
	-- 24 more from 4 print calls
	linenum=84


	rectfill(0, linenum, 128, linenum+5, bgcolor)
	color(7)
	print("> "..linebuffer, 0, linenum)
	if t%30<15 then
		rectfill((#linebuffer+2)*4, linenum, (#linebuffer+2)*4+3, linenum+4, 8)
	end
end

-->8
--fancy

function fancy_init()
	carts={}
	numcarts = 0
	
	showerror = false
	bioserror = ''
	errortable = {'error! press ❎ to close.'}
	if __getbioserror then
		bioserror = __getbioserror()
	end
	
	if bioserror != '' then
		showerror = true
		while true do
			if #bioserror >= 26 then
				add(errortable,sub(bioserror,1,26))
				bioserror = sub(bioserror,27,-1)
			else
				add(errortable,bioserror)
				break
			end
		end
	end
	
	if __getsetting then
			bgcolor = __getsetting('p8_bgcolor')
			textcolor = __getsetting('p8_textcolor')
	else
		bgcolor=1
		textcolor = 7
	end
	
	
	cidx=0
	carttoload = ""
	t=0
	linebuffer=""
	
	
	runcmd=false
	
	cpos = 0
	dcpos = 0
	loadedimages = {}
	if __listcarts then
		cartnames = __listcarts()
		numcarts = #cartnames
	else
		--cartnames = {'cart1.p8','cart2.p8.png','thirdcart.p8','cart4.p8','5cart.p8','c6.p8','theseventhcart.p8.png'}
		cartnames = {}
		numcarts = #cartnames
	end
	
	loading = true
	
	loadtotal = #cartnames
	loadnumber = 1
	

	


end

function fancy_updatecarts()
	for i,v in ipairs(carts) do
		if v.id >= cpos -1 and v.id <= cpos+1 then
			v.visible = true
			
			if loadedimages[v.sprite] ~= v.name then
				loadedimages[v.sprite] = v.name
				if __loadlabel then
					__loadlabel(v.name,true,v.sprite*16)
				end
			end
		
		else
			v.visible = false
		end
		if v.id == cpos then
			carttoload = v.name
		end
	end
end

function fancy_update()
	if not loading then
		if showerror then
			if btnp(❎) then
				showerror = false
			end
		elseif #carts > 0 then
			if btnp(➡️) then
				cpos = (cpos + 1)%numcarts
				fancy_updatecarts()
			end
			if btnp(⬅️) then
				cpos = (cpos - 1)%numcarts
				fancy_updatecarts()
			end
			dcpos = (cpos*0.5 + dcpos*1.5) / 2
			
			if btnp(❎) then
				if load and carttoload then
					load(carttoload)
				end
			end
		end
	else
		
		
		local i = loadnumber
		local v = cartnames[i]
		if loadnumber <= loadtotal then
			local newcart = {}
			newcart.name = v
			newcart.id = i - 1
			newcart.sprite = newcart.id%4
			newcart.text = {"a","e"}
			
			if __getlualine then
				local l = __getlualine(v,0)
				if sub(l,1,2) == '--' then
					l = sub(l,3,#l)
					if sub(l,1,1) == ' ' then
						l = sub(l,2,#l)
					end
					newcart.text[2] = l
					newcart.text[1] = v
				else
					newcart.text[1] = v
					newcart.text[2] = ''
				end
			else
				newcart.text[1] = v
				newcart.text[2] = 'name'
			end
			printh(newcart.text[1])
			
			add(carts,newcart)
			
			loadnumber += 1
		else
			fancy_updatecarts()
			loading = false
		end
		
	end
	
end

function fancy_drawcart(v)
	local cartx = (v.id-dcpos+1)*44+4
	local carty = 60
	local textx = cartx +16
	local texty = -6
	carty+= sin((v.id-dcpos+1)/4)*10
	texty-= sin((v.id-dcpos+1)/4)*24
	
	for li = 1,2 do
		local drawline = true
		if li == 2 then
			if v.text[1] == v.text[2] then
				drawline = false
			end
		end
		
		if drawline then
			print(v.text[li],textx-(#v.text[li])*2,texty+ li*8,textcolor)
		end
		
	end
	
	--base
	rectfill(cartx - 4,
	carty-6,
	cartx+35,
	carty+42,
	5)
	line(cartx-4,carty+43,cartx+34,carty+43,5)
	line(cartx-4,carty+44,cartx+33,carty+44,5)
	
	--border
	line(cartx-4,carty-7,cartx+35,carty-7,0)
	line(cartx-5,carty-6,cartx-5,carty+44,0)
	line(cartx+36,carty-6,cartx+36,carty+42,0)
	line(cartx+34,carty+44,cartx+36,carty+42,0)
	line(cartx-4,carty+45,cartx+33,carty+45,0)
	
	--label
	rect(cartx-1,carty-1,cartx+32,carty+32,0)
	spr(v.sprite*4,
		cartx,
		carty,
	4,4)
	
	--bottom label
	rect(cartx-1,carty+35,cartx+32,carty+42,0)
	line(cartx+1,carty+37,cartx+#v.name,carty+37,7)
	line(cartx+1,carty+39,cartx+(#v.name*3)%20+2,carty+39,7)
	
	line(cartx+1,carty+41,cartx+10,carty+41,6)
	--markings
	line(cartx-1,carty-3,cartx+2,carty-3,7)
	pset(cartx+4,carty-4,7)
	line(cartx+20,carty-4,cartx+32,carty-4,6)

	
end

function fancydrawmain()
	rectfill(0,0,128,128,bgcolor)
	if not loading then
		if #carts > 0 then
			for i,v in ipairs(carts) do
				fancy_drawcart(v)
			end
			--rect(44,44,83,83,7)
			--print(carts[cpos+1].name,0,0,textcolor)
			rect(0,120,127,127,textcolor)
			
			local barx = dcpos/(numcarts-1)*128-3
			print('◆',barx,121,textcolor)
			print('◆',barx,122,textcolor)
		else
			print('no carts found!',34,50,textcolor)
			local loctext = "place p8 carts in " .. cartpath
			print(loctext,64-(#loctext)*2,60,textcolor)
		end
	else
		color(textcolor)
		print('loading carts',37,50)
		local lstr = loadnumber .. ' / ' .. loadtotal
		print(lstr,64 - (#lstr*2),60)
	end
end


function fancy_draw()
	cls()
	clip()
	pal()
	palt(0,false)
	fancydrawmain()
	
	
	
	if showerror then
		rect(9,9,118,118,7)
		pal(darkenpal)
		clip(10,10,108,108)
		fancydrawmain()
		pal()
		for i,v in ipairs(errortable) do
			print(v,12,i*8+4,7)
		end
		
		
	end
end


-->8
--list

function list_init()
	carts={}
	numcarts = 0
	
	showerror = false
	bioserror = ''
	errortable = {'error! press ❎ to close.'}
	if __getbioserror then
		bioserror = __getbioserror()
	end
	
	if bioserror != '' then
		showerror = true
		while true do
			if #bioserror >= 26 then
				add(errortable,sub(bioserror,1,26))
				bioserror = sub(bioserror,27,-1)
			else
				add(errortable,bioserror)
				break
			end
		end
	end
	
	if __getsetting then
			bgcolor = __getsetting('p8_bgcolor')
			textcolor = __getsetting('p8_textcolor')
	else
		bgcolor=1
		textcolor = 7
	end
	
	if bgcolor == 1 or bgcolor == 0 then
		bgcolor = 13
	end
	
	
	cidx=0
	carttoload = ""
	t=0
	linebuffer=""
	
	
	runcmd=false
	
	cpos = 0
	dcpos = 0
	
	if __listcarts then
		cartnames = __listcarts()
		numcarts = #cartnames
	else
		--cartnames = {'cart1.p8','cart2.p8.png','thirdcart.p8','cart4.p8','5cart.p8','c6.p8','theseventhcart.p8.png'}
		cartnames = {}
		numcarts = #cartnames
	end
	
	loading = true
	
	loadtotal = #cartnames
	loadnumber = 1
	

	


end

function list_updatecarts()
	for i,v in ipairs(carts) do
		if v.id == cpos and not v.visible then
			v.visible = true
			
			if __loadlabel then
				__loadlabel(v.name,false,0)
			end
		
		else
			v.visible = false
		end
		if v.id == cpos then
			carttoload = v.name
		end
	end
end

function list_update()
	if not loading then
		if showerror then
			if btnp(❎) then
				showerror = false
			end
		elseif #carts > 0 then
			if btnp(⬇️) then
				cpos = (cpos + 1)%numcarts
				list_updatecarts()
			end
			if btnp(⬆️) then
				cpos = (cpos - 1)%numcarts
				list_updatecarts()
			end
			if btnp(⬅️) then
				cpos = (cpos - 7)%numcarts
				list_updatecarts()
			end
			if btnp(➡️) then
				cpos = (cpos + 7)%numcarts
				list_updatecarts()
			end
			dcpos = (cpos*0.5 + dcpos*1.5) / 2
			
			if btnp(❎) then
				if load and carttoload then
					load(carttoload)
				end
			end
		end
	else
		
		
		local i = loadnumber
		local v = cartnames[i]
		if loadnumber <= loadtotal then
			local newcart = {}
			newcart.name = v
			newcart.id = i - 1
			newcart.sprite = newcart.id%4
			newcart.text = {"a","e"}
			newcart.visible = false
			
			if __getlualine then
				local l = __getlualine(v,0)
				if sub(l,1,2) == '--' then
					l = sub(l,3,#l)
					if sub(l,1,1) == ' ' then
						l = sub(l,2,#l)
					end
					newcart.text[2] = l
					newcart.text[1] = v
				else
					newcart.text[1] = v
					newcart.text[2] = ''
				end
			else
				newcart.text[1] = v
				newcart.text[2] = 'name'
			end
			
			add(carts,newcart)
			
			loadnumber += 1
		else
			list_updatecarts()
			loading = false
		end
		
	end
	
end



function listdrawbg()
	rectfill(0,0,128,128,bgcolor)
	spr(0,0,0,16,16)
	clip(10,72,108,56)
	pal(darkenpal)
	spr(0,0,0,16,16)
	pal()
end


function list_draw()
	cls()
	
	
	
	
	if not loading then
		clip()
		pal()
		palt(0,false)
		listdrawbg()
		if showerror then
			rect(9,9,118,118,7)
			pal(darkenpal)
			clip(10,10,108,108)
			spr(0,0,0,16,16)
			pal()
			for i,v in ipairs(errortable) do
				print(v,12,i*8+4,7)
			end
			
			
		else
			print(cartpath,12,74,7)
			line(12,81,116,81,6)
			
			
			if #carts > 0 then
				clip(12,82,106,46)
				for i,v in ipairs(carts) do
					local drawpos = (i - 1 - dcpos)*7+0.5
					if cpos + 1 == i then
						
						local hoffset = 16 + #v.text[1]*4
						
						rectfill(12,99 + drawpos,hoffset,105+drawpos,bgcolor)
						
						rectfill(hoffset,99+drawpos,hoffset + (#v.text[2])*4+6,105+drawpos,textcolor)
						
						print(v.text[2],hoffset+4,100+drawpos,bgcolor)
						
						rect(0,98+drawpos,128,106+drawpos,0)
						
						color(textcolor)
					else
						color(7)
					end
					print(v.text[1],13,100+drawpos)
				end
			else
				print('no carts found!',14,86,7)
			end
		end
	else
		rectfill(0,0,128,128,bgcolor)
		color(textcolor)
		print('loading carts',37,50)
		local lstr = loadnumber .. ' / ' .. loadtotal
		print(lstr,64 - (#lstr*2),60)
	end
end


-->8
--visual
-- cart browser with labels: a carousel of cartridges, made for a tv and a pad.
-- labels come from __cartinfo, halved to 64x64 and kept in upper memory:
-- 16 slots = 4 sheets (0x8000 + sheet*0x2000) of 4 quadrants each.

vrainbow = {8,9,10,11,12,14}
vnolabel = {8,9,11,12,13,14,2,3}

function vstripext(s)
	for e in all({".p8.png",".p8",".png"}) do
		if #s > #e and sub(s,#s-#e+1) == e then
			return sub(s,1,#s-#e)
		end
	end
	return s
end

-- "dragonxvi_fnaf-0.p8.png" -> "dragonxvi fnaf" (bbs carts end in -<version>)
function vnicename(s)
	s = vstripext(s)
	local i = #s
	while i > 1 and ord(s,i) >= 48 and ord(s,i) <= 57 do i -= 1 end
	if i < #s and sub(s,i,i) == "-" then s = sub(s,1,i-1) end
	local o = ""
	for k = 1,#s do
		local ch = sub(s,k,k)
		o = o .. (ch == "_" and " " or ch)
	end
	return o
end

-- "~celeste~" -> "celeste"
function vtrimdeco(s)
	local deco = "~*=#-_ "
	local function isdeco(ch)
		for k = 1,#deco do if sub(deco,k,k) == ch then return true end end
		return false
	end
	while #s > 0 and isdeco(sub(s,1,1)) do s = sub(s,2) end
	while #s > 0 and isdeco(sub(s,#s)) do s = sub(s,1,#s-1) end
	return s
end

function vtextw(s)
	local w = 0
	for i = 1,#s do
		if ord(s,i) >= 128 then w += 8 else w += 4 end
	end
	return w
end

function vcartroot()
	local r = cartpath
	if sub(r,#r) == "/" then r = sub(r,1,#r-1) end
	return r
end

function visual_init()
	vt = 0
	vpop = 0
	vnudge = 0
	vintro = 1
	vlaunch = 0
	vlaunchitem = nil
	vparts = {}
	vtitlet = 0
	vbioserror = ""
	if __getbioserror then vbioserror = __getbioserror() end
	local last = ""
	if __biosstate then last = __biosstate() end
	visual_refresh(last)
end

-- rebuild the item list for the current folder, cursor on the item called selname
function visual_refresh(selname)
	vitems = {}
	vslotowner = {}
	vdirname = "carts"
	vatroot = true
	if __pwd then
		local p = __pwd()
		local ls = findlastchar(p,"/")
		vdirname = ls and sub(p,ls+1) or p
		vatroot = (p == vcartroot())
	end

	if not vatroot then
		add(vitems,{kind="up",name="..",title="back",author="up one folder"})
	end
	local ds = {}
	if __listdirs then ds = __listdirs() end
	local cs = {}
	if __listcarts then cs = __listcarts() end
	vsort(ds)
	vsort(cs)
	for d in all(ds) do
		add(vitems,{kind="dir",name=d,title=d,author="folder"})
	end
	local firstcart = nil
	for c in all(cs) do
		add(vitems,{kind="cart",name=c,title=vnicename(c),author=""})
		if not firstcart then firstcart = #vitems end
	end

	vsel = firstcart or 1
	for i,it in ipairs(vitems) do
		it.idx = i
		if it.name == selname then vsel = i end
	end
	vcam = vsel
	vtitlet = 0
end

function vsort(t)
	for i = 2,#t do
		local v = t[i]
		local j = i - 1
		while j >= 1 and t[j] > v do
			t[j+1] = t[j]
			j -= 1
		end
		t[j+1] = v
	end
end

-- read one cart per frame, nearest to the cursor first
function visual_loadnext()
	if not __cartinfo then return end
	local best = nil
	for r = 0,7 do
		for s = -1,1,2 do
			local it = vitems[vsel + r*s]
			if not best and it and it.kind == "cart" and not it.slot then best = it end
		end
		if best then break end
	end
	if not best then return end

	local slot = nil
	for s = 0,15 do
		if not slot and not vslotowner[s] then slot = s end
	end
	if not slot then
		local far = -1
		for s = 0,15 do
			local d = abs(vslotowner[s].idx - vsel)
			if d > far then far = d slot = s end
		end
		vslotowner[slot].slot = nil
	end

	vslotowner[slot] = best
	best.slot = slot
	local haslabel,l1,l2 = __cartinfo(best.name, flr(slot/4), slot%4)
	best.haslabel = haslabel
	-- pico-8 convention: line 1 = "-- title", line 2 = "-- by author". a lone comment
	-- is usually a code note, so then the file name stays the title.
	l1 = vtrimdeco(l1 or "")
	if l1 != "" and l2 and l2 != "" then
		best.title = l1
		best.author = l2
	end
end

function visual_goup()
	if vatroot or not __cd then return end
	local from = vdirname
	__cd("..")
	visual_refresh(from)
	vintro = 1
end

function visual_update()
	vt += 1

	if vlaunch > 0 then
		vlaunch += 1
		if vlaunch == 26 then
			if __biosstate then __biosstate(vlaunchitem.name) end
			load(vlaunchitem.name)
		end
		return
	end

	if vbioserror != "" then
		if btnp(4) or btnp(5) then vbioserror = "" end
		return
	end

	local n = #vitems
	local old = vsel
	if n > 0 then
		if btnp(0) then
			if vsel == 1 then vnudge = 6 end
			vsel = max(vsel-1,1)
		end
		if btnp(1) then
			if vsel == n then vnudge = -6 end
			vsel = min(vsel+1,n)
		end
		if btnp(2) then vsel = max(vsel-5,1) end
		if btnp(3) then vsel = min(vsel+5,n) end
	end
	if vsel != old then
		vpop = 1
		vtitlet = 0
	end

	local it = vitems[vsel]
	if btnp(5) and it then
		if it.kind == "cart" then
			vlaunch = 1
			vlaunchitem = it
		elseif it.kind == "dir" then
			if __cd then
				__cd(it.name)
				if __biosstate then __biosstate("") end
				visual_refresh("")
				vintro = 1
			end
		else
			visual_goup()
		end
	elseif btnp(4) then
		visual_goup()
	end

	vcam += (vsel - vcam) * 0.22
	if abs(vsel - vcam) < 0.01 then vcam = vsel end
	vpop *= 0.82
	vnudge *= 0.75
	vintro *= 0.86
	vtitlet += 1

	-- sparkles drifting up around the selected cart
	if vt % 4 == 0 then
		add(vparts,{x=32+rnd(64),y=90,dx=rnd(0.4)-0.2,dy=-0.3-rnd(0.5),life=30+rnd(40),c=vrainbow[flr(rnd(#vrainbow))+1]})
	end
	for p in all(vparts) do
		p.x += p.dx
		p.y += p.dy
		p.life -= 1
		if p.life <= 0 then del(vparts,p) end
	end

	visual_loadnext()
end

function visual_drawbg()
	cls(1)
	-- drifting rings and dots, like a pico-8 wallpaper
	local o = (vt/3) % 16
	for gy = -1,8 do
		for gx = -1,8 do
			local x = gx*16 + o
			local y = gy*16 + o*0.5 + sin(vt/240 + gx/8)*2
			if (gx + gy) % 2 == 0 then
				circ(x,y,1,2)
			else
				pset(x,y,13)
			end
		end
	end
end

function visual_drawheader()
	rectfill(0,0,127,8,0)
	local s = "pico-8"
	for i = 1,#s do
		local c = vrainbow[flr(i + vt/8) % #vrainbow + 1]
		print(sub(s,i,i), 2 + (i-1)*4, 2 + sin(vt/50 + i/7)*1.2, c)
	end
	local d = "/" .. vdirname
	if #d > 16 then d = "/…" .. sub(d,#d-13) end
	print(d, 28, 2, 6)
	if #vitems > 0 then
		local c = vsel .. "/" .. #vitems
		print(c, 126 - vtextw(c), 2, 7)
	end
end

-- the label of item it into the rectangle x,y,w,h
function visual_drawlabel(it,x,y,w,h)
	if it.kind == "dir" or it.kind == "up" then
		rectfill(x,y,x+w-1,y+h-1,1)
		local fw, fh = w*0.7, h*0.5
		local fx, fy = x + (w-fw)/2, y + (h-fh)/2 + h*0.05
		rectfill(fx, fy - h*0.08, fx + fw*0.4, fy, 9)
		rectfill(fx, fy, fx+fw, fy+fh, 10)
		line(fx, fy+fh, fx+fw, fy+fh, 9)
		if it.kind == "up" and w >= 32 then
			print("⬆️", x + w/2 - 4, fy + fh/2 - 2, 9)
		end
		return
	end
	if it.slot then
		if it.haslabel then
			local sheet, q = flr(it.slot/4), it.slot%4
			poke(0x5f54, 0x80 + sheet*0x20)
			sspr((q%2)*64, flr(q/2)*64, 64, 64, x, y, w, h)
			poke(0x5f54, 0)
		else
			-- no label: a striped card with the first letter
			local c = vnolabel[it.idx % #vnolabel + 1]
			fillp(▒)
			rectfill(x,y,x+w-1,y+h-1, c*16 + 1)
			fillp()
			if w >= 24 then
				local ch = sub(it.title,1,1)
				print(ch, x + w/2 - 2, y + h/2 - 3, 7)
			end
		end
	else
		-- not read yet: tv static
		rectfill(x,y,x+w-1,y+h-1,0)
		for k = 1, w/3 do
			local ly = y + rnd(h)
			line(x + rnd(w/2), ly, x + w/2 + rnd(w/2) - 1, ly, rnd(1) < 0.5 and 5 or 6)
		end
	end
end

-- a cartridge centered on cx,cy with a w x h label
function visual_drawcart(it,cx,cy,w,h,selected)
	local m = max(2, flr(w/12))
	local strip = max(3, flr(h/10))
	local x0, y0 = flr(cx - w/2), flr(cy - h/2)
	local bx, by = x0 - m, y0 - m - 1
	local bw, bh = w + m*2, h + m*2 + strip + 1

	-- shadow
	ovalfill(bx + 2, by + bh + 1, bx + bw - 2, by + bh + 4, 0)

	local body = 5
	if it.kind == "dir" or it.kind == "up" then body = 4 end
	if selected then
		local glow = vrainbow[flr(vt/6) % #vrainbow + 1]
		rrectfill(bx-2, by-2, bw+4, bh+4, 4, glow)
	end
	rrectfill(bx, by, bw, bh, 3, body)
	line(bx + 3, by, bx + bw - 4, by, 6)                   -- top highlight
	rectfill(x0 - 1, y0 - 1, x0 + w, y0 + h, 0)          -- label window
	visual_drawlabel(it, x0, y0, w, h)
	-- grip ridges under the label
	local ry = y0 + h + 2
	for k = 0, strip - 2, 2 do
		line(x0 + 2, ry + k, x0 + w - 3, ry + k, 0)
	end
end

function visual_drawcarousel()
	local order = {}
	for i = flr(vcam) - 3, flr(vcam) + 4 do
		if vitems[i] then add(order, i) end
	end
	-- far ones first, so the selected cart is drawn on top
	for a = 1,#order do
		for b = a+1,#order do
			if abs(order[b] - vcam) > abs(order[a] - vcam) then
				order[a], order[b] = order[b], order[a]
			end
		end
	end

	for i in all(order) do
		local it = vitems[i]
		local d = i - vcam
		local ad = abs(d)
		local sz
		if ad < 1 then sz = 64 - ad*32 else sz = max(32 - (ad-1)*10, 12) end
		local off
		if ad < 1 then off = ad*50 else off = 50 + (ad-1)*30 end
		local cx = 64 + sgn(d)*off + vnudge
		local cy = 51 + min(ad,1)*5 + vintro*70
		local w, h = sz, sz
		local selected = (i == vsel) and ad < 0.5
		if selected then
			cy += sin(vt/90) * 1.5
			w = sz * (1 + vpop*0.15)
			h = sz * (1 - vpop*0.1)
		end
		if ad > 0.6 then pal(darkenpal) end
		visual_drawcart(it, cx, cy, flr(w), flr(h), selected)
		pal()
	end
end

function visual_drawtitle()
	local it = vitems[vsel]
	if not it then return end
	local ty = 100 + vpop*6
	local s = it.title
	local w = vtextw(s)
	clip(0, 98, 128, 20)
	if w <= 124 then
		print(s, 64 - w/2, ty, 7)
	else
		-- too long: scroll it, with a pause at the start
		local span = w + 24
		local sx = 2 - max(0, vtitlet - 60)/2 % span
		print(s, sx, ty, 7)
		print(s, sx + span, ty, 7)
	end
	local a = it.author or ""
	if a != "" then
		local aw = vtextw(a)
		if aw > 124 then a = sub(a, 1, 30) .. "…" aw = vtextw(a) end
		print(a, 64 - aw/2, ty + 8, 13)
	end
	clip()
end

function visual_drawhints()
	rectfill(0, 119, 127, 127, 0)
	local it = vitems[vsel]
	local h = "⬅️➡️ ❎" .. ((it and it.kind == "cart") and "play" or "open")
	if not vatroot then h = h .. " 🅾️back" end
	if switchbtn != "" then h = h .. " " .. switchbtn .. ":classic" end
	print(h, 64 - vtextw(h)/2, 121, 6)
end

function visual_drawlaunch()
	-- the label grows to fill the screen, then the screen closes in to black
	local p = vlaunch / 26
	local e = p*p
	local it = vlaunchitem
	local sz = 64 + 64*e
	local cx = 64
	local cy = 51 + (64 - 51)*e
	visual_drawlabel(it, flr(cx - sz/2), flr(cy - sz/2), flr(sz), flr(sz))
	if p > 0.6 then
		local r = (1 - (p - 0.6)/0.4) * 92
		for k = 0, 127, 2 do
			-- black outside a shrinking circle
			local dy = k - 64
			if abs(dy) >= r then
				line(0, k, 127, k, 0)
				line(0, k+1, 127, k+1, 0)
			else
				local dx = sqrt(r*r - dy*dy)
				rectfill(0, k, 64 - dx, k+1, 0)
				rectfill(64 + dx, k, 127, k+1, 0)
			end
		end
	end
end

function visual_draw()
	clip()
	pal()
	palt(0, false)
	camera()

	if vlaunch > 0 then
		cls(0)
		visual_drawlaunch()
		return
	end

	visual_drawbg()

	if #vitems == 0 then
		local s = "no carts here!"
		print(s, 64 - vtextw(s)/2, 48, 7)
		s = "copy .p8 / .p8.png files to"
		print(s, 64 - vtextw(s)/2, 60, 6)
		print(cartpath, 64 - vtextw(cartpath)/2, 68, 6)
	else
		visual_drawcarousel()
		for p in all(vparts) do
			if p.life > 8 or vt % 2 == 0 then pset(p.x, p.y, p.c) end
		end
		visual_drawtitle()
	end

	visual_drawheader()
	visual_drawhints()

	if vbioserror != "" then
		rectfill(8, 30, 119, 90, 0)
		rect(8, 30, 119, 90, 8)
		print("error! press ❎", 12, 34, 8)
		local s = vbioserror
		local y = 44
		while #s > 0 and y < 86 do
			print(sub(s, 1, 26), 12, y, 7)
			s = sub(s, 27)
			y += 7
		end
	end
end

-->8
--runner

-- themes: 1 = classic (text), 2 = visual (labels). the host's menu-switch button
-- (__menuswitchp, l1 on ps3) flips between them; the choice is the menustyle setting.
inits = {classic_init,visual_init}
updates = {classic_update,visual_update}
draws = {classic_draw,visual_draw}

function _init()
	theme = 0
	if __getsetting and __getsetting('menustyle') == 1 then
		theme = 1
	end
	inits[theme+1]()
end

function _update60()
	if __menuswitchp and __menuswitchp() then
		if theme == 1 and vitems and vitems[vsel] and __biosstate then
			__biosstate(vitems[vsel].name)
		end
		theme = 1 - theme
		if __setsetting then __setsetting('menustyle', theme) end
		pal()
		inits[theme+1]()
	end
	updates[theme+1]()
end

function _draw()
	draws[theme+1]()
end



__gfx__
0123456789abcdef3333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
0001155d55ddd1dd3333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333377773333333333333333ddddddddddddddd77ddddddddddddddd88888888888888777788888888888888cccccccccc77777777cccccccccccccc
33333333333773337333333333333333ddddddddddddddd77ddddddddddddddd88888888888887788778888888888888cccccccccc7ccccccc7ccccccccccccc
33333333333733333773333333333333ddddddddddddddd77ddddddddddddddd88888888888877888887888888888888cccccccccccccccccc7ccccccccccccc
33333333337333333373333333333333dddddddddddddd7d7ddddddddddddddd88888888888778888888788888888888cccccccccccccccccc7ccccccccccccc
33333333337333333337333333333333ddddddddddddd7dd7ddddddddddddddd88888888888788888888788888888888cccccccccccccccccc7ccccccccccccc
33333333773333333333733333333333ddddddddddddd7dd7ddddddddddddddd88888888888888888888788888888888cccccccccccccccccc7ccccccccccccc
33333333773333333333373333333333dddddddddddd7ddd7ddddddddddddddd88888888888888888888788888888888cccccccccccccccccc7ccccccccccccc
33333337773333333333337333333333ddddddddddd77ddd7ddddddddddddddd88888888888888888888788888888888cccccccccccccccccc7ccccccccccccc
33333373733333333333337333333333dddddddddddddddd7ddddddddddddddd88888888888888888888788888888888cccccccccccccccc77cccccccccccccc
33333373333333333333337333333333dddddddddddddddd7ddddddddddddddd88888888888888888888788888888888ccccccccccccccc7777ccccccccccccc
33333373333333333333333733333333dddddddddddddddd7ddddddddddddddd88888888888888888888788888888888ccccccccccccccc77c7ccccccccccccc
33333337733333333333333733333333dddddddddddddddd7ddddddddddddddd88888888888888888888788888888888ccccccccccccccc7cc7ccccccccccccc
33333333373333333333337333333333ddddddddddddddd77ddddddddddddddd88888888888888888888788888888888cccccccccccccccccc7ccccccccccccc
33333333337733333333773333333333ddddddddddd77777777ddddddddddddd88888888888888888887888888888888cccccccccccccccccc7ccccccccccccc
33333333333773333777333333333333dddddddddddddddddd7777dddddddddd88888888888888888887888888888888ccccccccccccc77cc7cccccccccccccc
33333333333337777733333333333333dddddddddddddddddddddddddddddddd88888888888888888887888888888888ccccccccccccccc777cccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888878888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888877777788888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888877777888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888777888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888777888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888778888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
33333333333333333333333333333333dddddddddddddddddddddddddddddddd88888888888888888888888888888888cccccccccccccccccccccccccccccccc
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777770777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777770777777077777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777770777777077777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777770777777077777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777770777770077777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777770777770000777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777770000000777077777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777770777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777770777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777770777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777770777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777770777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777770777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777777777777777777777777777777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777077777077007077777000000007777007777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77000077077077077077000000000077077077077000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77777077777077770077770077777077077077777000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77000077077077077077000000000077077077077000000000000000000000000000000000000000000000000000000000000000000000000000000000000000
77000077077077007077777000000077770077770000000000000000000000000000000000000000000000000000000000000000000000000000000000000000

)#";