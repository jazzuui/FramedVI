--!nocheck
-- FramedVI's lock screen (a VISE script; MIT). Goes with plugins\PhoneWallpaper.asi, its plugin.
--
-- Taking the phone out shows a lock screen on the phone's own screen: the game's time, the
-- weather now and for the next hours, and the phone's reminders. Up again opens the phone as
-- usual, Back puts it away. Enter, Space or A lists the reminders (again: back). Up twice
-- quickly opens the phone's home straight away, and so does Up held for a second (the game
-- does nothing for a held Up, so this script taps the game's phone button for the player).
--
-- The lock screen shows only when the player takes the phone out (Up on the keyboard, up on the
-- d-pad, or the game's phone button, a few seconds before at most): a phone the game brings out
-- by itself, for a call or a mission, opens as it always did. lock_screen in PhoneWallpaper.ini
-- turns it off (the plugin reads the file and sends the setting; Manage Mods shows it).
--
-- How it gets on the phone: a render target of ours is swapped in for the phone's screen and
-- given back on unlock, as Phone Kit (dazacode/phone-kit, MIT OR Apache-2.0) shows its apps; the
-- way was worked out by vise-trailer (bagelshootingvertigo) and Palmshift (Piixell).
-- The reminders: the plugin finds the phone's home screen in VISE's log and sends its address
-- (event phone_wallpaper:home); this script reads the home's reminders list with VISE's
-- checked reads, which cannot crash the game.
-- A photo behind it: the plugin (the wallpaper window's Lock screen choice) sends a picture it
-- holds, cut to the screen's shape (event phone_wallpaper:lock_screen), after this script's
-- hello says it can show one (wallpaper = 1). The photo is darkened so the text stays readable.
local VERSION = "2.0.0"
local DEBUG = false -- true: log each step of the lock (for tests)

local D = require("ui_kit_draw")
local N = vise.native
local phone = vise.gameui.phone

-- ---- settings -------------------------------------------------------------------------------
local W, H = 690, 1206 -- the phone screen's render target (Phone Kit's size)
-- Where the lock screen draws, in the UI kit's units (1080 tall: the 690 x 1206 screen is
-- 618 x 1080). All of it shows on the phone's glass (measured in game).
local SAFE = { x0 = 0, y0 = 0, x1 = 618, y1 = 1080 }
local RT_FORMAT = 28
local WARM_DRAWS = 3 -- draws before our screen goes on the handset (no empty frame)
local SCREEN_WAIT = 1.5 -- how long the phone's own screen may take to show up on the handset
local SETTLE = 0.5 -- the game draws a frame or two behind: keep ours alive this long after
local BLOCK_AFTER = 0.3 -- controls stay off this long after unlocking
local GIVE_BACK_MAX = 2.0 -- the phone's own screen should be back by then; finish anyway after
local SETTLE_MAX = 1.5 -- after unlocking, controls come back by then even if Up still reads held
local HOME_GONE = 0.5 -- the home closed for this long while locked (the game took the phone): unlock
local PRESS_WINDOW = 6.0 -- the phone must come out this soon after the player's press (from an idle
                         -- animation, leaning on a railing, it took the game 1.8 to 3.8 s)
local LATE_MAX = 1.5 -- the phone came out again while the last lock was still closing: lock it
                     -- once that is done, if it is this soon
