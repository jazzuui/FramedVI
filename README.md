# Phone Wallpaper

A [VISE](https://github.com/letilav0/VISE) plugin for GTA VI (Xbox build 1.0.2.1, played on PC through VODKA). It puts the photos you take with the phone's camera on the phone as its wallpaper.

> [!WARNING]
> Phone Wallpaper has been tested with one set of mods, and with a controller simulated through XInput (not yet with a physical one). It may not work with other mods, other versions of VODKA or VISE, or other keyboards and controllers. If something goes wrong, [remove it](#removing-it).

![The phone's home screen with a camera photo as its wallpaper](docs/phone-home.jpg)

- **From the Gallery:** open one of your photos and press **P** (on a controller, click the right stick). A window opens where you choose the part of the photo the phone shows, with the keyboard, the mouse or a controller. Press **Space** (or **A**) to set it.
- The photo is cut to the phone screen's shape, never stretched. Your choice is set again the next time you play.
- A wallpaper you pick in the phone's Settings app takes the photo's place.

**[Download Phone Wallpaper 1.7.0](https://github.com/jazzuui/PhoneWallpaper/releases/latest)**

## What you need

- A legal copy of the game's files: GTA VI for Xbox, build 1.0.2.1.
- VODKA, which plays the game on PC. 1.7.0 was tested with VODKA 0.8.1.
- VISE in VODKA's folder: `vise_core.dll` and a `plugins` folder beside `vodka.exe`. 1.7.0 was tested in the game with VISE 0.9.1. 1.6.0 was tested in the game with VISE 0.9.0 (a build with the pause-menu fixes of [letilav0/VISE#356](https://github.com/letilav0/VISE/pull/356), which this plugin doesn't use). 1.5.2 was tested with VISE 0.9.0 and 0.7.0 as they come from [VISE's releases](https://github.com/letilav0/VISE/releases).

**No game files are shared in any of my mods**, and I don't support the use of illegally obtained game files.

Phone Wallpaper adds one file to VISE's `plugins` folder.

> [!IMPORTANT]
> Phone Wallpaper has only been tested with VODKA as the Americas Launcher installs and starts it. It hasn't been tested without the launcher.
>
> - It reads your camera photos from `%LOCALAPPDATA%\larp\data\7952987A\storage`, VODKA's usual data folder (or from under `LARP_DATA_DIR`, when that is set). A portable VODKA that keeps its `data` folder beside `vodka.exe` keeps the photos there, and the plugin won't find them.
> - It keeps its settings in a `PhoneWallpaper` folder in VODKA's mods folder, which it makes itself. With the current launcher that is `%LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\mods\PhoneWallpaper`, in the `mods` folder beside `plugins`. Older launcher builds, and VODKA started without the launcher, use `%LOCALAPPDATA%\larp\mods\PhoneWallpaper`.
> - In `vise.log`, the line that starts `[PhoneWallpaper] v1.7.0 ready` names both folders.

## Installing

1. Close the game.
2. Download `PhoneWallpaper-1.7.0.zip` from the [latest release](https://github.com/jazzuui/PhoneWallpaper/releases/latest) and open it.
3. Copy `PhoneWallpaper.asi` from the zip's `plugins` folder into the `plugins` folder beside `vodka.exe`. With the launcher, that folder is

   ```
   %LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\plugins
   ```

   (paste it into File Explorer's address bar).
4. Start the game.

At the first start the plugin makes its own folder, `PhoneWallpaper` in VODKA's mods folder (with the current launcher, the `mods` folder beside `plugins`), with its settings file. Coming from an earlier version, the settings file loses the old Wallpaper tile's settings (`camera` and `pictures`) at the first start, and from 1.4.1 to 1.5.2 it also gets 1.6.0's keys; a key you changed stays yours.

## Setting a photo from the Gallery

Take a photo with the phone's camera. Open the phone, then the Gallery app, **My Photos**, and the photo. A small card at the left of the screen shows "P  Set as wallpaper..." ("RS" once you've used a controller). Press **P**, or click the right stick, and the wallpaper window opens in the middle of the screen:

![The wallpaper window: the photo with the chosen part outlined, a phone showing that part, and the keys](docs/wallpaper-window.png)

*The window as the plugin draws it, here from its own test program. In the game it opens over the Gallery's photo view.*

On the left is the photo. The part that becomes the wallpaper is outlined (with lines in thirds), and the rest is dimmed. On the right, a phone shows exactly that part. Below are the keys, or the controller's buttons once you use a controller.

| Keyboard and mouse | What it does |
| --- | --- |
| Arrow keys, or drag with the mouse | move the part (drag the outline on the photo, or the picture on the phone) |
| Mouse wheel | zoom in or out, up to 4x, about the point under the cursor (Num - and Num + zoom too) |
| F | fit: back to the biggest part, in the middle |
| Space | set it as the wallpaper (the window closes) |
| Esc or R | close the window and change nothing |

| Controller | What it does |
| --- | --- |
| Right stick or D-pad | move the part (the stick as fast as it's pushed) |
| LB and RB | zoom out and in |
| X | fit |
| A | set it as the wallpaper |
| B | close the window and change nothing |

A tap moves the part a little, and holding a key moves it steadily. A key that has nothing to do is shown faint. The window closes by itself when you leave the photo: back to the album, on to another photo, or when the phone closes. When the photo is already your wallpaper, the window starts from the part you chose for it.

**While the window is open the game gets no keys, mouse or controller**, and the cursor shows. The plugin tells VODKA that the game's window isn't the one in front, as when you switch to another window, and answers VODKA's controller reads that nothing is pressed. The game gets them all back when the window closes.

VISE's own menu opens with LB + D-pad Right (and RB + D-pad Left): to zoom and move at the same time, move with the right stick.

Only your own photos (My Photos) can be set. The pictures the game comes with (the Personal album and the others) can't: under VODKA they exist only on the graphics card, where a plugin can't read them.
I tried to make the other albums work too, but couldn't, so they're set aside for now. I might come back to it later.

### Controllers

A controller works the window when VODKA reads it through Windows' XInput, as with an Xbox controller. A PlayStation controller (DualShock 4 or DualSense) that VODKA reads itself is not held: it goes on working in the game while the window is open, and it doesn't work the window. With `SDL3.dll` beside `vodka.exe` (the Americas Launcher offers it as a runtime), VODKA reads every controller through SDL: a controller then doesn't work the window, and the keyboard and mouse still do. VISE's log says which it is: "a controller works the wallpaper window" or "a controller can't work the wallpaper window".

## The game's own wallpapers

To go back to one of the game's own wallpapers, choose it in the phone's Settings app: it takes the photo's place.

## Changing the keys

Every key can be changed in `PhoneWallpaper.ini`, in the plugin's folder. A saved change works at once, without restarting the game. The controller's buttons can't be changed.

With **Manage Mods** installed (a separate plugin), the pause menu has a Manage Mods page that lists Phone Wallpaper's keys and changes them in the game.

## Settings (PhoneWallpaper.ini)

The file is in the plugin's `PhoneWallpaper` folder in VODKA's mods folder (see [What you need](#what-you-need)). The keys are read again whenever it is saved; the other settings when the game starts.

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

A key is a letter, a digit, Num0-Num9, F1-F4, F11-F24, Delete, Home, End, PageUp, PageDown, Left, Right, Up and Down (the arrows), Space, or the character a key types without Shift (Ö, Ä, +, - and so on). Empty turns it off. F5-F10 (VODKA's keys), Insert (VISE's menu), and Å and ´ (VODKA's `[` and `]` on a Nordic keyboard) are refused. The file can be saved as UTF-8 or ANSI.

## Files

- `<VODKA>\plugins\PhoneWallpaper.asi`: the plugin. `<VODKA>` is the folder with `vodka.exe` and VISE's `vise_core.dll`.
- In `PhoneWallpaper` under the mods folder VODKA is given (`LARP_MODS_DIR`, else `%LOCALAPPDATA%\larp\mods`), made at the first start; with the current launcher that is `<VODKA>\mods\PhoneWallpaper`:
  - `PhoneWallpaper.ini`: the settings;
  - `modsettings.ini`: how the Manage Mods page shows this plugin and its keys;
  - `state.ini`: the last choice, the part of it shown, and the phone's own wallpaper.

The plugin only reads your photos. It never changes or moves them.

## Removing it

Delete `PhoneWallpaper.asi` from VODKA's `plugins` folder and, if you like, its `PhoneWallpaper` folder in VODKA's mods folder (with the current launcher, the `mods` folder beside `plugins`). The phone goes back to its own wallpaper at the next start. Your photos stay in the game's gallery.

## How it works

- The game keeps the Camera app's gallery (up to 32 photos) in `%LOCALAPPDATA%\larp\data\7952987A\storage`, two files per photo: `GA812_<id>` or `GA811_<id>` (536x536) and `GA412_<id>` or `GA411_<id>` (960x536, with blurred sides). Each is a JPEG in the game's photo container. The plugin uses the square one, so the part you choose is always the photo itself.
- The Gallery key reads the Gallery app's state from the game's memory, so it works only with GTA VI Xbox 1.0.2.1. The plugin checks the game's build and the code it calls at start, and turns the key off for any other build.
- A wallpaper chosen in the phone's Settings app is seen through VISE's hooks for plugins and its phone state. The window is drawn with VISE's overlay and UI drawing tables.
- While the window is open, the plugin answers two of `vodka.exe`'s calls itself, by pointing its imports at its own functions (in memory only): `GetForegroundWindow` answers that no window is in front, and `XInputGetState` that nothing is pressed. The rest of the time both go on as before.
- The plugin writes to VISE's log, `<VODKA>\vise.log`, in lines starting `[PhoneWallpaper]`.

## Building from source

You need Visual Studio 2022 (or its Build Tools) with C++.

- `src\build.cmd` builds `PhoneWallpaper.asi` and `phone_wallpaper_test.exe`, a console test of the parts that need no game. Given a picture and an output path, the test also draws the window into pictures.
- `src\test\build_test.cmd` builds `fake_host.exe` and a stand-in `vise_core.dll`, which drive the plugin the way VISE does. They are for this test only. The stand-in has the name of VISE's core because the plugin finds VISE by that name; it stays in `src\test` and never goes beside `vodka.exe`.

`src\include` holds VISE's headers (`vise.h` and `vise\game_ui.hpp`, under VISE's license in `VISE-LICENSE.txt`) and `modsettings.hpp`, the small header the plugin uses to put its keys on the Manage Mods page.

## Changes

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

## License

Phone Wallpaper is under the [MIT license](LICENSE). It is built with VISE's headers, © 2026 letilav0, under [VISE's MIT license](src/include/VISE-LICENSE.txt).
