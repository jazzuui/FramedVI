# Phone Wallpaper

A [VISE](https://github.com/letilav0/VISE) plugin for GTA VI (Xbox build 1.0.2.1, played on PC through VODKA). It puts the photos you take with the phone's camera on the phone as its wallpaper.

![The phone's home screen with a camera photo as its wallpaper](docs/phone-home.jpg)

- **From the Gallery:** open one of your photos and press **P**. A window opens where you choose the part of the photo the phone shows. Press **P** again to set it.
- **With the Wallpaper tile:** a tile on the phone's home screen steps through your photos.
- The photo is cut to the phone screen's shape, never stretched. Your choice is set again the next time you play.
- A wallpaper you pick in the phone's Settings app takes the photo's place.

**[Download Phone Wallpaper 1.5.2](https://github.com/jazzuui/PhoneWallpaper/releases/latest)**

## What you need

- GTA VI for Xbox, build 1.0.2.1, played through VODKA (tested with VODKA 0.7.6 from the Americas Launcher).
- VISE in VODKA's folder: `vise_core.dll` and a `plugins` folder beside `vodka.exe`. The plugin was tested in the game with VISE 0.9.0 and 0.7.0, as they come from [VISE's releases](https://github.com/letilav0/VISE/releases).

Phone Wallpaper adds one file to VISE's `plugins` folder and replaces none of VISE's files. VODKA itself is not changed either.

> [!IMPORTANT]
> **Tested only with the Americas Launcher.** Phone Wallpaper has only been tried with VODKA as the Americas Launcher installs and starts it. It hasn't been tested without the launcher.
>
> - It reads your camera photos from `%LOCALAPPDATA%\larp\data\7952987A\storage`, VODKA's usual data folder (or from under `LARP_DATA_DIR`, when that is set). A portable VODKA that keeps its `data` folder beside `vodka.exe` keeps the photos there, and the plugin won't find them.
> - It keeps its settings in `%LOCALAPPDATA%\larp\mods\PhoneWallpaper`. It makes that folder itself, with `larp` and `mods` if they don't exist yet.
> - In `vise.log`, the line that starts `[PhoneWallpaper] v1.5.2 ready` names both folders.

## Installing

1. Close the game.
2. Download `PhoneWallpaper-1.5.2.zip` from the [latest release](https://github.com/jazzuui/PhoneWallpaper/releases/latest) and open it.
3. Copy `PhoneWallpaper.asi` from the zip's `plugins` folder into the `plugins` folder beside `vodka.exe`. With the launcher, that folder is

   ```
   %LOCALAPPDATA%\AmericasLauncher\sources\vodka\target\release\plugins
   ```

   (paste it into File Explorer's address bar).
4. Start the game.

At the first start the plugin makes its own folder, `%LOCALAPPDATA%\larp\mods\PhoneWallpaper`, with its settings file.

## Setting a photo from the Gallery

Take a photo with the phone's camera. Open the phone, then the Gallery app, **My Photos**, and the photo. A small card at the left of the screen shows "P  Set as wallpaper...". Press **P** and the wallpaper window opens in the middle of the screen:

![The wallpaper window: the photo with the chosen part outlined, a phone showing that part, and the keys](docs/wallpaper-window.png)

*The window as the plugin draws it, here from its own test program. In the game it opens over the Gallery's photo view.*

On the left is the photo. The part that becomes the wallpaper is outlined (with lines in thirds), and the rest is dimmed. On the right, a phone shows exactly that part.

| Key | What it does |
| --- | --- |
| J and L | move the part left and right |
| I and K | move it up and down |
| U and O | zoom out and in (up to 4x; Num - and Num + work too) |
| Ö | fit: back to the biggest part, in the middle |
| P | set it as the wallpaper (the window closes) |
| N | close the window and change nothing |

A tap moves the part a little, and holding a key moves it steadily. A key that has nothing to do is shown faint. The window closes by itself when you leave the photo: back to the album, on to another photo, or when the phone closes. When the photo is already your wallpaper, the window starts from the part you chose for it.

Only your own photos (My Photos) can be set. The pictures the game comes with (the Personal album and the others) can't: under VODKA they exist only on the graphics card, where a plugin can't read them.

The game sees these keys too: VODKA reads the keyboard for the game itself, and no plugin can keep a key from it. In the Gallery's photo view, where the window opens, they do nothing in the game.

## The Wallpaper tile

Each tap on the **Wallpaper** tile sets the next photo:

newest photo → older photos → the phone's own wallpaper → newest photo again

A photo taken since your last tap always comes first, so you can take a photo, go back to the home screen and tap Wallpaper. A short tip names the photo by when it was taken. The tile shows the middle of each photo; to show another part, set the photo from the Gallery.

The tile sits after the phone's own apps. With other mods' tiles it can be on a later page of the home screen, which VISE's Next Page tile turns to.

## The game's own wallpapers

To go back to one of the game's own wallpapers, choose it in the phone's Settings app: it takes the photo's place.

## Changing the keys

Every key can be changed in `PhoneWallpaper.ini`, in the plugin's folder. A saved change works at once, without restarting the game.

With **Mod Settings** installed (a separate plugin), the pause menu has a Mod Settings page that lists Phone Wallpaper's keys and changes them in the game.

## Settings (PhoneWallpaper.ini)

The file is in `%LOCALAPPDATA%\larp\mods\PhoneWallpaper`. The keys are read again whenever it is saved; the other settings when the game starts.

| Setting | What it does |
| --- | --- |
| `camera=1` | `0` leaves the Camera app's photos out of the tile |
| `pictures=` | a folder of your own pictures (PNG, JPEG or BMP) to offer on the tile as well; empty: none |
| `aspect=0.64` | width/height of the part shown (the phone screen is about 0.64) |
| `max_height=1280` | the tallest a wallpaper is kept, in pixels (up to 2048) |
| `tips=1` | `0` turns the tips off |
| `gallery_key=P` | with one of your photos open in the Gallery, opens the wallpaper window; in the window, sets the photo |
| `move_left_key=J`, `move_right_key=L` | move the part left and right |
| `move_up_key=I`, `move_down_key=K` | move it up and down |
| `zoom_out_key=U`, `zoom_in_key=O` | zoom out and in |
| `fit_key=Ö` | fit |
| `cancel_key=N` | close the window |

A key is a letter, a digit, Num0-Num9, F1-F4, F11-F24, Delete, Home, End, PageUp, PageDown, or the character a key types without Shift (Ö, Ä, +, - and so on). Empty turns it off. F5-F10 (VODKA's keys), Insert (VISE's menu), and Å and ´ (VODKA's `[` and `]` on a Nordic keyboard) are refused. The file can be saved as UTF-8 or ANSI.

## Files

- `<VODKA>\plugins\PhoneWallpaper.asi`: the plugin, the only file it puts in VODKA's folder. `<VODKA>` is the folder with `vodka.exe` and VISE's `vise_core.dll`.
- In `%LOCALAPPDATA%\larp\mods\PhoneWallpaper` (or in `PhoneWallpaper` under `LARP_MODS_DIR`, when that is set), made at the first start:
  - `PhoneWallpaper.ini`: the settings;
  - `modsettings.ini`: how the Mod Settings page shows this plugin and its keys;
  - `state.ini`: the last choice, the part of it shown, and the phone's own wallpaper.

The plugin only reads your photos. It never changes or moves them.

## Removing it

Delete `PhoneWallpaper.asi` from VODKA's `plugins` folder and, if you like, the folder `%LOCALAPPDATA%\larp\mods\PhoneWallpaper`. The phone goes back to its own wallpaper at the next start. Your photos stay in the game's gallery.

## How it works

- The game keeps the Camera app's gallery (up to 32 photos) in `%LOCALAPPDATA%\larp\data\7952987A\storage`, two files per photo: `GA812_<id>` (536x536) and `GA412_<id>` (960x536, with blurred sides). Each is a JPEG in the game's photo container. The plugin uses the square one, so the part you choose is always the photo itself.
- The Gallery key reads the Gallery app's state from the game's memory, so it works only with GTA VI Xbox 1.0.2.1. The plugin checks the game's build and the code it calls at start, and turns the key off for any other build (the tile keeps working).
- A wallpaper chosen in the phone's Settings app is seen through VISE's hooks for plugins and its phone state. The window is drawn with VISE's overlay and UI drawing tables.
- The plugin writes to VISE's log, `<VODKA>\vise.log`, in lines starting `[PhoneWallpaper]`.

## Building from source

You need Visual Studio 2022 (or its Build Tools) with C++.

- `src\build.cmd` builds `PhoneWallpaper.asi` and `phone_wallpaper_test.exe`, a console test of the parts that need no game. Given a picture and an output path, the test also draws the window into pictures.
- `src\test\build_test.cmd` builds `fake_host.exe` and a stand-in `vise_core.dll`, which drive the plugin the way VISE does. They are for this test only. The stand-in has the name of VISE's core because the plugin finds VISE by that name; it stays in `src\test` and never goes beside `vodka.exe`.

`src\include` holds VISE's headers (`vise.h` and `vise\game_ui.hpp`, under VISE's license in `VISE-LICENSE.txt`) and `modsettings.hpp`, the small header the plugin uses to put its keys on the Mod Settings page.

## Changes

**1.5.2**
- A wallpaper chosen in the phone's Settings app now shows: it takes the photo's place, even the one the app already shows as chosen. Before, the photo stayed until the tile went back to the phone's own wallpaper.

**1.5.0**
- The keys can be changed in the game, on the pause menu's Mod Settings page (Mod Settings plugin).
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