local DOUBLE_TAP = 0.4 -- Up twice within this while the phone is away: its home, no lock screen
local HOLD = 1.0 -- Up held this long while the phone is away: the phone comes out on its home
local HOLD_MAX = 4.0 -- still held this long after that: the player wants something else, no phone
local TAP = 0.07 -- how long the tap given to the game for a hold keeps the phone button down
local ECHO = 0.25 -- the game reads a press VISE saw this soon after it, or sooner
local UP_STUCK = 2.0 -- VISE reading Up as down this long: a key-up lost; the game's presses count again
local HOME_WAIT = 1.0 -- how long the phone's home may take to come up
local REFRESH = 1.0 -- seconds between reads of the clock, weather and reminders
local PRESS_GAP = 0.25 -- one press can come twice (the key, then the game's action): count it once
local FORECAST_HOURS = 4
local TOKEN = 0x4C4F434B -- "LOCK": our claim on the phone's home (VISE pauses its page turns)

-- The game's menu actions (three families each, as VISE's UI kit reads them).
local ACTIONS = {
	up = { 0x911CB09E, 0x0DC15ADD, 0x6319DB71 },
	down = { 0x4403F97F, 0xB1DA5574, 0x05CA7C52 },
	left = { 0xAD7FCC5B, 0x1AF81D9E, 0xA65EBAB4 },
	right = { 0x65F9EC5B, 0x82A9B758, 0xDEB34313 },
	accept = { 0x43DBF61F, 0x37933367, 0xC7B5340A }, -- Select (A)
	alt = { 0xFBD7B3E6, 0xA4DB0458, 0x6DB8C62F }, -- the home's Reminders (X)
	extra = { 0xD596CFB0, 0x771D6E13, 0x7C0162C0 }, -- Y
}
local PHONE_CONTROL = 0x4CF871D0 -- the game's phone button
-- Taken from the game while the lock screen is up, so the home behind it stays as it is. Up
-- stays the game's: a control the game was told to ignore reads as not pressed here too, and
-- the game's up is how the lock screen hears Up from every pad the game reads, PlayStation pads
-- included (the game's phone button reads as not pressed while the phone is out). The home
-- opens with its first app picked, where Up does nothing. Back is left to the game, so Back
-- puts the phone away.
local BLOCK = {}
for _, name in { "down", "left", "right", "accept", "alt", "extra" } do
	for _, h in ACTIONS[name] do table.insert(BLOCK, h) end
end
-- Read each tick for presses (the player's own bindings, keyboard or pad).
local READ = { "up", "down", "accept", "alt" }

local function log(s) vise.log("[phone_wallpaper_lock_screen] " .. s) end
local function debug(s) if DEBUG then log(s) end end
local function call(name, sig, ...) return N.call(name, sig, ...) end
local function try(name, sig, ...)
	local ok, a, b, c = pcall(call, name, sig, ...)
	if ok then return a, b, c end
	return nil
end
local function valid(e) return type(e) == "string" and N.handle_valid(e) end

-- ---- the game's words ----------------------------------------------------------------------
local label_cache = {}
local function label_text(hash)
	if type(hash) ~= "number" or hash < 0x10000 then return nil end
	local c = label_cache[hash]
	if c ~= nil then return c or nil end
	local out = buffer.create(256)
	local n = try("VISE::_GET_TEXT_LABEL", "u32,buf,i32->i32", hash, out, 256)
	local t = (type(n) == "number" and n > 0) and buffer.readstring(out, 0, math.min(n, 255)) or nil
	label_cache[hash] = t or false
	return t
end

-- "No Notifications", "1 Notification", "~1~ Notifications": the home's own words.
local function count_words(n)
	if n == 0 then return label_text(0xCC808DDD) or "No Notifications" end
	if n == 1 then return label_text(0xB779D600) or "1 Notification" end
	local t = label_text(0xA7853678)
	if t and t:find("~1~", 1, true) then return (t:gsub("~1~", tostring(n), 1)) end
	return tostring(n) .. " Notifications"
end

-- ---- weather names -------------------------------------------------------------------------
-- The game's weather types are named <base>, am_<base> and either with a season (_sp _su _au
-- _wi); their codes are the names' joaat hashes.
local WEATHER = {
	sunny = { "Sunny", "sun", "Clear" }, clear = { "Clear", "sun" }, highpressure = { "Clear", "sun" },
	scattered_clouds = { "Partly Cloudy", "partly" }, mixed = { "Partly Cloudy", "partly" },
	clouds = { "Cloudy", "cloud" }, overcast_light = { "Mostly Cloudy", "cloud" },
	overcast = { "Overcast", "overcast" }, mixed_heavy = { "Changeable", "overcast" },
	drizzle = { "Drizzle", "drizzle" }, shower = { "Showers", "showers" },
	shower_clear = { "Clearing Showers", "showers" }, shower_mixed = { "Scattered Showers", "showers" },
	rain = { "Rain", "rain" }, heavyrain = { "Heavy Rain", "heavy_rain" },
	thunder = { "Thunder", "thunder" }, thunder_lightning = { "Lightning", "thunder" },
	thunder_storm = { "Thunderstorms", "thunder" }, thunderstorm = { "Thunderstorms", "thunder" },
	tropical_storm = { "Tropical Storm", "heavy_rain" }, hurricane = { "Hurricane", "hurricane" },
	fog = { "Fog", "fog" }, misty = { "Mist", "fog" }, haze = { "Haze", "haze" },
	hail = { "Hail", "hail" }, sandstorm = { "Sandstorm", "wind" },
}
local WEATHER_BY_HASH = {}
for base, info in WEATHER do
	for _, prefix in { "", "am_" } do
		for _, season in { "", "_sp", "_su", "_au", "_wi" } do
			WEATHER_BY_HASH[vise.joaat(prefix .. base .. season)] = info
		end
	end
end
local function is_night(hour) return hour >= 20 or hour < 6 end
-- The game's own name for a weather type ("Clear", "Scattered clouds"), in the game's language:
-- the text behind its icon's code. False when it has none.
local game_words = {}
local function game_weather_word(hash)
	if type(hash) ~= "number" or hash == 0 then return nil end
	local w = game_words[hash]
	if w == nil then
		w = label_text(try("MISC::_GET_WEATHER_ICON", "u32->u32", hash)) or false
		game_words[hash] = w
	end
	return w or nil
end

-- Words and icon cell for a weather type at an hour of the day.
local function weather_of(hash, hour)
	local info = WEATHER_BY_HASH[hash]
	if not info then return game_weather_word(hash), "cloud" end
	local words, icon = game_weather_word(hash) or info[1], info[2]
	local night = is_night(hour or 12)
	if night and info[3] and not game_weather_word(hash) then words = info[3] end
	if icon == "sun" then
		icon = night and "moon" or "sun"
	elseif icon == "partly" then
		icon = night and "partly_night" or "partly_day"
	elseif icon == "showers" then
		icon = night and "showers_night" or "showers_day"
	end
	return words, icon
end

-- ---- reading the game ----------------------------------------------------------------------
local function read_values()
	local v = { fc = {} }
	v.h = try("CLOCK::GET_CLOCK_HOURS", "->i32") or 0
	v.m = try("CLOCK::GET_CLOCK_MINUTES", "->i32") or 0
	v.dow = try("CLOCK::GET_CLOCK_DAY_OF_WEEK", "->i32")
	local a, b, c = buffer.create(16), buffer.create(16), buffer.create(16)
	if pcall(call, "MISC::GET_CURR_WEATHER_STATE", "buf,buf,buf->", a, b, c) then
		local w1, w2, pct = buffer.readu32(a, 0), buffer.readu32(b, 0), buffer.readf32(c, 0)
		local t1 = try("MISC::_GET_WEATHER_TYPE_TEMPERATURE", "u32,b->f32", w1, true)
		local t2 = try("MISC::_GET_WEATHER_TYPE_TEMPERATURE", "u32,b->f32", w2, true)
		if type(t1) == "number" and type(t2) == "number" then v.temp = t1 + (t2 - t1) * pct end
		v.weather = pct >= 0.5 and w2 or w1
	end
	for hrs = 1, FORECAST_HOURS do
		local p = {}
		for k = 1, 5 do p[k] = buffer.create(16) end
		if not pcall(call, "MISC::_GET_WEATHER_FORECAST", "f32,buf,buf,buf,buf,buf,b->", hrs, p[1], p[2], p[3], p[4], p[5], true) then
			break
		end
		local mix = buffer.readf32(p[3], 0)
		local t1, t2 = buffer.readf32(p[4], 0), buffer.readf32(p[5], 0)
		table.insert(v.fc, {
			hour = (v.h + hrs) % 24,
			temp = t1 + (t2 - t1) * mix,
			weather = mix >= 0.5 and buffer.readu32(p[2], 0) or buffer.readu32(p[1], 0),
		})
	end
	return v
end

-- Checked reads of the phone's memory (nil when not readable: cannot crash the game).
local TWO32 = 4294967296
local function rd(a, n)
	if type(a) ~= "number" or a < 0x10000 or a >= 0x800000000000 then return nil end
	local ok, b = pcall(vise.memory.read, a, n)
	if ok then return b end
	return nil
end
local function u32(b, off) return buffer.readu32(b, off) end
local function u64(b, off) return buffer.readu32(b, off) + buffer.readu32(b, off + 4) * TWO32 end
local function type_of(obj)
	local b = rd(obj, 8)
	local t = b and rd(u64(b, 0), 0x1C)
	return t and u32(t, 0x18) or nil
end

local home_addr = nil -- the phone's home screen, from the plugin
local plugin_seen = false
vise.events.on("phone_wallpaper:home", function(p)
	if type(p) == "table" and type(p.home) == "string" then
		home_addr = tonumber((p.home:gsub("^0[xX]", "")), 16)
		plugin_seen = true
	end
end)

local REMINDER_RECORD = 0x3300F2B0 -- the boxed records in the home's lists
local REMINDER_ITEM = 0x3233D6B0 -- one reminder
local MAX_REMINDERS = 24

-- The reminders: { count = n, items = { { title, body }, ... } }, or nil when unknown.
local function read_reminders()
	if not home_addr then return nil end
	local ss = phone.screen_state()
	if type(ss) ~= "table" or not ss.home_active then return nil end
	local hb = rd(home_addr + 0x30, 8)
	local list = hb and u64(hb, 0)
	local lb = list and rd(list, 0x18)
	if not lb then return nil end
	local storage, count = u64(lb, 8), u32(lb, 0x10)
	if count > 1000 then return nil end
	local n = math.min(count, MAX_REMINDERS)
	local sb = rd(storage, 0x28 + 8 * math.max(n, 1))
	if not sb or u32(sb, 0xC) < count then return nil end
	local r = { count = count, items = {} }
	for i = 0, n - 1 do
		local rec = u64(sb, 0x28 + 8 * i)
		if type_of(rec) ~= REMINDER_RECORD then return nil end -- not the list we know: show nothing
		local rb = rd(rec, 0x10)
		local item = rb and u64(rb, 8)
		if not item or type_of(item) ~= REMINDER_ITEM then return nil end
		local ib = rd(item, 0x28)
		if ib then
			-- the title: a contact's name or a group's names; the kind: "Call", or none for a message
			table.insert(r.items, { title = label_text(u32(ib, 0x10)), body = label_text(u32(ib, 0x20)) })
		end
	end
	return r
end

-- ---- drawing -------------------------------------------------------------------------------
local ATLAS_PATH = "phone_wallpaper_lock_screen/atlas.png"
local atlas = nil -- the picture, false when it could not be loaded
local CELLS = {
	"sun", "moon", "partly_day", "partly_night", "cloud", "overcast", "drizzle", "rain",
	"heavy_rain", "thunder", "fog", "haze", "hail", "wind", "hurricane", "showers_day",
	"showers_night", "unlock", "bell", "lock",
}
local CELL_UV = {}
for i, name in CELLS do
	local k = i - 1
	local x, y
	if k < 28 then
		x, y = 512 + (k % 4) * 128, (k // 4) * 128
	else
		x, y = (k - 28) * 128, 896
	end
	CELL_UV[name] = { (x + 4) / 1024, (y + 4) / 1024, (x + 124) / 1024, (y + 124) / 1024 }
end
local BG_UV = { 0.5 / 1024, 0.5 / 1024, 511.5 / 1024, 895.5 / 1024 }
-- The clock's digits along the atlas' bottom row: { x, width } each, all on one baseline
-- (tools/make_atlas.py prints this line). They stand DIGIT_CAP px tall there.
local DIGITS = { top = 898, bottom = 1016, base = 1012, ["0"] = { 6, 86 }, ["1"] = { 100, 86 }, ["2"] = { 194, 86 }, ["3"] = { 288, 86 }, ["4"] = { 382, 86 }, ["5"] = { 476, 86 }, ["6"] = { 570, 86 }, ["7"] = { 664, 86 }, ["8"] = { 758, 86 }, ["9"] = { 852, 86 }, [":"] = { 946, 40 } }
local DIGIT_CAP = 110

local function pic()
	if atlas == nil then
		atlas = D.picture(ATLAS_PATH) or false
		if not atlas then log("its picture " .. ATLAS_PATH .. " did not load: drawing without icons") end
	end
	return atlas or nil
end
local function cell(name, x, y, size, c)
	local p = pic()
	if p and CELL_UV[name] then D.image(p, x, y, size, size, c, CELL_UV[name]) end
end

-- The clock in the atlas' digits, `cap` px tall, its digits' tops at `y`. Returns its width, or
-- nil when the picture is not there (the caller draws text instead).
local function clock(text: string, x, y, cap, c, measure_only)
	local p = pic()
	if not p then return nil end
	local k = cap / DIGIT_CAP
	local top = y - (DIGITS.base - DIGIT_CAP - DIGITS.top) * k
	local h = (DIGITS.bottom - DIGITS.top) * k
	local w = 0
	for i = 1, #text do
		local d = DIGITS[text:sub(i, i)]
		if d then
			if not measure_only then
				D.image(p, x + w, top, d[2] * k, h, c, { d[1] / 1024, DIGITS.top / 1024, (d[1] + d[2]) / 1024, DIGITS.bottom / 1024 })
			end
			w += d[2] * k
		end
	end
	return w
end

local CLOCK_CAP = 110 -- the clock's height on the lock screen (the atlas' digits drawn 1:1)
local INK = { 255, 255, 255, 1 }
local SOFT = { 255, 255, 255, 0.72 }
local FAINT = { 255, 255, 255, 0.5 }
local CARD = { 255, 255, 255, 0.11 }
local PINK = { 255, 92, 140, 1 }
-- The plugin's photo behind the lock screen ({ key, name } of a picture it holds), or nil
-- for the lock screen's own background. Over a photo: black over all of it, as dark as the
-- wallpaper window's darkness bar says (its payload's dim, 0 to 0.8; 0.30 without one), more at the
-- top behind the clock and at the bottom behind the hint (40% at the edge, none 440 and 220
-- units in), and dark cards (40%).
-- These numbers mean what they mean on the main screen, where black at 30% keeps 70% of the
-- brightness: so the plugin darkens its home photo, and so its window's preview shows
-- them. On the phone's screen the same black darkens much less, because the game blends what
-- this script draws in linear light. There, the plugin's home photo darkened by a number
-- d is matched by black at 1 - (1 - d) ^ 1.8, as measured in game runs wp18b and wp18c (at
-- 66% black at 0.66 came out too light and at 0.907 too dark; the home lies at 0.857, an
-- exponent of 1.8, between 1.7 and 1.9). on_phone gives that opacity.
local function on_phone(d: number): number
	return 1 - (1 - d) ^ 1.8
