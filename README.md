# FramedVI

A [VISE](https://github.com/letilav0/VISE) plugin for GTA VI (Xbox build 1.0.2.1, played on PC through VODKA or Vodka Continued). It puts the photos you take with the phone's camera, and your own pictures from a folder on your PC, on the phone's home screen and lock screen, and gives the phone a lock screen with the game's time, the weather and the phone's reminders.

> [!WARNING]
> FramedVI has been tested with one set of mods, and with a controller simulated through XInput (not yet with a physical one). It may not work with other mods, other versions of VODKA or VISE, or other keyboards and controllers. If something goes wrong, [remove it](#removing-it).

![Left, the lock screen with the time, the weather and the reminders over a picture; right, the home screen with another picture](docs/phone-screens.jpg)

*Left: the lock screen. Right: the home screen, after Up. Both from the game, each with a picture of its own.*

- **From the Gallery:** open one of your photos and press **P** (on a controller, click the right stick). A window opens where you choose the part of the photo the phone shows, and where it goes: the home screen, the lock screen or both. Press **Space** (or **A**) to set it.
- **Your own pictures:** put them in the folder `Imported Photos` in your Pictures folder, and they show up as an album in the phone's Gallery. The same window sets them.
- **The lock screen:** take the phone out and its screen shows the game's time, the weather now and for the next four hours, and the phone's reminders, over your photo. Press **Up** again to open the phone.
- The photo is cut to the phone screen's shape, never stretched, and a Darkness bar sets how dark it is. Your choice is set again the next time you play.
- A wallpaper you pick in the phone's Settings app takes the photo's place.

**[Download FramedVI 2.1.1](https://github.com/jazzuui/FramedVI/releases/latest)**

**Fluxer server:** [midnightswan.dev/fluxer](https://midnightswan.dev/fluxer), for questions, ideas and news.

FramedVI was called Phone Wallpaper before 2.0.0. From 2.0.1 its files have the new name too (`FramedVI.asi`, `FramedVI.ini`); coming from an earlier version, see [Installing](#installing).

## What you need

- A legal copy of the game's files: GTA VI for Xbox, build 1.0.2.1.
- VODKA or Vodka Continued, which play the game on PC. 2.1.1 was tested with Vodka Continued 1.1.5, and 2.0.0 to 2.1.0 with VODKA 0.8.1. From 1.1.4 on Vodka Continued has two renderers: choose Legacy. FramedVI hasn't been tried with the Native one. Vodka Continued is made from VODKA, and where this page says VODKA it means both. Its program is `vodka-continued.exe` instead of `vodka.exe`.
- VISE in VODKA's folder: `vise_core.dll` and a `plugins` folder beside `vodka.exe`. The Imported Photos album needs VISE 0.9.5 or later. 2.1.1 was tested in the game with VISE 1.2.6, with the keyboard and mouse and no controller, beside RefinedVI 1.0.0 and 1.0.1 and without it. 2.1.0 was tested in the game with VISE 0.9.7. 2.0.3 and 2.0.2 were tested in the game with VISE 0.9.7, with the keyboard and no controller. 2.0.1 and 2.0.0 were tested in the game with VISE 0.9.1, and the lock screen needs VISE 0.9.1 or later. 1.7.0 was tested in the game with VISE 0.9.1. 1.6.0 was tested in the game with VISE 0.9.0 (a build with the pause-menu fixes of [letilav0/VISE#356](https://github.com/letilav0/VISE/pull/356), which this plugin doesn't use). 1.5.2 was tested with VISE 0.9.0 and 0.7.0 as they come from [VISE's releases](https://github.com/letilav0/VISE/releases).

**No game files are shared in any of my mods.**

FramedVI adds one file to VISE's `plugins` folder, and its lock screen (a script and its picture) to VISE's `scripts` folder. It replaces none of VISE's files.

> [!IMPORTANT]
> FramedVI has only been tested with VODKA and Vodka Continued as the Americas Launcher sets them up. It hasn't been tested without the launcher.
>
> - It reads your camera photos from `%LOCALAPPDATA%\larp\data\7952987A\storage`, VODKA's usual data folder, or from under `LARP_DATA_DIR`, when that is set. The launcher sets it for Vodka Continued, to `%LOCALAPPDATA%\vodka-continued\data`. A portable VODKA that keeps its `data` folder beside `vodka.exe` without setting it keeps the photos there, and the plugin won't find them.
> - It keeps its settings in a `FramedVI` folder in VODKA's mods folder, which it makes itself. With the current launcher that is the `mods` folder beside `plugins`: `%LOCALAPPDATA%\vodka-continued\mods\FramedVI` for Vodka Continued, and `%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods\FramedVI` for VODKA. Older launcher builds, and VODKA started without the launcher, use `%LOCALAPPDATA%\larp\mods\FramedVI`.
> - In `vise.log`, the line that starts `[FramedVI] v2.1.1 ready` names both folders.

## Installing

1. Close the game.
2. Download `FramedVI-2.1.1.zip` from the [latest release](https://github.com/jazzuui/FramedVI/releases/latest) and open it.
3. Copy the zip's `plugins` and `scripts` folders into the folder with `vodka-continued.exe` or `vodka.exe`. With the launcher, that folder is for Vodka Continued

   ```
   %LOCALAPPDATA%\vodka-continued
   ```

   and for VODKA

   ```
   %LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release
   ```

   (paste it into File Explorer's address bar). The folders join the ones already there: `FramedVI.asi` goes in `plugins`, and `framedvi_lock_screen.luau` with its `framedvi_lock_screen` folder in `scripts`. Coming from 2.0.1 or later, let the new files replace the old ones.
4. Coming from an earlier version (FramedVI 2.0.0, or Phone Wallpaper), delete its old files: `PhoneWallpaper.asi` from `plugins`, and 2.0.0's `phone_wallpaper_lock_screen.luau` with its `phone_wallpaper_lock_screen` folder from `scripts`. FramedVI stays off while `PhoneWallpaper.asi` is there, as both would answer the same keys.
5. Start the game.

At the first start the plugin makes its own folder, `FramedVI` in VODKA's mods folder (with the current launcher, the `mods` folder beside `plugins`), with its settings file, and the folder `Imported Photos` in your Pictures folder. Coming from an earlier version, it takes the settings and the photos you set from the old `PhoneWallpaper` folder there (`PhoneWallpaper.ini` becomes `FramedVI.ini`), and the old folder can be deleted after. From Phone Wallpaper, the settings file also gets the lock screen's two settings (`lock_screen` and `lock_screen_photo`) and keeps the rest. From 1.6.0 and before it also loses the old Wallpaper tile's settings (`camera` and `pictures`), and from 1.4.1 to 1.5.2 it gets 1.6.0's keys; a key you changed stays yours.

## Setting a photo from the Gallery

Take a photo with the phone's camera. Open the phone, then the Gallery app, **My Photos**, and the photo (or **Imported Photos** and one of [your own pictures](#your-own-pictures-imported-photos)). A small card at the left of the screen shows "P  Set as wallpaper..." ("RS" once you've used a controller). Press **P**, or click the right stick, and the wallpaper window opens in the middle of the screen:

![The wallpaper window: the photo with the chosen part outlined, a phone for the home screen and one for the lock screen, each with a Darkness bar, and the keys](docs/wallpaper-window.png)

*The window as the plugin draws it, here from its own test program with Both picked. In the game it opens over the Gallery's photo view.*

On the left is the photo. The part that becomes the wallpaper is outlined (with lines in thirds), and the rest is dimmed. On the right, a phone shows exactly that part, with a Darkness bar under it. Above them, **Home screen**, **Lock screen** and **Both** pick where the photo goes, and the outline takes that screen's shape. With Both, the home screen gets the part in the outline and the lock screen its middle, between the dashed lines, and a second phone shows the lock screen. Below are the keys, or the controller's buttons once you use a controller.

| Keyboard and mouse | What it does |
| --- | --- |
| Arrow keys, or drag with the mouse | move the part (drag the outline on the photo, or the picture on the phone) |
| Mouse wheel | zoom in or out, up to 4x, about the point under the cursor (Num - and Num + zoom too) |
| Tab | the next screen: Home screen, Lock screen, Both (Shift+Tab: the one before; a click picks one too) |
| Drag a Darkness bar, or turn the wheel over it | how dark that screen's photo is |
| F | fit: back to the biggest part, in the middle |
| Space | set it as the wallpaper (the window closes) |
| Esc or R | close the window and change nothing |

| Controller | What it does |
| --- | --- |
| Right stick or D-pad | move the part (the stick as fast as it's pushed) |
| LB and RB | zoom out and in |
| LT and RT | lighter and darker (the Darkness bar) |
| Y | the next screen |
| X | fit |
| A | set it as the wallpaper |
| B | close the window and change nothing |

A tap moves the part a little, and holding a key moves it steadily. A key that has nothing to do is shown faint. The window closes by itself when you leave the photo: back to the album, on to another photo, or when the phone closes. It also closes when the game's pause menu opens over it. When the photo is already your wallpaper, the window starts from the part you chose for it.

Under each phone a Darkness bar sets how dark that screen's photo is, 0 to 80 %. It counts when you set the photo. The home screen's photo is darkened itself (0 % until you change it). The lock screen draws its black over its photo (30 % until you change it), and darker still at the top and the bottom, so its time and cards stay easy to read.

The Home screen, Lock screen and Both row shows once the lock screen's script is running. With the lock screen turned off in the settings, the window says so when the lock screen is picked.

**While the window is open the game gets no keys, mouse or controller**, and the cursor shows. The plugin tells VODKA that the game's window isn't the one in front, as when you switch to another window, and answers VODKA's controller reads that nothing is pressed. The game gets them all back when the window closes. The key that opens the window (P) is the plugin's as soon as a photo is open: the game doesn't get it then, and neither does a mod that reads the game's keyboard, such as [RefinedVI](https://github.com/jazzuui/RefinedVI), which opens the pause menu with P.

VISE's own menu opens with LB + D-pad Right (and RB + D-pad Left): to zoom and move at the same time, move with the right stick.

Your own photos (My Photos) and pictures (Imported Photos) can be set. The pictures the game comes with (the Personal album and the others) can't: under VODKA they exist only on the graphics card, where a plugin can't read them.
I tried to make the other albums work too, but couldn't, so they're set aside for now. I might come back to it later.

### Controllers

A controller works the window when VODKA reads it through Windows' XInput, as with an Xbox controller. A PlayStation controller (DualShock 4 or DualSense) that VODKA reads itself is not held: it goes on working in the game while the window is open, and it doesn't work the window. With `SDL3.dll` beside `vodka.exe` (the Americas Launcher offers it as a runtime), VODKA reads every controller through SDL: a controller then doesn't work the window, and the keyboard and mouse still do. VISE's log says which it is: "a controller works the wallpaper window" or "a controller can't work the wallpaper window".

## Your own pictures: Imported Photos

![Four phones side by side: the Imported Photos album at the end of the Gallery's list, the pictures in it, one of them on the home screen, and one on the lock screen](docs/imported-photos.jpg)

*From the game: the album, its pictures, and two of them on the home screen and the lock screen.*

Put pictures in the folder `Imported Photos` in your Pictures folder (`%USERPROFILE%\Pictures\Imported Photos`). The mod makes that folder the first time the game starts with it. The pictures show up as an album named **Imported Photos** in the phone's Gallery, the last one in the list, with the newest pictures first (those copied in together are sorted by name). Open one and press **P** (or click the right stick), and the wallpaper window works on it as on a camera photo. The wallpaper is cut from the picture itself, not from the smaller copy the Gallery shows.

- **Kinds:** JPG, PNG, BMP, GIF (its first frame) and TIFF, and WebP, HEIC and AVIF where Windows can read them (the Microsoft Store has free extensions for these).
- A photo stored on its side, as phones often do, stands upright. What is see-through in a picture is black in a wallpaper.
- The album holds the newest 48 pictures of the folder. VISE has room for 64 pictures from all mods together, so with other mods that use many, the album may hold fewer.
- Pictures can come and go while the game runs: put the phone away, and the change is there the next time you take it out.
- The mod only reads the folder. It never changes, moves or sends your pictures. A picture you set stays the wallpaper as long as its file is in the folder.
- `vise.log` says how many pictures were read, and which files were left out and why (a "GIF" from the web is often a video, for example).

`imported_photos=0` in `FramedVI.ini` (or Imported photos Off on the Manage Mods page) turns the album off, and `imported_folder` names another folder. Both count as soon as the file is saved; no restart needed.

## The lock screen

Take the phone out (**Up**, or up on the D-pad) and its screen shows the lock screen:

- the time and the day of the week, from the game's clock;
- the weather now (its icon, the temperature and the weather's name, as the game names it) and, beside it, the next four hours. Degrees are in the units the game uses;
- the reminders: how many there are, in the home screen's own words ("8 Notifications"), and the first five. Each shows who it is from and, where the game names it, what it is ("Call", "View article"). The list shows them all;
- behind it, the photo set for the lock screen in the wallpaper window, if there is one.

| Key (controller) | What it does |
| --- | --- |
| Up again (D-pad up) | opens the phone's home, as usual |
| Up twice quickly | opens the phone's home straight away |
| Space or Enter (X or A) | lists the reminders; again: back |
| Down (D-pad down) | in the list: the next page |
| Back (B) | puts the phone away |

The lock screen shows only when you take the phone out yourself. When the game brings the phone out (a call, a mission), it opens as it always did, and a call that comes in while the lock screen is up unlocks the phone.

Holding Up is left to the game, which uses it for the WAiNK scanner.

The game's own Reminders box stays on the phone's home screen: the home screen's layout comes from the game's files, and the lock screen leaves it as it is.

`lock_screen=0` in `FramedVI.ini` (or Lock screen Off on the Manage Mods page) turns the lock screen off: the phone opens on its home, as it always did. A change counts as soon as the file is saved; no restart needed.

## The game's own wallpapers

To go back to one of the game's own wallpapers, choose it in the phone's Settings app: it takes the photo's place.

## Changing the keys

Every key can be changed in `FramedVI.ini`, in the plugin's folder. A saved change works at once, without restarting the game. The controller's buttons can't be changed.

With **Manage Mods** installed (a separate plugin), the pause menu has a Manage Mods page that lists FramedVI's keys and changes them in the game. Its Settings tab also turns the lock screen, the lock screen's photo and the Imported Photos album on and off.

## Settings (FramedVI.ini)

The file is in the plugin's `FramedVI` folder in VODKA's mods folder (see [What you need](#what-you-need)). The keys, `lock_screen`, `lock_screen_photo`, `imported_photos` and `imported_folder` are read again whenever it is saved; the other settings when the game starts.

| Setting | What it does |
| --- | --- |
| `aspect=0.64` | width/height of the part shown (the phone screen is about 0.64) |
| `max_height=1280` | the tallest a wallpaper is kept, in pixels (up to 2048) |
| `tips=1` | `0` turns the tips off |
| `gallery_key=P` | with one of your photos open in the Gallery, opens the wallpaper window (not an arrow or Space: the Gallery uses them) |
| `move_left_key=Left`, `move_right_key=Right` | move the part left and right |
| `move_up_key=Up`, `move_down_key=Down` | move it up and down |
| `zoom_out_key=`, `zoom_in_key=` | zoom out and in; none by default (the mouse wheel, Num - and Num + zoom) |
| `fit_key=F` | fit |
| `set_key=Space` | set the photo as the wallpaper |
| `cancel_key=R` | close the window (Esc always does too) |
| `lock_screen=1` | the lock screen when you take the phone out; `0`: the phone opens on its home, as it always did |
| `lock_screen_photo=1` | the photo set for the lock screen shows behind it; `0`: the lock screen's own background, and the photo is kept for when it's on again |
| `imported_photos=1` | the Imported Photos album in the phone's Gallery; `0`: no album (a picture already set as wallpaper stays) |
| `imported_folder=` | the folder with its pictures; empty: `Imported Photos` in your Pictures folder. A path such as `D:\Wallpapers` names another one, which the mod doesn't make for you |

A key is a letter, a digit, Num0-Num9, F1-F4, F11-F24, Delete, Home, End, PageUp, PageDown, Left, Right, Up and Down (the arrows), Space, or the character a key types without Shift (Ö, Ä, +, - and so on). Empty turns it off. F5-F10 (VODKA's keys), Insert (VISE's menu), and Å and ´ (VODKA's `[` and `]` on a Nordic keyboard) are refused. The file can be saved as UTF-8 or ANSI.

## Files

- `<VODKA>\plugins\FramedVI.asi`: the plugin. `<VODKA>` is the folder with `vodka.exe` and VISE's `vise_core.dll`.
- `<VODKA>\scripts\framedvi_lock_screen.luau`: the lock screen, a VISE script.
- `<VODKA>\scripts\framedvi_lock_screen\atlas.png`: the lock screen's picture.
- In `FramedVI` under the mods folder VODKA is given (`LARP_MODS_DIR`, else `%LOCALAPPDATA%\larp\mods`), made at the first start; with the current launcher that is `<VODKA>\mods\FramedVI`:
  - `FramedVI.ini`: the settings;
  - `modsettings.ini`: how the Manage Mods page shows this mod and its keys;
  - `state.ini`: the last choice, the part of it shown, the darkness, and the phone's own wallpaper.

The plugin only reads your photos and pictures. It never changes or moves them.

## Removing it

Delete `FramedVI.asi` from VODKA's `plugins` folder, and `framedvi_lock_screen.luau` and the `framedvi_lock_screen` folder from its `scripts` folder. If you like, also delete its `FramedVI` folder in VODKA's mods folder (with the current launcher, the `mods` folder beside `plugins`). The phone goes back to its own wallpaper, and opens without the lock screen, at the next start. Your photos stay in the game's gallery, and your pictures in their folder.

## How it works

- The game keeps the Camera app's gallery (up to 32 photos) in `%LOCALAPPDATA%\larp\data\7952987A\storage`, two files per photo: `GA812_<id>` or `GA811_<id>` (536x536) and `GA412_<id>` or `GA411_<id>` (960x536, with blurred sides). Each is a JPEG in the game's photo container. The plugin uses the square one, so the part you choose is always the photo itself.
- The Gallery key reads the Gallery app's state from the game's memory, so it works only with GTA VI Xbox 1.0.2.1. The plugin checks the game's build and the code it calls at start, and turns the key off for any other build.
- The Imported Photos album is made in the game's memory. The plugin reads the folder on a thread of its own with Windows' picture decoders and hands small copies to VISE, which makes game textures of them. While the Gallery builds its list of albums, the plugin (through one of VISE's hooks for plugins) adds one more album to it, with those pictures; the game's own script then shows it like the albums the game comes with. Nothing of it is saved, and no file of the game is changed. The game's build and every piece of code this uses are checked first, and on any other build there is no album.
- A wallpaper chosen in the phone's Settings app is seen through VISE's hooks for plugins and its phone state. The window is drawn with VISE's overlay and UI drawing tables.
- The plugin answers three of `vodka.exe`'s calls itself, by pointing its imports at its own functions (in memory only). While the window is open, `GetForegroundWindow` answers that no window is in front, and `XInputGetState` that nothing is pressed. While a photo is open, `GetAsyncKeyState` answers that the key that opens the window is up. The rest of the time all three go on as before.
- A cursor that another mod holds on one spot (RefinedVI does, for looking around with the mouse) is let go while the window is open, and the mouse wheel's messages don't reach the game's window. In the game's pause menu VISE's updates for plugins stand still while its overlay is still drawn: that is how the window knows that the game is paused. It shows and holds nothing then, and closes when the game goes on.
- The lock screen is a VISE script, `framedvi_lock_screen.luau`. It draws into a screen of its own that is put on the phone in place of the phone's screen, and given back when you unlock: the way [Phone Kit](https://github.com/dazacode/phone-kit) shows its apps, worked out by vise-trailer and Palmshift. VISE writes the phone's home screen to its log each time the phone builds it; the plugin finds that line and tells the script, which reads the reminders with VISE's checked reads (they can't crash the game). The plugin also tells it `lock_screen`, again whenever the file is saved, and hands it the lock screen's photo, through VISE's events.
- The lock screen's picture (the background, the weather icons and signs, the clock's digits) is drawn by `src\tools\make_atlas.py`, not taken from the game.
- The plugin writes to VISE's log, `<VODKA>\vise.log`, in lines starting `[FramedVI]`, and the lock screen in lines starting `[framedvi_lock_screen]`.

## Building from source

You need Visual Studio 2022 (or its Build Tools) with C++.

- `src\build.cmd` builds `FramedVI.asi` and `framedvi_test.exe`, a console test of the parts that need no game. Given a picture and an output path, the test also draws the window into pictures.
- `src\test\build_test.cmd` builds `fake_host.exe`, `album_test.exe` and a stand-in `vise_core.dll`, which drive the plugin the way VISE does; `album_test.exe` plays the phone's Gallery in a made-up game, with the pictures `src\test\make_pictures.py` makes (Python with Pillow). They are for these tests only. The stand-in has the name of VISE's core because the plugin finds VISE by that name; it stays in `src\test` and never goes beside `vodka.exe`.
- The lock screen's script, `scripts\framedvi_lock_screen.luau`, needs no building: VISE runs it as it is. `src\tools\make_atlas.py` draws its picture, `scripts\framedvi_lock_screen\atlas.png` (Python with Pillow, and the Roboto Medium font: `python -I -B src/tools/make_atlas.py --ttf <Roboto-Medium.ttf>`).

`src\include` holds VISE's headers (`vise.h` and `vise\game_ui.hpp`, under VISE's license in `VISE-LICENSE.txt`) and `modsettings.hpp`, the small header the plugin uses to put its keys on the Manage Mods page.

## Changes

**2.1.1**
- While a photo is open in the Gallery, the key that opens the wallpaper window (P) belongs to FramedVI alone. [RefinedVI](https://github.com/jazzuui/RefinedVI) opens the pause menu with P too: both opened at once, and neither could be closed again.
- The mouse works in the window beside RefinedVI, and the wheel changes no weapon meanwhile.
- The window closes when the game's pause menu opens over it.
- Update both files, `FramedVI.asi` and `scripts\framedvi_lock_screen.luau`.

**2.1.0**
- Imported Photos: your own pictures as an album in the phone's Gallery, from a folder on your PC (see [Your own pictures](#your-own-pictures-imported-photos)). The wallpaper window works on them as on the camera's photos.
- The lock screen shows your photo in its true colours. Before, its middle tones came out too light and washed out there. At the same Darkness the photo now looks darker than it did, as the wallpaper window shows it.
- New settings: `imported_photos` turns the album off, and `imported_folder` names another folder. A settings file of an earlier version gets both at the first start, and keeps the rest.
- Update both files, `FramedVI.asi` and `scripts\framedvi_lock_screen.luau`: the plugin says in `vise.log` when the lock screen's script is from another version.

**2.0.3**
- Holding Up is left to the game. FramedVI used to open the phone's home when Up was held for a second, but the game uses a held Up for the WAiNK scanner, so that did nothing useful. Up twice quickly still opens the home straight away.
- Update both files, `FramedVI.asi` and `scripts\framedvi_lock_screen.luau`: the plugin says in `vise.log` when the lock screen's script is from another version.

**2.0.2**
- The lock screen with VISE 0.9.5 and later: one press of Up on the keyboard counts as one. With no controller connected, these VISE versions read the keyboard's Up twice (as the key, and as the D-pad's up that VODKA makes of it for the game), so one press could count as Up twice: the phone came out on its home with no lock screen, and holding Up could fail to open the phone. Two quick presses are still Up twice.
- Update both files, `FramedVI.asi` and `scripts\framedvi_lock_screen.luau`: the plugin says in `vise.log` when the lock screen's script is from another version.

**2.0.1**
- The files have the mod's name now: `FramedVI.asi`, the lock screen's `framedvi_lock_screen.luau` with its `framedvi_lock_screen` folder, and the `FramedVI` folder in VODKA's mods folder, with `FramedVI.ini`. Coming from an earlier version, delete `PhoneWallpaper.asi`, and 2.0.0's `phone_wallpaper_lock_screen.luau` with its folder (see [Installing](#installing)).
- At its first start the plugin takes the settings and the photos you set from the old `PhoneWallpaper` folder.
- FramedVI stays off while `PhoneWallpaper.asi` is still in `plugins` (both would answer the same keys), and says so in `vise.log`.
- `modsettings.ini`, which the Manage Mods page reads, links to FramedVI's GitHub page.

**2.0.0**
- The mod is called FramedVI now (it was Phone Wallpaper). Its files keep their names, so an update needs nothing moved or renamed.
- A lock screen: taking the phone out shows the game's time, the weather and the phone's reminders, and Up again opens the phone (see [The lock screen](#the-lock-screen)). It is a VISE script that comes with the mod, `scripts\phone_wallpaper_lock_screen.luau`, with its picture in the folder of that name. `lock_screen` in `PhoneWallpaper.ini` turns it off.
- The wallpaper window offers the lock screen too: Tab (or Y) picks the home screen, the lock screen or both, and the photo set for the lock screen shows behind it. `lock_screen_photo` turns that photo off.
- A Darkness bar under each phone in the window: how dark that screen's photo is (the mouse, or LT and RT).
- A settings file of an earlier version gets `lock_screen` and `lock_screen_photo` at the first start, and keeps the rest.

**1.7.0**
- The Wallpaper tile is gone from the phone's home screen: photos are set from the Gallery. Its two settings went with it: `camera` and `pictures` (a folder of your own pictures, which only the tile offered). A settings file of an earlier version loses them at the first start and keeps the rest.
- The photo set last is still set again the next time you play.

**1.6.0**
- While the wallpaper window is open the game gets no keys, mouse or controller, as when you switch to another window, and the cursor shows.
- New keys in the window: the arrows move the part (it was J L I K), Space sets it (it was P, which now only opens the window), F fits it (it was Ö), and Esc or R close the window (it was N). U and O no longer zoom: the mouse wheel does (and Num - and Num +), and no key zooms unless you name one. A settings file of 1.4.1 to 1.5.2 gets these at the first start, but keeps a key that was changed.
- The mouse: drag the outline, or the picture on the phone, to move the part, and turn the wheel to zoom about the point under the cursor.
- A controller: the right stick's click opens the window from the Gallery; in the window the right stick or the D-pad move the part, LB and RB zoom, X fits, A sets and B closes. The window shows the controller's buttons once a controller is used, and the keys again once a key or the mouse is.
- The window's key list shows the arrow keys as one group, with the mouse beside them, and the mouse's wheel for the zoom.

**1.5.2**
- A wallpaper chosen in the phone's Settings app now shows: it takes the photo's place, even the one the app already shows as chosen. Before, the photo stayed until the tile went back to the phone's own wallpaper.

**1.5.0**
- The keys can be changed in the game, on the pause menu's Manage Mods page (Manage Mods plugin).
- A key changed in `PhoneWallpaper.ini` works at once.
- `gallery_key` can be given a key while the game runs, even when it was empty at start.
- An update that adds settings to `PhoneWallpaper.ini` keeps a key that was changed at the end of the file.

**1.4.1**
- The window's keys are J L, I K, U O and Ö (they were 4 6, 8 2, 7 9 and 5).
- A tap moves or zooms a quarter as much as before.
- A key can be named by the character it types, such as Ö.

**1.4.0**
- P in the Gallery opens the wallpaper window, where you choose the part and then set it.
- The keys that moved and zoomed the wallpaper itself are gone; the window's keys took their place.
- Camera photos are read from the square file, without the blurred sides.

## Thanks

- [Nagatito](https://github.com/Nagatito), whose [BetterSettings VI (BSVI)](https://github.com/Nagatito/bsvi) gave the idea of a folder of your own pictures. None of its code is used.
- [OpenRAGE](https://github.com/ragetools/openrage), which showed how the Gallery keeps its albums.
- [VISE](https://github.com/letilav0/VISE) by letilav0, and ViceHook: the album follows how VISE's own phone code finds and makes the game's script objects.

## License

FramedVI is under the [MIT license](LICENSE). It is built with VISE's headers, © 2026 letilav0, under [VISE's MIT license](src/include/VISE-LICENSE.txt). The lock screen's clock digits are drawn from the Roboto Medium font, by Christian Robertson, under the Apache License 2.0.