end
local photo = nil
local PHOTO_DIM = 0.30
local photo_dim = { 0, 0, 0, on_phone(PHOTO_DIM) }
local PHOTO_SHADE = { 0, 0, 0, on_phone(0.40) }
local PHOTO_CARD = { 0, 0, 0, on_phone(0.40) }
local function card() return if photo then PHOTO_CARD else CARD end
local DAYS = { [0] = "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" }

local function hour12(h) local x = h % 12; if x == 0 then x = 12 end; return x end
local function ampm(h) return (h % 24) >= 12 and "pm" or "am" end
local function deg(t) return type(t) == "number" and string.format("%d°", math.floor(t + 0.5)) or "--°" end

local view = "lock" -- "lock" or "list"
local list_page = 0

local function draw_background()
	local p = pic()
	local w, h = D.width(), D.height()
	if p then
		D.image(p, 0, 0, w, h, nil, BG_UV)
	else
		D.rect(0, 0, w, h, { 18, 18, 44, 1 })
		D.rect(0, h * 0.6, w, h * 0.4, { 52, 26, 70, 1 })
	end
	if photo then
		-- over the lock screen's own background, which shows if the picture is gone
		D.image(photo, 0, 0, w, h)
		if photo_dim[4] > 0 then D.rect(0, 0, w, h, photo_dim) end
		D.shape("fade_down", 0, 0, w, 440, PHOTO_SHADE)
		D.shape("fade_down", 0, h - 220, w, 220, PHOTO_SHADE, 180)
	end
end

local function draw_reminder_card(x, y, w, r, rows)
	local count = r and r.count
	local shown = (r and math.min(#r.items, rows)) or 0
	local h = 112 + shown * 58
	D.round_rect(x, y, w, h, 30, card())
	D.round_rect(x + 26, y + 26, 60, 60, 30, PINK)
	cell("bell", x + 36, y + 36, 40, INK)
	D.text("Reminders", x + 104, y + 28, { size = 36, face = "bold", color = INK })
	if count then D.text(count_words(count), x + 104, y + 68, { size = 28, color = SOFT }) end
	for i = 1, shown do
		local it = r.items[i]
		local ty = y + 112 + (i - 1) * 58
		D.rect(x + 26, ty - 6, w - 52, 2, { 255, 255, 255, 0.12 })
		local kind_w = 0
		if it.body then
			kind_w = D.measure(it.body, 26) + 16
			D.text(it.body, x + w - 30, ty + 10, { size = 26, color = FAINT, align = "right" })
		end
		D.text(it.title or "Reminder", x + 30, ty + 6, { size = 30, face = "bold", color = INK, max_width = w - 60 - kind_w })
	end
	if r and #r.items > shown and shown > 0 then
		D.text(string.format("+%d more", #r.items - shown), x + w - 30, y + 28, { size = 26, color = FAINT, align = "right" })
	end
	return h
end

-- The weather's name under its temperature: 24, or a little smaller (not under 19) when it is
-- wider than its room (a long name, or one in a longer language); past that it is cut.
local NAME_W = 180
local function name_size(words, room)
	local size = 24
	while size > 19 and D.measure(words, size) > room do size -= 1 end
	return size
end
local names_checked, logged_words = false, nil -- for the test log only

local function draw_lock(v, r)
	draw_background()
	local x0, x1 = SAFE.x0 + 28, SAFE.x1 - 28
	local cx = (SAFE.x0 + SAFE.x1) / 2
	local y = SAFE.y0 + 34
	cell("lock", cx - 16, y, 32, SOFT)
	-- The time: big digits, am/pm small after them, their bottoms lined up.
	local digits = string.format("%d:%02d", hour12(v.h), v.m)
	local cap, ssize, dsize = CLOCK_CAP, 40, 160
	local dw = clock(digits, 0, 0, cap, INK, true)
	if not dw then cap = D.cap_height(dsize, "heavy") end -- no picture: the kit's own digits
	dw = dw or D.measure(digits, dsize, "heavy")
	local sw = D.measure(ampm(v.h), ssize, "bold")
	local gap = 12
	local left = cx - (dw + gap + sw) / 2
	local ty = y + 64
	if not clock(digits, left, ty, cap, INK) then
		D.text(digits, left, ty, { size = dsize, face = "heavy", color = INK, capline = true })
	end
	D.text(ampm(v.h), left + dw + gap, ty + cap - D.cap_height(ssize, "bold"), { size = ssize, face = "bold", color = SOFT, capline = true })
	y = ty + cap + 30
	if type(v.dow) == "number" and DAYS[v.dow] then
		D.text(DAYS[v.dow], cx, y, { size = 40, color = SOFT, align = "center" })
	end
	y += 76
	-- The weather: now on the left (icon, temperature, its name, centred on each other),
	-- the next hours on the right of a thin line. Without a forecast, now sits in the middle.
	local card_h = 186
	D.round_rect(x0, y, x1 - x0, card_h, 30, card())
	local words, icon = weather_of(v.weather, v.h)
	local cols = #v.fc
	local nw = if cols > 0 then NAME_W else x1 - x0 - 60 -- the widest the name may be
	local nx = if cols > 0 then x0 + 28 + nw / 2 else cx
	cell(icon, nx - 27, y + 20, 54, nil)
	local ty_temp = y + 86
	D.text(deg(v.temp), nx, ty_temp, { size = 46, face = "heavy", color = INK, align = "center", capline = true })
	if words then
		local size = name_size(words, nw)
		D.text(words, nx, ty_temp + D.cap_height(46, "heavy") + 21, { size = size, color = SOFT, align = "center", capline = true, max_width = nw })
		if DEBUG and words ~= logged_words then
			logged_words = words
			debug(string.format("weather name %q at size %d (%.0f wide at 24, room %d)", words, size, D.measure(words, 24), nw))
		end
	end
	if DEBUG and not names_checked then
		names_checked = true
		local smaller, seen = {}, {}
		for _, info in WEATHER do
			for _, name in { info[1], info[3] } do
				local size = name_size(name, NAME_W)
				if size < 24 and not seen[name] then
					seen[name] = true
					table.insert(smaller, string.format("%s %d", name, size))
				end
			end
		end
		debug("weather names drawn smaller: " .. (if #smaller > 0 then table.concat(smaller, ", ") else "none"))
	end
	if cols > 0 then
		local lx = x0 + 28 + nw + 22
		D.rect(lx - 1, y + 24, 2, card_h - 48, { 255, 255, 255, 0.12 })
		local fx0, fx1 = lx + 8, x1 - 20
		local cw = (fx1 - fx0) / cols
		for i, f in v.fc do
			local fx = fx0 + cw * (i - 1) + cw / 2
			D.text(string.format("%d %s", hour12(f.hour), ampm(f.hour)), fx, y + 45, { size = 24, color = SOFT, align = "center", capline = true })
			local _, ficon = weather_of(f.weather, f.hour)
			cell(ficon, fx - 22, y + 70, 44, nil)
			D.text(deg(f.temp), fx, y + 132, { size = 28, face = "bold", color = INK, align = "center", capline = true })
		end
	end
	y += card_h + 24
	-- The reminders: as many as fit above the unlock arrow (5 with this card).
	local room = (SAFE.y1 - 150) - y
	local rows = math.max(0, math.min(5, math.floor((room - 112) / 58)))
	draw_reminder_card(x0, y, x1 - x0, r, rows)
	-- How to unlock.
	local by = SAFE.y1 - 132
	cell("unlock", cx - 32, by, 64, INK)
	D.text("Press Up to unlock", cx, by + 76, { size = 28, color = SOFT, align = "center" })
end

local function draw_list(v, r)
	draw_background()
	local x0, x1 = SAFE.x0 + 28, SAFE.x1 - 28
	local cx = (SAFE.x0 + SAFE.x1) / 2
	local y = SAFE.y0 + 40
	D.text(string.format("%d:%02d %s", hour12(v.h), v.m, ampm(v.h)), cx, y, { size = 34, face = "bold", color = SOFT, align = "center" })
	y += 64
	D.round_rect(x0 + 2, y, 56, 56, 28, PINK)
	cell("bell", x0 + 11, y + 9, 38, INK)
	D.text("Reminders", x0 + 76, y + 4, { size = 44, face = "bold", color = INK })
	y += 84
	local items = r and r.items or {}
	local per_page = math.max(1, math.floor((SAFE.y1 - 170 - y) / 92))
	local pages = math.max(1, math.ceil(#items / per_page))
	list_page %= pages
	if #items == 0 then
		D.text(r and count_words(r.count) or "No reminders to show", cx, y + 40, { size = 32, color = SOFT, align = "center" })
	end
	for i = 1, per_page do
		local it = items[list_page * per_page + i]
		if not it then break end
		D.round_rect(x0, y, x1 - x0, 80, 22, card())
		D.text(it.title or "Reminder", x0 + 24, y + (it.body and 8 or 22), { size = 30, face = "bold", color = INK, max_width = x1 - x0 - 48 })
		if it.body then D.text(it.body, x0 + 24, y + 44, { size = 26, color = SOFT, max_width = x1 - x0 - 48 }) end
		y += 92
	end
	local hint = pages > 1 and string.format("Down: more (%d/%d)   Space: back   Up: unlock", list_page + 1, pages)
		or "Space: back   Up: unlock"
	D.text(hint, cx, SAFE.y1 - 80, { size = 26, color = FAINT, align = "center" })
end

-- ---- the handset's screen ------------------------------------------------------------------
local rt = { id = nil, entity = nil, original = nil, attached = false, confirmed = false, draws = 0, restoring = false }

local function handset()
	local ped = call("PLAYER::PLAYER_PED_ID", "->h")
	if not valid(ped) then return nil end
	local model = call("MOBILE::_GET_MOBILE_PHONE_MODEL_FOR_PED", "h->u32", ped)
	if type(model) ~= "number" or model == 0 then return nil end
	for _, native in { "ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND", "ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND" } do
		local e = call(native, "h->h", ped)
		if valid(e) and call("ENTITY::GET_ENTITY_MODEL", "h->u32", e) == model then return e end
	end
	return nil
end

local function screen_of(e) return call("HUD::_GET_ENTITY_RENDER_TARGET_ID", "h,i32->i32", e, 0) end
local function set_screen(e, id) return call("GRAPHICS::_UPDATE_RENDER_TARGET_ON_ENTITY", "h,i32,i32->i32", e, 0, id) end
local function fresh_rt()
	return { id = nil, entity = nil, original = nil, attached = false, confirmed = false, draws = 0, restoring = false,
		away = false }
end

-- Gives the phone its own screen back and frees ours. True when done. `in_hand`: the phone is
-- still in the player's hand (when it is being put away, the game takes its screen down itself).
local function give_back(in_hand)
	if not rt.id then return true end
	if rt.attached and valid(rt.entity) then
		local now = screen_of(rt.entity)
		if not rt.restoring and (now == rt.id or now == rt.original or type(now) ~= "number" or now <= 0) then
			set_screen(rt.entity, rt.original)
			rt.restoring = vise.time.clock()
			now = screen_of(rt.entity)
		end
		if not in_hand then rt.away = true end
		if rt.restoring and now ~= rt.original and in_hand and not rt.away then
			if vise.time.clock() - rt.restoring < GIVE_BACK_MAX then return false end
			if not rt.late then
				rt.late = true
				log("the phone's own screen did not come back in time: freeing ours anyway")
			end
		end
	end
	local t = vise.time.clock()
	if not rt.settle then
		rt.settle = t + SETTLE
		return false
	end
	if t < rt.settle then return false end
	call("GRAPHICS::_DEALLOCATE_RENDER_TARGET", "i32->", rt.id)
	rt = fresh_rt()
	return true
end

local values, reminders, read_at = nil, nil, -10
local counted_view = nil -- DEBUG: the last view whose sprites were counted

local function render(dt, e)
	if rt.entity and rt.entity ~= e then error("the phone changed") end
	if not rt.id then
		local id = call("GRAPHICS::_ALLOCATE_RENDER_TARGET", "i32,i32,i32,b->i32", W, H, RT_FORMAT, false)
		if type(id) ~= "number" or id <= 0 then error("no render target") end
		rt.id, rt.entity = id, e
	end
	if rt.draws >= WARM_DRAWS then
		if not rt.attached then
			local orig = screen_of(e)
			if type(orig) == "number" and orig > 0 and orig ~= rt.id then
				rt.original, rt.attached = orig, true
				set_screen(e, rt.id)
				debug(string.format("on the handset: ours %d in place of %d", rt.id, orig))
			else
				-- The phone's own screen is not on the handset yet: keep drawing ours, look again.
				local now = vise.time.clock()
				rt.waiting = rt.waiting or now
				if orig ~= rt.seen then
					rt.seen = orig
					debug(string.format("the handset shows %s, ours is %d: waiting", tostring(orig), rt.id))
				end
				if now - rt.waiting > SCREEN_WAIT then
					error(string.format("the phone has no screen to swap (it shows %s, ours is %d)", tostring(orig), rt.id))
				end
			end
		else
			local now = screen_of(e)
			if now == rt.id then
				rt.confirmed = true
			elseif rt.confirmed then
				error("the game took the phone's screen back")
			end
		end
	end
	local default = call("HUD::GET_DEFAULT_SCRIPT_RENDERTARGET_RENDER_ID", "->i32")
	D.begin_frame(dt)
	if D.backend() ~= "game" then
		D.end_frame()
		error("VISE's game drawing is not available")
	end
	local ow, oh = D.width(), D.height()
	D.set_screen(W, H)
	call("HUD::SET_TEXT_RENDER_ID", "i32->", rt.id)
	local ok, err = pcall(view == "list" and draw_list or draw_lock, values, reminders)
	if DEBUG and ok then
		local key = view .. "/" .. list_page
		if key ~= counted_view then
			counted_view = key
			debug(string.format("drawn: the %s view (page %d), %d sprites", view, list_page, D.count()))
		end
	end
	call("HUD::SET_TEXT_RENDER_ID", "i32->", default)
	D.set_screen(ow, oh)
	D.end_frame()
	if not ok then error(err) end
	rt.draws += 1
end

-- ---- the lock --------------------------------------------------------------------------------
local state = "idle" -- "waiting" (phone out, home not up yet), "locked", "giving_back", "settling"
local pressed_at = -10 -- the player's last press of Up while the phone was away
local pressed_twice = false -- that press came right after another: the home, no lock screen
local prev_press_at = -10 -- the press before that one
local hold_from = nil -- while the phone is away and the game reads Up held: since when
local hold_done = false -- this hold was acted on, or doesn't count: nothing more until Up is let go
local tap = nil -- the tap being given to the game for a hold
local held_open_at = -10 -- when that tap went in
local raw_up_at, raw_seen_at = -10, -10 -- VISE's last press of Up, and when it last saw Up down
local game_was_down = false -- the game's up or phone button was down on the last tick
local lock_wanted = nil -- when the phone came out by the player's press, until the lock starts
local covered = false -- the lock being taken off was on the phone's screen (its controls are ours)
local enabled = true -- lock_screen in PhoneWallpaper.ini, as the plugin sends it
local out_at = 0
local block_until = 0
local home_gone_at = nil -- while locked: when the home was last seen closed
local was_in_hand = false
local said_hello = false
local held_before = {}
local toggled_at, paged_at = -10, -10 -- the last list toggle and page turn
local said_no_plugin = false

-- lock_screen in PhoneWallpaper.ini, as the plugin reads it: when the game starts and after each
-- change.
vise.events.on("phone_wallpaper:settings", function(p)
	if type(p) ~= "table" or type(p.lock_screen) ~= "boolean" or p.lock_screen == enabled then return end
	enabled = p.lock_screen
	log(enabled and "the lock screen is on (PhoneWallpaper.ini)" or "the lock screen is off (PhoneWallpaper.ini)")
end)

-- The plugin's photo for the lock screen: {photo = true, key = "0x...", name = "...",
-- dim = 0 to 0.8} or {photo = false}. The newest counts at once (the plugin replaces its
-- picture in place, so a new photo can come with the same key and name).
vise.events.on("phone_wallpaper:lock_screen", function(p)
	if type(p) ~= "table" then return end
	if p.photo == true and type(p.key) == "string" and string.match(p.key, "^0x%x+$")
		and type(p.name) == "string" and string.match(p.name, "^[%w_%-%.]+$") then
		local dim = PHOTO_DIM
		if type(p.dim) == "number" and p.dim == p.dim then dim = math.clamp(p.dim, 0, 0.8) end
		local black = on_phone(dim)
		if photo and photo.key == p.key and photo.name == p.name and photo_dim[4] == black then return end
		if not photo then log("the photo set for the lock screen is behind it") end
		photo = { key = p.key, name = p.name }
		photo_dim = { 0, 0, 0, black }
		debug(string.format("photo: %s %s, darker by %d%% (black at %d%% on the phone)", p.name, p.key,
			math.floor(dim * 100 + 0.5), math.floor(black * 100 + 0.5)))
	elseif p.photo == false and photo then
		photo = nil
		log("the lock screen's own background again")
	end
end)

-- Whether the game sees one of these controls down now (read before this tick turns them off).
local function control_down(list)
	for _, h in list do
		if try("PAD::IS_CONTROL_PRESSED", "i32,u32->b", 0, h) == true then return true end
	end
	return false
end

local function on_call()
	local ok, cs = pcall(phone.call_state)
	return ok and type(cs) == "table" and (cs.is_on_call == true or cs.screen_registered == true)
end

local function claim(on)
	pcall(phone.overlay_set, TOKEN, on, on and "FramedVI" or nil)
end

local function block()
	for _, c in BLOCK do call("PAD::DISABLE_CONTROL_ACTION", "i32,u32,b->", 0, c, false) end
end

-- The game's phone button for the next frame: 1 down, 0 up, as a pad would set it.
local function phone_button_next(v)
	local ok = try("PAD::SET_CONTROL_VALUE_NEXT_FRAME", "i32,u32,f32->b", 0, PHONE_CONTROL, v)
	if tap and not tap.said then
		tap.said = true
		debug("the game took the phone button's value: " .. tostring(ok))
	end
end

-- Whether the player could take the phone out now: in control, and the screen not faded out.
-- A check the game can't answer doesn't stop it.
local function player_free()
	if try("CAMERA::IS_SCREEN_FADED_OUT", "->b") == true then return false end
	local id = try("PLAYER::PLAYER_ID", "->u64")
	return type(id) ~= "number" or try("PLAYER::IS_PLAYER_CONTROL_ON", "i32->b", id) ~= false
end

-- Up held for a second while the phone is away. The game takes the phone out on a tap only
-- and does nothing for a held Up (0.3 and 0.8 s presses, tests 9 and 10), so this taps the
-- game's phone button for the player: the phone comes out, on its home. The hold is read
-- through the game's own controls, so whatever keeps Up from the game (a menu, another mod)
-- keeps it from this too. `phys`: Up still held, as read where the tap doesn't reach.
local function hold_tick(t, dt, in_hand, phys, phone_held, game_down)
	local s = tap
	if s then
		s.step += 1
		if s.mode == "probe" then
			-- First the game is told the button is up while the player still holds it: if it
			-- takes that, the tap goes in now; if not, once the player lets go.
			phone_button_next(0)
			if s.step >= 3 then
				if phone_held then
					s.mode = "wait"
					debug("the game still reads the phone button held: the tap waits for Up to be let go")
				else
					s.mode, s.step, s.at = "down", 0, t
				end
			end
		elseif s.mode == "wait" then
			if not phys and not phone_held then
				s.mode, s.step, s.at = "down", 0, t
			elseif t - s.from > HOLD_MAX then
				tap = nil
				debug("Up held on too long: no phone")
			end
		elseif s.mode == "down" then
			if s.step == 1 then
				held_open_at = t
				debug("Up held for a second: the phone button tapped")
			end
			phone_button_next(1)
			if s.step >= 3 and t - s.at >= TAP then s.mode, s.at = "up", t end
		else
			-- up again, and kept up while the player still holds Up (and a moment after), so
			-- the rest of the hold is no second press
			phone_button_next(0)
			if phys then s.at = t end
			if t - s.at >= 0.2 or t - s.from > HOLD_MAX then tap = nil end
		end
		if tap and in_hand and (s.mode == "probe" or s.mode == "wait") then
			tap = nil -- out for something else (a call): no tap
		end
		return
	end
	if not game_down then
		hold_from, hold_done = nil, false
		return
	end
	if hold_done then return end
	if in_hand or state ~= "idle" or lock_wanted or not enabled or dt > 0.25 then
		hold_from, hold_done = nil, true -- not one that counts: nothing until Up is let go
		return
	end
	if not hold_from then
		hold_from = t
		-- A press before this one may still be bringing the phone out (it can take the game a
		-- few seconds): a tap now could put that phone away again, so this hold doesn't count.
		local earlier = pressed_at <= t - 0.2 and pressed_at or prev_press_at
		if t - earlier <= PRESS_WINDOW then
			hold_done = true
			debug(string.format("Up down %.2f s after another press: not a hold", t - earlier))
		end
		return
	end
	if t - hold_from < HOLD then return end
	hold_done = true
	if on_call() or not player_free() then
		debug("Up held, but the phone can't come out now")
		return
	end
	debug("Up held for a second (the game reads: phone button " .. tostring(phone_held) .. ", up " .. tostring(phys) .. ")")
	tap = { mode = "probe", step = 0, at = t, from = t }
end

local function unlock(why)
	state = "giving_back"
	view = "lock"
	-- Not on the phone's screen yet (Up twice quickly): the home was never covered, so its
	-- controls and VISE's page turns are the player's again at once.
	covered = rt.attached == true
	if not covered then claim(false) end
	local said = covered and why or (why .. ", before the lock screen was on the phone")
	-- the player's own unlocks are routine; the rest is worth a line in the log
	if why:find("^Up") or why == "phone away" then debug("unlocked: " .. said) else log("unlocked: " .. said) end
end

local function tick(dt)
	local t = vise.time.clock()
	if not said_hello then
		said_hello = true
		vise.events.emit("phone_wallpaper:hello", { version = VERSION, wallpaper = 1 })
	end
	-- Presses, read every tick so each counts once. The game's phone button and up (Up and the
	-- d-pad's up unless rebound) are never taken from the game, so any pad or key it takes counts.
	local phone_button = try("PAD::IS_CONTROL_JUST_PRESSED", "i32,u32->b", 0, PHONE_CONTROL) == true
	local phone_held = try("PAD::IS_CONTROL_PRESSED", "i32,u32->b", 0, PHONE_CONTROL) == true
	local held, pressed = {}, {}
	for _, name in READ do
		held[name] = control_down(ACTIONS[name])
		pressed[name] = held[name] and not held_before[name]
		held_before[name] = held[name]
	end
	-- Presses of Up. VISE reads Up's key and the d-pad's up itself, each press once as it goes
	-- down. The game reads the same press a frame or more later, through its own up and phone
	-- button: those count only for a pad or key VISE doesn't read (VODKA's scripted pad, say),
	-- and not while VISE sees Up down or has just seen it. So two quick presses are two, and a
	-- press still held when the phone comes out is one.
	local raw_up = vise.input.just_pressed("UP") or vise.input.pad_just_pressed("DPAD_UP")
	local raw_down = vise.input.is_down("UP") or vise.input.pad_is_down("DPAD_UP")
	local game_down = held.up or phone_held
	if raw_up then raw_up_at = t end
	if raw_up or (raw_down and t - raw_up_at < UP_STUCK) then raw_seen_at = t end
	local up = raw_up or ((phone_button or pressed.up) and not game_was_down and t - raw_seen_at > ECHO)
	game_was_down = game_down
	local up_down = raw_down or game_down
	local down = pressed.down or vise.input.just_pressed("DOWN") or vise.input.pad_just_pressed("DPAD_DOWN")
	local enter = pressed.accept or pressed.alt or vise.input.just_pressed("RETURN") or vise.input.just_pressed("SPACE")
		or vise.input.pad_just_pressed("A") or vise.input.pad_just_pressed("X")
	local e = handset()
	local in_hand = e ~= nil
	-- Up while the phone is away: the player taking it out. The phone can take the game a few
	-- seconds to bring out (from an idle animation, or while it is still being put away). Up
	-- twice quickly: the player wants the phone's home, not the lock screen.
	if up and not in_hand then
		pressed_twice = t - pressed_at <= DOUBLE_TAP
		prev_press_at, pressed_at = pressed_at, t
	end
	hold_tick(t, dt, in_hand, raw_down or held.up, phone_held, game_down)
	if in_hand and not was_in_hand then
		-- out by the player's press, or by the game (a call, a mission): only the first is locked
		local since = t - pressed_at
		if t - held_open_at <= PRESS_WINDOW then
			debug(string.format("phone out, %.2f s after the tap for Up held: no lock", t - held_open_at))
		elseif since > PRESS_WINDOW then
			debug(string.format("phone out without a press (%.1f s since one): no lock", since))
		elseif pressed_twice then
			debug(string.format("phone out, %.2f s after Up twice: no lock", since))
		elseif not enabled then
			debug("phone out: the lock screen is off in its settings")
		else
			lock_wanted = t
			debug(string.format("phone out, %.2f s after the press", since))
		end
		pressed_at, prev_press_at, pressed_twice, held_open_at = -10, -10, false, -10
	end
	-- Up again before the lock screen is up: the home it is.
	if up and in_hand and lock_wanted then
		lock_wanted = nil
		debug("Up again before the lock screen: no lock")
	end
	if was_in_hand and not in_hand and (state == "waiting" or state == "locked") then
		unlock("phone away")
	end
	if not in_hand then lock_wanted = nil end
	was_in_hand = in_hand
	if lock_wanted and state == "idle" then
		local late = t - lock_wanted
		lock_wanted = nil
		if on_call() then
			debug("phone out for a call: no lock")
		elseif late > LATE_MAX then
			debug(string.format("phone out %.1f s before the last lock was done: no lock", late))
		else
			state, out_at, view, list_page = "waiting", t, "lock", 0
		end
	end

	if state == "waiting" then
		local ss = phone.screen_state()
		if up then
			state = "idle" -- Up again before the lock screen is up: the home it is
			debug("Up again before the lock screen: no lock")
		elseif type(ss) == "table" and ss.home_active then
			state, home_gone_at, counted_view = "locked", nil, nil
			values, reminders, read_at = read_values(), read_reminders(), t
			if not plugin_seen and not said_no_plugin then
				said_no_plugin = true
				log("no reminders: PhoneWallpaper.asi has not sent the phone's home (is its 2.0.0 in plugins\\?)")
			end
			debug(string.format("locked: home %s, reminders %s", home_addr and string.format("%X", home_addr) or "none",
				reminders and (reminders.count .. " (" .. #reminders.items .. " read)") or "not read"))
		elseif t - out_at > HOME_WAIT then
			state = "idle" -- the phone came out for something else
			debug("the phone's home did not come up: no lock")
		end
	end

	if state == "locked" then
		block()
		local ss = phone.screen_state()
		local home = type(ss) == "table" and ss.home_active == true
		if home and ss.overlay_token ~= TOKEN then claim(true) end
		if home then
			home_gone_at = nil
		elseif not home_gone_at then
			home_gone_at = t
		end
		if on_call() then
			unlock("a call")
		elseif not enabled then
			unlock("the lock screen was turned off")
		elseif home_gone_at and t - home_gone_at >= HOME_GONE then
			unlock("the game closed the phone's home")
		elseif up then
			if DEBUG then
				local names, parts = { "game menu", "script pad", "frontend" }, {}
				for i, h in ACTIONS.up do
					parts[#parts + 1] = names[i] .. " " .. tostring(try("PAD::IS_CONTROL_PRESSED", "i32,u32->b", 0, h) == true)
				end
				debug("Up read by the game as: " .. table.concat(parts, ", ") .. ", phone button " .. tostring(phone_held))
			end
			unlock(raw_up and "Up" or (phone_button and "Up (the game's phone button)" or "Up (the game's up)"))
		else
			if enter and t - toggled_at > PRESS_GAP then
				toggled_at = t
				view = view == "list" and "lock" or "list"
				list_page = 0
				debug("view: " .. view)
			elseif down and view == "list" and t - paged_at > PRESS_GAP then
				paged_at = t
				list_page += 1
				debug("list page " .. list_page)
			end
			if t - read_at >= REFRESH then
				values, read_at = read_values(), t
				reminders = read_reminders() or reminders
			end
			render(dt, e)
		end
	end
	-- Until the phone's own screen is back, its controls stay ours: only while it is in the hand
	-- (once Back puts it away, Up must be free to take it out again), and only if the lock screen
	-- was on it.
	if state == "giving_back" then
		if in_hand and covered then block() end
		if give_back(in_hand) then
			state, block_until = "settling", t + (covered and BLOCK_AFTER or 0)
			debug("screen given back")
		end
	elseif state == "settling" then
		if in_hand and covered then block() end
		if t >= block_until and (not up_down or t - block_until >= SETTLE_MAX) then
			claim(false)
			state = "idle"
			debug("idle")
		end
	end
end

local last_error = nil
vise.on_tick(function(dt)
	local ok, err = pcall(tick, dt or 1 / 30)
	if not ok then
		if err ~= last_error then log("error: " .. tostring(err)) end
		last_error = err
		tap = nil
		if state == "locked" or state == "waiting" then unlock("an error") end
	end
end)

vise.on_unload(function()
	pcall(give_back, false)
	claim(false)
end)

log("FramedVI " .. VERSION .. ": the lock screen is ready")
