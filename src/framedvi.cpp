// FramedVI.asi, FramedVI's plugin: your photos on the phone's home and lock
// screens. A VISE native plugin for GTA VI (1.0.2.1) running under VODKA.
//
// The mod was called Phone Wallpaper up to 1.8.0, and in 2.0.0 its files
// still had that name (PhoneWallpaper.asi, <mods>\PhoneWallpaper and its
// FramedVI.ini). From 2.0.1 they are FramedVI's: the first start takes
// the settings from the old folder, and the plugin stays off while
// PhoneWallpaper.asi is still beside it (see "the mod's old name").
//
// Sets a photo of yours as the phone's wallpaper from the phone's Gallery
// app: the wallpaper window (below) shows the part of it the phone will show.
// 1.2.0 to 1.6.0 also put a "Wallpaper" tile on the phone's home grid that
// went through the photos a tap at a time; 1.7.0 has no tile, nor its
// settings (camera, pictures: an older settings file loses them).
//
// Photos: the ones taken with the phone's Camera app. The game keeps its
// gallery in the title's storage folder,
//   %LOCALAPPDATA%\larp\data\7952987A\storage (LARP_DATA_DIR moves it),
// one file per photo and size (see "gallery" below); of a photo's sizes the
// one that keeps the most of the phone screen's shape is used. A photo is
// read, cut to the part chosen (the phone screen's shape) and scaled on a
// thread of ours, then handed to VISE as pixels (picture_rgba): nothing is
// written into the game's or VISE's folders.
//
// Settings: <mods>\FramedVI\FramedVI.ini (written with its
// defaults when missing); the picture chosen is kept in state.ini beside it
// and set again at the next start. <mods> is LARP_MODS_DIR, or
// %LOCALAPPDATA%\larp\mods.
//
// From the Gallery (1.3.0): with one of your photos open in the phone's
// Gallery app (My Photos), P (gallery_key) opens the wallpaper window (1.4.0),
// as does a controller's right stick click (1.6.0): the photo with the part
// the phone will show outlined (the rest dimmed), and a phone showing that
// part. The arrows move the part (1.6.0; J L I K from 1.4.1, 4 6 8 2 in
// 1.4.0), U O zoom, F fits it again, Space sets it as the wallpaper, and Esc
// or R closes the window (1.6.0; Ö, P and N before); the mouse drags the
// outline (or the picture on the phone) and its wheel zooms (1.6.0). A
// controller works it too (1.6.0): the right stick or the D-pad move, LB and
// RB zoom, X fits, A sets and B cancels. The window shows the controller's
// buttons once a controller is used, and the keys again once a key or the
// mouse is. state.ini keeps the part. The photo is read from its gallery file
// (see "gallery"). The pictures the game comes with (Personal and the other
// albums) are not offered: under VODKA they live on the graphics card only,
// out of a plugin's reach.
//
// Imported Photos (2.1.0): an album of the mod's own in the Gallery, with the
// newest pictures of a folder on the PC ("Imported Photos" in the player's
// Pictures folder; imported_folder names another). The window works on them as
// on a photo: the file itself is read again for it, turned upright, and what
// is see-through in it is black. imported_photos turns the album off, as does
// Manage Mods. The album is imported_photos.cpp's.
//
// The lock screen (2.0.0; up to then Phone Lock Screen, a mod of its own):
// taking the phone out shows a lock screen with the game's time, the weather
// and the phone's reminders; Up again opens the phone. The mod's script draws
// it (scripts\framedvi_lock_screen.luau, its pictures in the folder of
// that name). This plugin gives the script what a script can't get by
// itself: the phone's home screen, for the reminders (VISE's log says where
// it is, see "the phone's own wallpaper"), and lock_screen from the settings,
// which turns the lock screen off (see "the lock screen"). Manage Mods shows
// the script as part of this mod (its name starts with the mod's).
//
// A photo on the lock screen (1.8.0): the window also offers the lock screen.
// Tab (or a controller's Y, or a click on it) switches between the home
// screen, the lock screen and both; the outline takes the shape of the screen
// chosen. The plugin hands the script the photo, cut to the lock screen's
// shape, as a picture of VISE's. state.ini keeps it and its part;
// lock_screen_photo in the settings turns it off (the lock screen's own
// background), as does Manage Mods.
//
// The darkness (1.8.0): a bar under each phone in the window sets how dark
// its screen's photo is, 0 to 80 %: dragged with the mouse (or its wheel on
// it), or LT (lighter) and RT (darker) on a controller. The home screen's
// photo is darkened itself; the lock screen's script is told how strong to
// draw its black over the lock screen's (30 % until set). state.ini keeps
// both.
//
// Keys, mouse and controller: VODKA reads the keyboard and the mouse for the
// game itself (it turns the arrows, WASD, IJKL, Enter, Space, Esc, Backspace,
// Tab, the wheel and more into the controller, and takes [ ] and F5-F10;
// VISE's menu is Insert), but only while the game's window is the one in
// front; and a controller through XInput (VISE's stand-in xinput1_4.dll in
// between). While the wallpaper window is open (1.6.0) the plugin tells
// vodka.exe that no window is in front and that the controller has nothing
// down (see "holding the game's input"): VODKA lets go of the mouse and the
// cursor shows, and the game gets no keys, mouse buttons, wheel or
// controller, as when the player switches to another window. So the keys and
// buttons the window uses are its own while it is open; while the card offers
// the window, the right stick's click is the plugin's, and so is the key that
// opens it (2.1.1: another mod can have that key for something else; see "the
// key that opens the window"). A key can also be
// named by the character it types without Shift: Ö is the key that types it
// on the keyboard's layout (VK_OEM_3 on a Finnish one). A card at the left of
// the screen offers P (or the right stick's click) while a photo is open. The
// window and the card are drawn on VISE's overlay; the photo in it is a
// canvas of VISE's (vise_core_get_ui_bridge).
//
// Manage Mods (since 1.5.0): the pause menu's Manage Mods page
// (ManageMods.asi) lists this mod and changes its keys. modsettings.ini
// beside the settings tells it which keys there are (written at start when
// it is missing or not this version's); the page writes a changed key into
// FramedVI.ini, and the keys are read again within half a second of
// the file changing (the other settings still at the next start). The keys a
// setting can name are the page's too (modsettings.hpp).
//
// The phone's own wallpaper: VISE has no call that gives it, and once a
// wallpaper is set VISE writes that one over whatever the game puts there
// for the rest of the run. So the first time the phone opens in a run, before
// anything is set, the plugin reads the game's own key from the home object
// (VISE logs where it is: "game ui phone: home registered home=<address>";
// read_log, VISE ABI 1.7). A picture set again from the last run waits for
// that moment. The key is kept in state.ini for a run where it cannot be read.
//
// The phone's Settings app (1.5.2): the wallpaper chosen there is the phone's
// own, and it now takes the photo's place. Before, VISE kept writing the
// photo over it (see "the phone's Settings app" below for how the plugin sees
// the game's choice). That holds for the wallpaper the Settings app shows
// ticked too (the phone's own already): VISE's phone state says when the
// Settings app is open, and a write of it there is a choice.
//
// Build: build.cmd (MSVC, x64), with imported_photos.cpp, VISE's sdk/include
// and core/include, and modsettings.hpp (all in include\).

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <Xinput.h>
#include <intrin.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <vise.h>
#include <vise/game_ui.hpp>
#include <modsettings.hpp>

#include "game_memory.hpp"
#include "imported_photos.hpp"
#include "picture_file.hpp"

#include <algorithm>
#include <atomic>
#include <memory>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace {

constexpr const char* kVersion = "2.1.1";
// phone_home_background_01, the phone's first stock wallpaper: "the phone's
// own" when the one the game shows was never read.
constexpr uint64_t kStockWallpaper = 0xC58E8A5D46542B25ull;
// The home object's _wallpaperTiledTextureId, from the address VISE logs
// (its field base, the object + 8): VISE writes wallpapers there too
// (phone_field_wallpaper in its game_ui.cpp).
constexpr uint64_t kHomeWallpaperField = 0x50;
// The home object's class type, at +0x18 of the class its first 8 bytes point
// to (VISE checks the same: phone_class_home).
constexpr uint32_t kHomeClass = 0x910D6A0F;
// The game's function that tells the UI a field of a script object changed,
// and its first bytes (VISE's phone.field_impl): see "the phone's Settings app".
constexpr uint64_t kNotifyRva = 0x1517F10;
constexpr uint8_t kNotifyStart[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x89, 0xCE, 0xE8};
// The phone home's Settings tile, as VISE's phone state names a focused tile:
// JOAAT "settings".
constexpr uint32_t kSettingsTile = 0xA4FEB6F7;
// How long after VISE's log gave a new home the game's writes to it are the
// home's building, not a choice (they come in the same frame).
constexpr double kBuildQuiet = 0.5;
// How long the Settings app must have been open before a write of the
// phone's own key there is a choice: a page of the home turned from the
// Settings tile leaves no tile focused for a frame or two, which looks the
// same. A choice comes seconds after the app opens.
constexpr double kSettingsSettle = 0.5;
// How long the phone stays open, in a run, before the wait for the phone's
// own wallpaper ends without it.
constexpr double kOwnWait = 2.0;
constexpr int32_t kNoticeTip = 0;
// VISE refuses wallpaper pictures over 2048 px a side.
constexpr uint32_t kMaxSide = 2048;
// The most a wallpaper is zoomed into its picture (the wallpaper window).
constexpr double kMaxZoom = 4.0;
// The window's copy of a photo: at most this big (VISE's canvases: 1024 a
// side, a million pixels).
constexpr uint32_t kPreviewSide = 1024;
constexpr double kPreviewPixels = 1024.0 * 1024.0;

// The lock screen (1.8.0; see "the lock screen"). Its script draws on all of
// the phone's 690 x 1206 screen, so its photo has that shape.
constexpr double kLockAspect = 690.0 / 1206.0;
// What the lock screen's script draws over the photo unless told otherwise
// (black, this strong), so its clock and cards stay readable: the lock
// screen's darkness until the window's bar sets another.
constexpr float kLockDim = 0.30f;
// The darkness the window's bars set (1.8.0): black over the photo, at most
// this strong. The home screen's photo is darkened itself; the lock screen's
// script is told how strong to draw its black over the lock screen's.
constexpr double kMaxDim = 0.8;
// The controller's triggers move the darkness this much a second, pressed
// all the way; one notch of the mouse wheel on a bar, this much.
constexpr double kDimSpeed = 0.35;
constexpr double kWheelDim = 0.05;
// The screens the window can set a photo on, in the order Tab goes through
// them, as state.ini names them and as the window does.
enum Target : int { kHomeScreen = 0, kLockScreen = 1, kBothScreens = 2, kTargets };
const char* const kTargetNames[kTargets] = {"home", "lock", "both"};
const char* const kTargetLabels[kTargets] = {"Home screen", "Lock screen", "Both"};

// Why a picture is being read.
enum Why : uint8_t { kRestore = 0, kGallery = 1 };

// The wallpaper window's keys, in the settings' order.
enum EditorKey : int { kLeft = 0, kRight, kUp, kDown, kZoomOut, kZoomIn, kFit, kSet, kCancel, kEditorKeys };
const wchar_t* const kEditorKeyNames[kEditorKeys] = {L"move_left_key", L"move_right_key", L"move_up_key",
                                                     L"move_down_key", L"zoom_out_key",   L"zoom_in_key",
                                                     L"fit_key",       L"set_key",        L"cancel_key"};
// No key zooms unless one is named: the mouse wheel, Num - and Num + do (and a
// controller's LB and RB).
const wchar_t* const kEditorKeyDefaults[kEditorKeys] = {L"Left", L"Right", L"Up", L"Down", L"",
                                                        L"",     L"F",     L"Space", L"R"};
// One notch of the mouse wheel in the window zooms this many times.
constexpr double kWheelZoom = 1.1;
// While the wallpaper window is drawn the game's input is held this long past
// each frame (ms); once it closes, while a key or button it uses is still
// down, at most this long (ms).
constexpr uint64_t kHoldMs = 400;
constexpr uint64_t kReleaseMs = 1000;
// (2.1.1) While the card offers the window, its key is kept from the game this
// long past each frame (ms).
constexpr uint64_t kTakeKeyMs = 300;
// (2.1.1) The game is paused (its pause menu is open) when VISE's tick, which
// stands still then, has not come for this long (ms) and this many frames of
// the overlay (a game that stutters draws none either).
constexpr uint64_t kPausedMs = 500;
constexpr uint32_t kPausedFrames = 15;
// The controller in the wallpaper window (1.6.0), by XInput's buttons: the
// D-pad and the right stick move the part, LB and RB zoom, X fits, A sets
// and B cancels. While the card offers the window, the right stick's click
// opens it.
constexpr WORD kPadFit = XINPUT_GAMEPAD_X;
constexpr WORD kPadSet = XINPUT_GAMEPAD_A;
constexpr WORD kPadCancel = XINPUT_GAMEPAD_B;
constexpr WORD kPadZoomOut = XINPUT_GAMEPAD_LEFT_SHOULDER;
constexpr WORD kPadZoomIn = XINPUT_GAMEPAD_RIGHT_SHOULDER;
constexpr WORD kPadOpen = XINPUT_GAMEPAD_RIGHT_THUMB;
// Y switches the screen the photo goes to (1.8.0), as Tab does.
constexpr WORD kPadScreen = XINPUT_GAMEPAD_Y;
// What of a controller the window and the card use: while one of these is
// down (or the right stick pushed) once the window closes, the game's input
// stays held (the release hold).
constexpr WORD kPadWindow = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN | XINPUT_GAMEPAD_DPAD_LEFT |
                            XINPUT_GAMEPAD_DPAD_RIGHT | kPadFit | kPadSet | kPadCancel | kPadZoomOut | kPadZoomIn |
                            kPadOpen | kPadScreen;
// VODKA asks XInput about its controllers at each poll, and about an empty
// slot once a second: asked within this long (ms), it reads them that way.
constexpr uint64_t kPadAskedMs = 3000;
// A stick or trigger past these counts as the controller used (a stick at
// rest can lean a little; its dead zone for moving is XInput's own).
constexpr int kStickUsed = 14000;
constexpr int kTriggerUsed = 64;

// ---------------------------------------------------------------- text ----

std::string utf8(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                      nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<std::size_t>(std::max(n, 0)), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(),
                            n, nullptr, nullptr);
    return out;
}

std::wstring wide(const std::string& text)
{
    if (text.empty())
        return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                      nullptr, 0);
    std::wstring out(static_cast<std::size_t>(std::max(n, 0)), L'\0');
    if (n > 0)
        MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(),
                            n);
    return out;
}

// A line of a settings file: UTF-8, or else Windows' ANSI code page (what
// Notepad saves as "ANSI").
std::wstring wide_line(const std::string& text)
{
    if (text.empty())
        return {};
    const int size = static_cast<int>(text.size());
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, nullptr, 0) > 0)
        return wide(text);
    const int n = MultiByteToWideChar(CP_ACP, 0, text.data(), size, nullptr, 0);
    std::wstring out(static_cast<std::size_t>(std::max(n, 0)), L'\0');
    if (n > 0)
        MultiByteToWideChar(CP_ACP, 0, text.data(), size, out.data(), n);
    return out;
}

std::wstring trim(const std::wstring& text)
{
    const auto first = text.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos)
        return {};
    const auto last = text.find_last_not_of(L" \t\r\n");
    return text.substr(first, last - first + 1);
}

std::wstring lower(std::wstring text)
{
    if (!text.empty())
        CharLowerBuffW(text.data(), static_cast<DWORD>(text.size()));
    return text;
}

std::wstring env(const wchar_t* name)
{
    std::wstring value(32767, L'\0');
    const DWORD n = GetEnvironmentVariableW(name, value.data(), static_cast<DWORD>(value.size()));
    if (n == 0 || n >= value.size())
        return {};
    value.resize(n);
    return trim(value);
}

bool is_off(const std::wstring& value)
{
    const auto v = lower(trim(value));
    return v == L"0" || v == L"off" || v == L"false" || v == L"no";
}

// ------------------------------------------------------------- files ----

// key=value lines (UTF-8); ';' and '#' start comments, [sections] are ignored.
using Pairs = std::vector<std::pair<std::wstring, std::wstring>>;

std::optional<std::string> read_file(const std::wstring& path, DWORD max_bytes)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return std::nullopt;
    LARGE_INTEGER size{};
    std::optional<std::string> out;
    if (GetFileSizeEx(file, &size) && size.QuadPart >= 0 && size.QuadPart <= max_bytes) {
        std::string bytes(static_cast<std::size_t>(size.QuadPart), '\0');
        DWORD got = 0;
        if (bytes.empty() ||
            (ReadFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &got, nullptr) &&
             got == bytes.size()))
            out = std::move(bytes);
    }
    CloseHandle(file);
    return out;
}

Pairs parse_pairs(const std::string& bytes)
{
    std::string text = bytes;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF)
        text.erase(0, 3);
    Pairs pairs;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const auto line = trim(wide_line(text.substr(start, end - start)));
        start = end + 1;
        if (line.empty() || line[0] == L';' || line[0] == L'#' || line[0] == L'[')
            continue;
        const auto eq = line.find(L'=');
        if (eq == std::wstring::npos)
            continue;
        pairs.emplace_back(lower(trim(line.substr(0, eq))), trim(line.substr(eq + 1)));
    }
    return pairs;
}

std::wstring lookup(const Pairs& pairs, const wchar_t* key, const std::wstring& fallback = {})
{
    for (auto it = pairs.rbegin(); it != pairs.rend(); ++it) {
        if (it->first == key)
            return it->second;
    }
    return fallback;
}

// Writes beside and renames, so a reader never sees half a file.
bool write_file(const std::wstring& path, const std::string& bytes)
{
    const auto part = path + L".part";
    HANDLE file = CreateFileW(part.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    DWORD wrote = 0;
    const bool ok = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &wrote, nullptr) &&
                    wrote == bytes.size();
    CloseHandle(file);
    if (!ok || !MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(part.c_str());
        return false;
    }
    return true;
}

bool make_folders(const std::wstring& folder)
{
    if (folder.empty())
        return false;
    const DWORD attributes = GetFileAttributesW(folder.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES)
        return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    const auto slash = folder.find_last_of(L"\\/");
    if (slash != std::wstring::npos && slash > 2)
        make_folders(folder.substr(0, slash));
    return CreateDirectoryW(folder.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
}

// ----------------------------------------------------------- settings ----

// The keys: gallery_key and the wallpaper window's. Read at start, and again
// whenever FramedVI.ini changes (the pause menu's Manage Mods page
// writes it): each read makes a new Keys, handed to the threads whole.
struct Keys {
    uint32_t gallery = 'P';       // opens the wallpaper window (0: off)
    std::string gallery_name = "P";
    // The wallpaper window's keys (EditorKey order; 0: none) and their labels.
    // Esc cancels as well, and the mouse wheel, Num - and Num + zoom.
    uint32_t editor[kEditorKeys] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, 0, 0, 'F', VK_SPACE, 'R'};
    std::string labels[kEditorKeys] = {"Left", "Right", "Up", "Down", "", "", "F", "Space", "R"};
};

struct Settings {
    std::wstring gallery;         // where the game keeps the Camera app's photos
    double aspect = 0.64;         // width / height of the part shown
    uint32_t max_height = 1280;   // the tallest a wallpaper is kept
    bool tips = true;             // a tip naming the photo once it is set
    bool lock_screen = true;      // the lock screen when the phone comes out (2.0.0; read again when it changes)
    bool lock_photo = true;       // the lock screen's photo shows there (1.8.0; read again when it changes)
    bool imported = true;         // the Imported Photos album (2.1.0; read again when it changes)
    std::wstring imported_folder; // its folder, as the file names it (empty: Pictures\Imported Photos; the same)
    Keys keys;
};

// The settings file's first line, and the one up to 2.0.0 (the mod's old
// name), swapped for it by upgrade_settings.
const char kHeaderLine[] = "; FramedVI (VISE plugin FramedVI.asi): settings, read at game start.\r\n";
const char kHeaderLine200[] = "; PhoneWallpaper (VISE plugin PhoneWallpaper.asi): settings, read at game start.\r\n";

const char kDefaultSettings[] =
    "; FramedVI (VISE plugin FramedVI.asi): settings, read at game start.\r\n"
    ";\r\n"
    "; aspect: width / height of the part of each picture shown (its middle).\r\n"
    ";   The phone's screen is about 0.64.\r\n"
    "aspect=0.64\r\n"
    "; max_height: the tallest a wallpaper is kept, in pixels (up to 2048).\r\n"
    "max_height=1280\r\n"
    "; tips: 1 shows a tip naming the photo once it is set, 0 does not.\r\n"
    "tips=1\r\n";

// What 1.2.0 to 1.6.0 had in that block too, for the Wallpaper tile (gone in
// 1.7.0): the comments of camera and pictures (their lines go as well,
// whatever they say), and the tips comment of then, with the one of now.
const char kCameraComment160[] =
    "; camera: 1 offers the photos taken with the phone's Camera app (the game keeps\r\n"
    ";   them in %LOCALAPPDATA%\\larp\\data\\7952987A\\storage), 0 does not.\r\n";
const char kPicturesComment160[] =
    "; pictures: a folder of your own pictures (PNG, JPEG or BMP) to offer as well.\r\n"
    ";   Empty: none.\r\n";
const char kTipsLine160[] = "; tips: 1 shows a tip naming the picture after each tap, 0 does not.\r\n";
const char kTipsLine[] = "; tips: 1 shows a tip naming the photo once it is set, 0 does not.\r\n";

// Added in 1.3.0 (appended to a file an older version wrote); its comment as
// 2.1.0 has it.
#define PW_GALLERY_COMMENT \
    "; gallery_key: with a photo of yours open in the phone's Gallery app (My Photos or\r\n" \
    ";   Imported Photos), opens the wallpaper window (so does a controller's right\r\n" \
    ";   stick click). A letter, a digit, Num0-Num9, F1-F24 (not F5-F10, VODKA's),\r\n" \
    ";   Delete, Home, End, PageUp or PageDown. Empty: off.\r\n"
const char kGalleryComment[] = PW_GALLERY_COMMENT;
const char kGallerySettings[] = "\r\n" PW_GALLERY_COMMENT "gallery_key=P\r\n";
#undef PW_GALLERY_COMMENT
// That comment as 1.6.0 to 2.0.3 wrote it (the camera's photos alone), swapped
// for the one above.
const char kGalleryComment203[] =
    "; gallery_key: with a photo of yours open in the phone's Gallery app (My Photos),\r\n"
    ";   opens the wallpaper window (so does a controller's right stick click).\r\n"
    ";   A letter, a digit, Num0-Num9, F1-F24 (not F5-F10, VODKA's), Delete, Home,\r\n"
    ";   End, PageUp or PageDown. Empty: off.\r\n";
// The second line of that one as 1.4.0 to 1.5.2 wrote it (P set the photo in
// the window too), and as 1.6.0 to 2.0.3 did.
const char kGalleryLine140[] = ";   opens the wallpaper window; in the window it sets the photo as the wallpaper.\r\n";
const char kGalleryLine[] = ";   opens the wallpaper window (so does a controller's right stick click).\r\n";

// Added in 1.4.0 (its keys and comment as 1.6.0 has them).
const char kEditorSettings[] =
    "; The wallpaper window shows the photo with the part the phone will show\r\n"
    ";   outlined, and a phone showing it. While it is open the game gets no keys,\r\n"
    ";   mouse or controller. Drag the outline, or the picture on the phone, with\r\n"
    ";   the mouse and zoom with its wheel (Num - and Num + zoom too), or use these\r\n"
    ";   keys (Esc cancels too). A controller works it as well: the right stick or\r\n"
    ";   the D-pad move, LB and RB zoom, X fits, A sets the photo and B cancels.\r\n"
    ";   The keys are named as gallery_key, as Left, Right, Up, Down (the arrows)\r\n"
    ";   or Space, or by the character the key types without Shift, such as \xC3\x96.\r\n"
    ";   Empty: off (no key zooms unless you name one).\r\n"
    "move_left_key=Left\r\n"
    "move_right_key=Right\r\n"
    "move_up_key=Up\r\n"
    "move_down_key=Down\r\n"
    "zoom_out_key=\r\n"
    "zoom_in_key=\r\n"
    "fit_key=F\r\n"
    "set_key=Space\r\n"
    "cancel_key=R\r\n";

// The lock screen's settings, at the end: lock_screen (2.0.0, Phone Lock
// Screen's own setting until then), then lock_screen_photo (1.8.0). Manage
// Mods shows each as an On/Off switch (a 0 or 1 whose notes name no numbers);
// their notes say nothing of when they are read (Manage Mods would take
// "read again" for the whole file, whose other settings are read at game
// start).
#define PW_LOCK_SCREEN_COMMENT \
    "; lock_screen: a lock screen when you take the phone out, with the game's time,\r\n" \
    ";   the weather and the phone's reminders; Up again opens the phone. Off: the\r\n" \
    ";   phone opens on its home, as it always did. A change counts as soon as the\r\n" \
    ";   file is saved.\r\n"
#define PW_LOCK_PHOTO_COMMENT \
    "; lock_screen_photo: the wallpaper window offers the lock screen too (Tab or a\r\n" \
    ";   controller's Y chooses the home screen, the lock screen or both), and the\r\n" \
    ";   photo set for it shows there. Off: the lock screen's own background; the\r\n" \
    ";   photo is kept for when it is on again. A change counts as soon as the file\r\n" \
    ";   is saved.\r\n"
const char kLockScreenComment[] = PW_LOCK_SCREEN_COMMENT;
const char kLockPhotoComment[] = PW_LOCK_PHOTO_COMMENT;
const char kLockSettings[] = "\r\n" PW_LOCK_SCREEN_COMMENT "lock_screen=1\r\n"
                             "\r\n" PW_LOCK_PHOTO_COMMENT "lock_screen_photo=1\r\n";
#undef PW_LOCK_SCREEN_COMMENT
#undef PW_LOCK_PHOTO_COMMENT
// The Imported Photos album's (2.1.0), at the end: a switch for Manage Mods
// too (its notes name no numbers), and its folder.
#define PW_IMPORTED_COMMENT \
    "; imported_photos: an album named Imported Photos in the phone's Gallery, with the\r\n" \
    ";   newest pictures (JPG, PNG, GIF, WebP and more) of a folder on your PC, to set\r\n" \
    ";   as wallpapers like the camera's. The mod only reads them. Off: no album. A\r\n" \
    ";   change counts as soon as the file is saved.\r\n"
#define PW_IMPORTED_FOLDER_COMMENT \
    "; imported_folder: that folder. Empty: the folder Imported Photos in your Pictures\r\n" \
    ";   folder, which the mod makes for you.\r\n"
const char kImportedSettings[] = "\r\n" PW_IMPORTED_COMMENT "imported_photos=1\r\n"
                                 "\r\n" PW_IMPORTED_FOLDER_COMMENT "imported_folder=\r\n";
const char kImportedComment[] = PW_IMPORTED_COMMENT;
const char kImportedFolderSettings[] = "\r\n" PW_IMPORTED_FOLDER_COMMENT "imported_folder=\r\n";
#undef PW_IMPORTED_COMMENT
#undef PW_IMPORTED_FOLDER_COMMENT
// lock_screen_photo's comment as 1.8.0 wrote it (Phone Lock Screen was a mod
// of its own then), swapped for the one above.
const char kLockPhotoComment180[] =
    "; lock_screen_photo: with Phone Lock Screen, the wallpaper window offers the lock\r\n"
    ";   screen too (Tab or a controller's Y chooses the home screen, the lock screen\r\n"
    ";   or both), and the photo set for it shows there. Off: the lock screen's own\r\n"
    ";   background; the photo is kept for when it is on again. A change counts as\r\n"
    ";   soon as the file is saved.\r\n";

// What 1.4.1 to 1.5.2 wrote (J L I K moved the part, Ö fitted it, N cancelled
// and P set the photo), brought up to the above.
const char kEditorSettings141[] =
    "; The wallpaper window shows the photo with the part the phone will show\r\n"
    ";   outlined, and a phone showing it. Its keys: named as gallery_key, or by\r\n"
    ";   the character the key types without Shift, such as \xC3\x96. Empty: off.\r\n"
    ";   The game sees these keys too (VODKA reads the keyboard for it), but in the\r\n"
    ";   Gallery's photo view, where the window opens, I J K L (the right stick\r\n"
    ";   under VODKA) and U O do nothing.\r\n"
    "move_left_key=J\r\n"
    "move_right_key=L\r\n"
    "move_up_key=I\r\n"
    "move_down_key=K\r\n"
    "zoom_out_key=U\r\n"
    "zoom_in_key=O\r\n"
    "fit_key=\xC3\x96\r\n"
    "cancel_key=N\r\n";

// What 1.4.0 wrote (its keys 4 6 8 2 7 9 5), swapped for the above.
const char kEditorSettings140[] =
    "; The wallpaper window shows the photo with the part the phone will show\r\n"
    ";   outlined, and a phone showing it. Its keys (named as gallery_key; a digit\r\n"
    ";   works on the number pad too, with Num Lock on; empty: off). The game sees\r\n"
    ";   these keys as well (VODKA reads the keyboard for it): keep to keys nothing\r\n"
    ";   else uses. VODKA turns the arrows, WASD, IJKL, Enter, Space, Esc, Backspace\r\n"
    ";   and Tab into the controller; the custom radio uses Home, End, - and =.\r\n"
    "move_left_key=4\r\n"
    "move_right_key=6\r\n"
    "move_up_key=8\r\n"
    "move_down_key=2\r\n"
    "zoom_out_key=7\r\n"
    "zoom_in_key=9\r\n"
    "fit_key=5\r\n"
    "cancel_key=N\r\n";

// What 1.3.0 wrote, swapped for the above in a file it wrote.
const char kGallerySettings130[] =
    "; gallery_key: the key that sets the photo of yours open in the phone's Gallery\r\n"
    ";   app (My Photos) as the wallpaper: a letter, a digit, F1-F24, Delete, Home or\r\n"
    ";   End. Empty: off.\r\n"
    ";   P is free in VODKA's default key bindings; VODKA itself takes F5-F10, and\r\n"
    ";   VISE's menu Insert.\r\n";
const char kAdjustSettings130[] =
    "; adjust: 1 lets these keys move and zoom the wallpaper while the phone is\r\n"
    ";   open: , and . pan left and right, PageUp and PageDown up and down, - and =\r\n"
    ";   zoom out and in, / fits the picture again. 0: off.\r\n";

// A settings file as this version writes a new one.
std::string new_settings()
{
    return std::string(kDefaultSettings) + kGallerySettings + kEditorSettings + kLockSettings + kImportedSettings;
}

// `block` (settings a version adds to a file) without the lines of keys `text`
// has already: a key the pause menu's Manage Mods page added at the end of
// the file stays the one that counts.
std::string missing_lines(const std::string& block, const std::string& text)
{
    const Pairs have = parse_pairs(text);
    std::string out;
    std::size_t start = 0;
    while (start < block.size()) {
        auto end = block.find('\n', start);
        end = end == std::string::npos ? block.size() : end + 1;
        const std::string line = block.substr(start, end - start);
        start = end;
        const auto eq = line.find('=');
        if (!line.empty() && line[0] != ';' && eq != std::string::npos) {
            const auto key = lower(trim(wide_line(line.substr(0, eq))));
            if (std::any_of(have.begin(), have.end(), [&](const auto& pair) { return pair.first == key; }))
                continue;
        }
        out += line;
    }
    return out;
}

// `text` without the lines that set one of `keys`, whatever they say.
std::string without_settings(const std::string& text, std::initializer_list<const wchar_t*> keys)
{
    std::string out;
    std::size_t start = 0;
    while (start < text.size()) {
        auto end = text.find('\n', start);
        end = end == std::string::npos ? text.size() : end + 1;
        const std::string line = text.substr(start, end - start);
        start = end;
        const auto eq = line.find('=');
        if (!line.empty() && line[0] != ';' && eq != std::string::npos) {
            const auto key = lower(trim(wide_line(line.substr(0, eq))));
            if (std::any_of(keys.begin(), keys.end(), [&](const wchar_t* name) { return key == name; }))
                continue;
        }
        out += line;
    }
    return out;
}

// The comment that starts a block of the window's keys (up to its first key).
std::string keys_comment(const char* block)
{
    const char* const first = std::strstr(block, "move_left_key=");
    return first ? std::string(block, first) : std::string{};
}

// Brings a settings file an older version wrote up to this one; false: as it was.
bool upgrade_settings(std::string& text)
{
    const std::string before = text;
    // Up to 2.0.0 the first line named the mod's old name: the one of now.
    if (const auto at = text.find(kHeaderLine200); at != std::string::npos)
        text.replace(at, std::strlen(kHeaderLine200), kHeaderLine);
    // 1.2.0 to 1.6.0's camera and pictures (the Wallpaper tile's): their
    // comments as those versions wrote them, and their lines; the tips comment
    // of now in place of theirs.
    for (const char* comment : {kCameraComment160, kPicturesComment160}) {
        if (const auto at = text.find(comment); at != std::string::npos)
            text.erase(at, std::strlen(comment));
    }
    text = without_settings(text, {L"camera", L"pictures"});
    if (const auto at = text.find(kTipsLine160); at != std::string::npos)
        text.replace(at, std::strlen(kTipsLine160), kTipsLine);
    if (text.find("gallery_key") == std::string::npos) {
        if (!text.empty() && text.back() != '\n')
            text += "\r\n";
        text += missing_lines(std::string(kGallerySettings) + kEditorSettings + kLockSettings + kImportedSettings, text);
        return true;
    }
    if (const auto at = text.find(kGallerySettings130); at != std::string::npos) {
        text.replace(at, std::strlen(kGallerySettings130), kGalleryComment);
    }
    if (text.find("cancel_key") == std::string::npos) {
        // 1.3.0's adjust (its keys are gone): the window's keys in its place.
        const auto at = text.find(kAdjustSettings130);
        const auto line = text.find("adjust=", at == std::string::npos ? 0 : at);
        if (at != std::string::npos && line != std::string::npos &&
            line == at + std::strlen(kAdjustSettings130)) {
            const auto end = text.find('\n', line);
            text.replace(at, (end == std::string::npos ? text.size() : end + 1) - at, kEditorSettings);
        } else {
            if (!text.empty() && text.back() != '\n')
                text += "\r\n";
            text += missing_lines(kEditorSettings, text);
        }
    }
    // 1.4.0 to 1.5.2's comment of gallery_key (P set the photo in the window
    // too): the line of now.
    if (const auto at = text.find(kGalleryLine140); at != std::string::npos)
        text.replace(at, std::strlen(kGalleryLine140), kGalleryLine);
    // 1.4.0's keys, as it wrote them: the ones of now.
    if (const auto at = text.find(kEditorSettings140); at != std::string::npos)
        text.replace(at, std::strlen(kEditorSettings140), kEditorSettings);
    // 1.4.1 to 1.5.2's window keys: the comment of now in its place, and the
    // keys of now for those still as those versions had them (J L I K moved
    // the part, U and O zoomed, Ö fitted it, N cancelled), unless another
    // setting of the file names the key of now. A file that changed a key
    // keeps its own.
    // Only in a file with that comment: from 1.6.0 on, the keys are a choice.
    const std::string comment141 = keys_comment(kEditorSettings141);
    if (const auto at = text.find(comment141); at != std::string::npos) {
        text.replace(at, comment141.size(), keys_comment(kEditorSettings));
        const Pairs pairs = parse_pairs(text);
        const auto is = [&](const wchar_t* key, const wchar_t* value) {
            return lower(lookup(pairs, key)) == lower(std::wstring(value));
        };
        // Whether a key setting of the file other than `self` names `value`.
        const auto taken = [&](const wchar_t* value, const wchar_t* self) {
            if (std::wstring(L"gallery_key") != self && is(L"gallery_key", value))
                return true;
            for (const wchar_t* key : kEditorKeyNames) {
                if (std::wstring(key) != self && is(key, value))
                    return true;
            }
            return false;
        };
        std::vector<modsettings::Change> changes;
        if (is(L"move_left_key", L"j") && is(L"move_right_key", L"l") && is(L"move_up_key", L"i") &&
            is(L"move_down_key", L"k") && !taken(L"Left", L"move_left_key") &&
            !taken(L"Right", L"move_right_key") && !taken(L"Up", L"move_up_key") &&
            !taken(L"Down", L"move_down_key")) {
            changes.push_back({"move_left_key", "Left"});
            changes.push_back({"move_right_key", "Right"});
            changes.push_back({"move_up_key", "Up"});
            changes.push_back({"move_down_key", "Down"});
        }
        if (is(L"fit_key", L"\u00D6") && !taken(L"F", L"fit_key"))
            changes.push_back({"fit_key", "F"});
        if (is(L"cancel_key", L"n") && !taken(L"R", L"cancel_key"))
            changes.push_back({"cancel_key", "R"});
        // No key zooms now unless one is named (the mouse wheel does).
        if (is(L"zoom_out_key", L"u"))
            changes.push_back({"zoom_out_key", ""});
        if (is(L"zoom_in_key", L"o"))
            changes.push_back({"zoom_in_key", ""});
        if (!changes.empty())
            text = modsettings::set_lines(text, changes);
    }
    // set_key (1.6.0), in a file without it: above cancel_key, as the file of
    // now has it.
    const Pairs have = parse_pairs(text);
    if (std::none_of(have.begin(), have.end(), [](const auto& pair) { return pair.first == L"set_key"; })) {
        std::size_t line = 0;
        for (std::size_t at = text.find("cancel_key"); at != std::string::npos;
             at = text.find("cancel_key", at + 1)) {
            if (at == 0 || text[at - 1] == '\n') {
                line = at + 1;   // one past the line's start
                break;
            }
        }
        if (line)
            text.insert(line - 1, text.find("\r\n") != std::string::npos ? "set_key=Space\r\n" : "set_key=Space\n");
        else
            text = modsettings::set_lines(text, {{"set_key", "Space"}});
    }
    // The lock screen's settings, in the file's own line ends (LF in a file
    // with LF and no CR LF).
    const bool lf = text.find("\r\n") == std::string::npos && text.find('\n') != std::string::npos;
    const auto ends = [lf](std::string block) {
        if (lf) {
            for (std::size_t at = block.find("\r\n"); at != std::string::npos; at = block.find("\r\n", at))
                block.erase(at, 1);
        }
        return block;
    };
    // gallery_key's comment as 1.6.0 to 2.0.3 wrote it: the one of now.
    if (const std::string old = ends(kGalleryComment203); text.find(old) != std::string::npos)
        text.replace(text.find(old), old.size(), ends(kGalleryComment));
    // lock_screen_photo's comment as 1.8.0 wrote it: the one of now.
    if (const std::string old = ends(kLockPhotoComment180); text.find(old) != std::string::npos)
        text.replace(text.find(old), old.size(), ends(kLockPhotoComment));
    const Pairs now = parse_pairs(text);
    const auto has = [&now](const wchar_t* key) {
        return std::any_of(now.begin(), now.end(), [key](const auto& pair) { return pair.first == key; });
    };
    // Where a line starting with `start` begins (npos: none).
    const auto line_at = [&text](const char* start) {
        for (std::size_t at = text.find(start); at != std::string::npos; at = text.find(start, at + 1)) {
            if (at == 0 || text[at - 1] == '\n')
                return at;
        }
        return std::string::npos;
    };
    const auto append = [&](const std::string& block) {
        if (!text.empty() && text.back() != '\n')
            text += lf ? "\n" : "\r\n";
        text += ends(block);
    };
    const std::string lock_screen = std::string(kLockScreenComment) + "lock_screen=1\r\n";
    if (!has(L"lock_screen_photo")) {
        // Older than 1.8.0: both at the end (lock_screen alone if it has it).
        append(has(L"lock_screen") ? std::string("\r\n") + kLockPhotoComment + "lock_screen_photo=1\r\n"
                                   : std::string(kLockSettings));
    } else if (!has(L"lock_screen")) {
        // 1.8.0's (lock_screen_photo at the end): lock_screen before it, a
        // blank line between, as a new file has them.
        std::size_t at = line_at("; lock_screen_photo:");
        if (at == std::string::npos)
            at = line_at("lock_screen_photo");
        if (at != std::string::npos)
            text.insert(at, ends(lock_screen + "\r\n"));
        else
            append("\r\n" + lock_screen);
    }
    // The Imported Photos album's (2.1.0), at the end.
    if (!has(L"imported_photos"))
        append(has(L"imported_folder") ? std::string("\r\n") + kImportedComment + "imported_photos=1\r\n"
                                       : std::string(kImportedSettings));
    else if (!has(L"imported_folder"))
        append(kImportedFolderSettings);
    return text != before;
}

// The keys a setting can name, and how the screen names them: shared with the
// pause menu's Manage Mods page (ManageMods.asi), so the two agree on every
// key (modsettings.hpp). A letter, a digit, Num0-Num9, F1-F24 (not F5-F10,
// VODKA's), Delete, Home, End, PageUp, PageDown, an arrow (1.6.0), or the key
// that types a character without Shift on the keyboard's layout (not VODKA's
// [ and ]).
using modsettings::is_key;
using modsettings::key_code;
using modsettings::key_label;
using modsettings::key_name;
using modsettings::keyboard_layouts;
using modsettings::layout_key;
using modsettings::same_key;

bool is_arrow(uint32_t vk)
{
    return vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN;
}

// Keys gallery_key can't be: in the Gallery, where it opens the window, the
// game sees the key (the arrows are its D-pad, the next photo; Space its A).
bool gallery_refused(uint32_t vk)
{
    return is_arrow(vk) || vk == VK_SPACE;
}

// The mods folder: LARP_MODS_DIR, else %LOCALAPPDATA%\larp\mods.
std::wstring mods_folder()
{
    auto mods = env(L"LARP_MODS_DIR");
    if (mods.empty()) {
        const auto local = env(L"LOCALAPPDATA");
        if (local.empty())
            return {};
        mods = local + L"\\larp\\mods";
    }
    while (!mods.empty() && (mods.back() == L'\\' || mods.back() == L'/'))
        mods.pop_back();
    return mods;
}

// The mod's folder there (2.0.1; see old_mod_folder for the one before).
std::wstring mod_folder()
{
    const auto mods = mods_folder();
    return mods.empty() ? std::wstring{} : mods + L"\\FramedVI";
}

// Its folder up to 2.0.0, under the mod's old name.
std::wstring old_mod_folder()
{
    const auto mods = mods_folder();
    return mods.empty() ? std::wstring{} : mods + L"\\PhoneWallpaper";
}

// Where the game keeps the Camera app's photos: the title's persistent
// local storage, which VODKA puts in <data>\<title id>\storage (apps/larp
// run.rs; <data> is LARP_DATA_DIR, else %LOCALAPPDATA%\larp\data).
std::wstring gallery_folder()
{
    auto data = env(L"LARP_DATA_DIR");
    if (data.empty()) {
        const auto local = env(L"LOCALAPPDATA");
        if (local.empty())
            return {};
        data = local + L"\\larp\\data";
    }
    while (!data.empty() && (data.back() == L'\\' || data.back() == L'/'))
        data.pop_back();
    return data + L"\\7952987A\\storage";
}

// The keys a settings file names (its default for a key it does not name).
Keys read_keys(const Pairs& pairs)
{
    Keys keys;
    const auto layouts = keyboard_layouts();
    const auto gallery_text = lookup(pairs, L"gallery_key", L"P");
    keys.gallery = key_code(gallery_text, layouts);
    if (gallery_refused(keys.gallery))
        keys.gallery = 0;
    keys.gallery_name = key_name(gallery_text, keys.gallery);
    for (int k = 0; k < kEditorKeys; ++k) {
        const auto text = lookup(pairs, kEditorKeyNames[k], kEditorKeyDefaults[k]);
        keys.editor[k] = key_code(text, layouts);
        // One key, one thing: the first setting that names it keeps it (a
        // digit and its number pad key are one key here).
        if (same_key(keys.editor[k], keys.gallery))
            keys.editor[k] = 0;
        for (int j = 0; j < k; ++j) {
            if (same_key(keys.editor[j], keys.editor[k]))
                keys.editor[k] = 0;
        }
        keys.labels[k] = key_name(text, keys.editor[k]);
    }
    return keys;
}

Settings load_settings(const std::wstring& folder)
{
    Settings settings;
    Pairs pairs;
    if (!folder.empty()) {
        const auto path = folder + L"\\FramedVI.ini";
        if (auto bytes = read_file(path, 64 * 1024)) {
            // Upgraded first, so this run has the settings it writes.
            if (upgrade_settings(*bytes))
                write_file(path, *bytes);
            pairs = parse_pairs(*bytes);
        } else if (make_folders(folder)) {
            write_file(path, new_settings());
        }
    }
    settings.gallery = gallery_folder();
    const double aspect = _wtof(lookup(pairs, L"aspect", L"0.64").c_str());
    if (aspect >= 0.2 && aspect <= 5.0)
        settings.aspect = aspect;
    const long height = _wtol(lookup(pairs, L"max_height", L"1280").c_str());
    if (height >= 64)
        settings.max_height = static_cast<uint32_t>(std::min<long>(height, kMaxSide));
    settings.tips = !is_off(lookup(pairs, L"tips", L"1"));
    settings.lock_screen = !is_off(lookup(pairs, L"lock_screen", L"1"));
    settings.lock_photo = !is_off(lookup(pairs, L"lock_screen_photo", L"1"));
    settings.imported = !is_off(lookup(pairs, L"imported_photos", L"1"));
    settings.imported_folder = lookup(pairs, L"imported_folder");
    settings.keys = read_keys(pairs);
    return settings;
}

// What the pause menu's Manage Mods page (ManageMods.asi) shows of this mod:
// modsettings.ini beside the settings (its form: modsettings.hpp). The keys
// in the settings' order, with what each does.
std::string mod_info_text()
{
    static const char* const editor_names[kEditorKeys] = {
        "Move left", "Move right", "Move up", "Move down", "Zoom out", "Zoom in", "Fit the photo",
        "Set as wallpaper", "Cancel"};
    static const char* const editor_about[kEditorKeys] = {
        "In the wallpaper window: moves the part the phone shows to the left.",
        "In the wallpaper window: moves the part the phone shows to the right.",
        "In the wallpaper window: moves the part the phone shows up.",
        "In the wallpaper window: moves the part the phone shows down.",
        "In the wallpaper window: shows more of the photo. None by default: the mouse wheel and Num - zoom out.",
        "In the wallpaper window: shows less of the photo, bigger. None by default: the mouse wheel and Num + "
        "zoom in.",
        "In the wallpaper window: back to the most of the photo, in the middle.",
        "In the wallpaper window: sets the part in the outline as the phone's wallpaper.",
        "In the wallpaper window: closes it and keeps the wallpaper as it was (Esc does too)."};
    std::string text = std::string(
                           "; What the pause menu's Manage Mods page (ManageMods.asi) shows of FramedVI.\r\n"
                           "; Its plugin, FramedVI.asi, writes this file at start: a change here is\r\n"
                           "; not kept. The keys themselves are in FramedVI.ini.\r\n"
                           "[mod]\r\n"
                           "name=FramedVI\r\n"
                           "version=") +
                       kVersion +
                       "\r\n"
                       "about=Your camera photos and your own pictures as the phone's wallpaper, set from its "
                       "Gallery, and a lock screen with the game's time, the weather and the phone's reminders.\r\n"
                       "link=https://github.com/jazzuui/FramedVI\r\n"
                       "file=FramedVI.ini\r\n"
                       "live=1\r\n"
                       "\r\n"
                       "[key]\r\n"
                       "id=gallery_key\r\n"
                       "name=Wallpaper window\r\n"
                       "about=With a photo of yours open in the phone's Gallery: opens the wallpaper window (so "
                       "does a controller's right stick click).\r\n"
                       "default=P\r\n"
                       // The Gallery's own: the game sees the key there (gallery_refused).
                       "refuse=Left, Right, Up, Down, Space\r\n";
    // While the window is open the game gets no keys (see "holding the game's
    // input"): its keys are its own there.
    for (int k = 0; k < kEditorKeys; ++k) {
        text += "\r\n[key]\r\nid=" + utf8(kEditorKeyNames[k]) + "\r\nname=" + editor_names[k] +
                "\r\nabout=" + editor_about[k] + "\r\ndefault=" + utf8(kEditorKeyDefaults[k]) + "\r\nalone=1\r\n";
    }
    return text;
}

// Writes modsettings.ini when it is missing or not this version's.
void write_mod_info(const std::wstring& folder)
{
    if (folder.empty())
        return;
    const auto path = folder + L"\\modsettings.ini";
    const std::string text = mod_info_text();
    const auto now = read_file(path, 64 * 1024);
    if (!now || *now != text)
        write_file(path, text);
}

// FramedVI.ini's last write (false: it can't be looked at now).
bool settings_written(const std::wstring& folder, FILETIME& written)
{
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (folder.empty() ||
        !GetFileAttributesExW((folder + L"\\FramedVI.ini").c_str(), GetFileExInfoStandard, &data))
        return false;
    written = data.ftLastWriteTime;
    return true;
}

// --------------------------------------------------- the mod's old name ----
// Up to 2.0.0 the plugin was PhoneWallpaper.asi and kept its settings in
// <mods>\PhoneWallpaper\PhoneWallpaper.ini (2.0.1 renamed them all).
//
// The first start of FramedVI.asi takes them from there when its own
// settings file isn't there yet: the settings and state.ini (the photos set
// and their parts) are copied, and the old folder's modsettings.ini (the old
// plugin's, written at each start) goes, so Manage Mods doesn't show that
// folder as a mod of its own. The rest of the old folder stays; it can go.
// Returns what the log says of it (empty: nothing to take).
std::string carry_over(const std::wstring& old_folder, const std::wstring& folder)
{
    if (old_folder.empty() || folder.empty())
        return {};
    const std::wstring settings = folder + L"\\FramedVI.ini";
    const std::wstring old_settings = old_folder + L"\\PhoneWallpaper.ini";
    if (GetFileAttributesW(settings.c_str()) != INVALID_FILE_ATTRIBUTES ||
        GetFileAttributesW(old_settings.c_str()) == INVALID_FILE_ATTRIBUTES)
        return {};
    if (!make_folders(folder) || !CopyFileW(old_settings.c_str(), settings.c_str(), TRUE))
        return "the settings could not be taken from '" + utf8(old_settings) + "' (error " +
               std::to_string(GetLastError()) + ")";
    std::string text = "settings taken from the mod's old folder '" + utf8(old_folder) + "': PhoneWallpaper.ini";
    const std::wstring old_state = old_folder + L"\\state.ini";
    if (GetFileAttributesW(old_state.c_str()) != INVALID_FILE_ATTRIBUTES &&
        CopyFileW(old_state.c_str(), (folder + L"\\state.ini").c_str(), TRUE))
        text += " and state.ini";
    if (DeleteFileW((old_folder + L"\\modsettings.ini").c_str()))
        text += "; its modsettings.ini removed";
    return text + "; the old folder can be deleted";
}

// The plugin under the mod's old name in `folder` (VISE's plugins folder, the
// one this plugin was loaded from): its path, or empty when it isn't there or
// when this plugin is that file itself (`self`: this plugin's file name).
std::wstring old_plugin_in(const std::wstring& folder, const std::wstring& self)
{
    if (folder.empty() || lower(self) == L"phonewallpaper.asi")
        return {};
    const std::wstring old = folder + L"\\PhoneWallpaper.asi";
    const DWORD attributes = GetFileAttributesW(old.c_str());
    return attributes != INVALID_FILE_ATTRIBUTES && !(attributes & FILE_ATTRIBUTE_DIRECTORY) ? old : std::wstring{};
}

// The same, beside the file this code was loaded from.
std::wstring old_plugin_beside()
{
    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&old_plugin_beside), &self))
        return {};
    wchar_t path[2048];
    const DWORD n = GetModuleFileNameW(self, path, static_cast<DWORD>(std::size(path)));
    if (n == 0 || n >= std::size(path))
        return {};
    const std::wstring file(path, n);
    const auto slash = file.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
        return {};
    return old_plugin_in(file.substr(0, slash), file.substr(slash + 1));
}

// What the log says when the old plugin is beside this one.
const char kOldPluginText[] =
    "FramedVI stays off: PhoneWallpaper.asi, its plugin under the mod's old name, is still in VISE's "
    "plugins folder, and both would answer the same keys. Delete PhoneWallpaper.asi (FramedVI.asi "
    "replaces it) and start the game again.";

// The keys for the log: "P; Left Right Up Down U O Ö N" (a key that is off: -).
std::string keys_text(const Keys& keys)
{
    std::string text = keys.gallery ? keys.gallery_name : "-";
    for (int k = 0; k < kEditorKeys; ++k)
        text += (k == 0 ? "; " : " ") + (keys.editor[k] ? keys.labels[k] : std::string("-"));
    return text;
}

// -------------------------------------------------------------- state ----

// The photo set last. `current` empty: the phone's own wallpaper.
struct State {
    std::wstring current;
    uint64_t current_stamp = 0;
    uint64_t own_key = 0;        // the phone's own wallpaper, as last read (0: never)
    // The part of `current` shown: zoom 1..kMaxZoom of the largest part with
    // the screen's shape; x and y -1..1 across the room left (0: the middle).
    double zoom = 1.0;
    double x = 0.0;
    double y = 0.0;
    // The lock screen's photo (1.8.0; empty: its own background) and its part,
    // as above with the lock screen's shape.
    std::wstring lock;
    uint64_t lock_stamp = 0;
    double lock_zoom = 1.0;
    double lock_x = 0.0;
    double lock_y = 0.0;
    int target = kHomeScreen;    // the screen the window set a photo on last
    // The darkness (1.8.0), 0..kMaxDim: the home screen's photo is that much
    // darker; the lock screen's script draws black that strong over the lock
    // screen's.
    double dim = 0.0;
    double lock_dim = kLockDim;
};

double number(const std::wstring& text, double low, double high, double fallback)
{
    const double value = _wtof(text.c_str());
    return std::isfinite(value) ? std::clamp(value, low, high) : fallback;
}

State load_state(const std::wstring& folder)
{
    State state;
    if (folder.empty())
        return state;
    if (auto bytes = read_file(folder + L"\\state.ini", 64 * 1024)) {
        const auto pairs = parse_pairs(*bytes);
        state.current = lookup(pairs, L"current");
        state.current_stamp = _wcstoui64(lookup(pairs, L"current_stamp", L"0").c_str(), nullptr, 10);
        state.own_key = _wcstoui64(lookup(pairs, L"own", L"0").c_str(), nullptr, 16);
        state.zoom = number(lookup(pairs, L"zoom", L"1"), 1.0, kMaxZoom, 1.0);
        state.x = number(lookup(pairs, L"x", L"0"), -1.0, 1.0, 0.0);
        state.y = number(lookup(pairs, L"y", L"0"), -1.0, 1.0, 0.0);
        state.lock = lookup(pairs, L"lock");
        state.lock_stamp = _wcstoui64(lookup(pairs, L"lock_stamp", L"0").c_str(), nullptr, 10);
        state.lock_zoom = number(lookup(pairs, L"lock_zoom", L"1"), 1.0, kMaxZoom, 1.0);
        state.lock_x = number(lookup(pairs, L"lock_x", L"0"), -1.0, 1.0, 0.0);
        state.lock_y = number(lookup(pairs, L"lock_y", L"0"), -1.0, 1.0, 0.0);
        const std::string target = utf8(lower(lookup(pairs, L"target", L"home")));
        for (int t = 0; t < kTargets; ++t) {
            if (target == kTargetNames[t])
                state.target = t;
        }
        state.dim = number(lookup(pairs, L"dim", L"0"), 0.0, kMaxDim, 0.0);
        state.lock_dim = number(lookup(pairs, L"lock_dim", L"0.3"), 0.0, kMaxDim, kLockDim);
    }
    return state;
}

std::string hex(uint64_t value)
{
    char text[24];
    std::snprintf(text, sizeof text, "0x%016llX", static_cast<unsigned long long>(value));
    return text;
}

bool save_state(const std::wstring& folder, const State& state)
{
    if (folder.empty() || !make_folders(folder))
        return false;
    std::string text = "; FramedVI: the photo set last (empty: the phone's own), the part of it\r\n"
                       "; shown, and the phone's own wallpaper. Kept by the plugin.\r\n";
    text += "current=" + utf8(state.current) + "\r\n";
    text += "current_stamp=" + std::to_string(state.current_stamp) + "\r\n";
    if (state.own_key)
        text += "own=" + hex(state.own_key) + "\r\n";
    char part[96];
    std::snprintf(part, sizeof part, "zoom=%.3f\r\nx=%.3f\r\ny=%.3f\r\n", state.zoom, state.x, state.y);
    text += part;
    // The darkness (1.8.0), once the photo is darkened.
    if (state.dim > 0.0) {
        std::snprintf(part, sizeof part, "dim=%.2f\r\n", state.dim);
        text += part;
    }
    // The lock screen's (1.8.0), once there is one.
    if (!state.lock.empty()) {
        text += "lock=" + utf8(state.lock) + "\r\n";
        text += "lock_stamp=" + std::to_string(state.lock_stamp) + "\r\n";
        std::snprintf(part, sizeof part, "lock_zoom=%.3f\r\nlock_x=%.3f\r\nlock_y=%.3f\r\nlock_dim=%.2f\r\n",
                      state.lock_zoom, state.lock_x, state.lock_y, state.lock_dim);
        text += part;
    }
    if (state.target != kHomeScreen && state.target > 0 && state.target < kTargets)
        text += std::string("target=") + kTargetNames[state.target] + "\r\n";
    return write_file(folder + L"\\state.ini", text);
}

// ----------------------------------------------------------- pictures ----

struct Picture {
    std::wstring name;    // a camera photo: "camera:<uid>"; one of Imported Photos: "imported:<its file's name>"
    uint64_t stamp = 0;   // when taken (camera) or last written: 100 ns ticks since 1601
    std::wstring path;    // the file read
    bool camera = false;  // a photo of the game's gallery (a JPEG inside its container); else a picture file
    uint32_t width = 0;   // its size, upright, as its file says (0: not said)
    uint32_t height = 0;
};

// (2.1.0) A picture of the Imported Photos album, and how state.ini names it.
constexpr wchar_t kImportedPrefix[] = L"imported:";
constexpr std::size_t kImportedPrefixSize = std::size(kImportedPrefix) - 1;

bool is_imported(const std::wstring& name)
{
    return name.compare(0, kImportedPrefixSize, kImportedPrefix) == 0;
}

Picture imported_picture(const imported::File& file)
{
    Picture picture;
    picture.name = kImportedPrefix + file.name;
    picture.stamp = file.stamp;
    picture.path = file.path;
    picture.width = file.width;
    picture.height = file.height;
    return picture;
}

// Whether `a` sorts as newer than `b`: later stamp, then the later name.
bool newer(const Picture& a, const Picture& b)
{
    if (a.stamp != b.stamp)
        return a.stamp > b.stamp;
    return StrCmpLogicalW(a.name.c_str(), b.name.c_str()) > 0;
}

uint64_t write_stamp(const WIN32_FIND_DATAW& found)
{
    return (static_cast<uint64_t>(found.ftLastWriteTime.dwHighDateTime) << 32) |
           found.ftLastWriteTime.dwLowDateTime;
}

// Calls `fn` for each plain file in `folder` whose name matches `pattern`.
template <typename Fn>
void each_file(const std::wstring& folder, const wchar_t* pattern, Fn fn)
{
    if (folder.empty())
        return;
    WIN32_FIND_DATAW found{};
    HANDLE search = FindFirstFileExW((folder + L"\\" + pattern).c_str(), FindExInfoBasic, &found,
                                     FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (search == INVALID_HANDLE_VALUE)
        return;
    do {
        if (!(found.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN)))
            fn(found);
    } while (FindNextFileW(search, &found));
    FindClose(search);
}

// ------------------------------------------------------------ gallery ----
//
// The game keeps each photo of the Camera app in its storage folder as
// GA<type>_<uid>, one file per size (1.0.2.1: GA412 960x536, GA812 536x536;
// the camera's photo is the square one, the wide one is it with blurred sides),
// laid out like GTA V's Snapmatic files:
//   "ASAV" ...; u32 at 0x14: where a table of chunk offsets is (0x170);
//   after that table (+16): "JPEG" u32 capacity, u32 size, the JPEG;
//   then "JSON" u32 capacity, text: {"uid":..,"creat":<Unix time>,
//   "width":..,"height":..,...}; then "TITL", "DESC", "JEND".

constexpr DWORD kGalleryMaxBytes = 16u << 20;   // a photo's file is about 0.3 MB
constexpr uint32_t kJsonMaxBytes = 64u * 1024;

uint32_t le32(const char* at)
{
    uint32_t value;
    std::memcpy(&value, at, sizeof value);   // x64: little-endian, as stored
    return value;
}

struct GalleryLayout {
    uint32_t jpeg_offset = 0;
    uint32_t jpeg_size = 0;
    uint64_t json_offset = 0;   // where the "JSON" chunk should start
};

// Where the JPEG is in a gallery file, from its first `size` bytes (the
// whole file has `file_size`); nothing when it is not one.
std::optional<GalleryLayout> gallery_layout(const char* bytes, std::size_t size, uint64_t file_size)
{
    if (size < 0x20 || std::memcmp(bytes, "ASAV", 4) != 0)
        return std::nullopt;
    const uint64_t chunk = static_cast<uint64_t>(le32(bytes + 0x14)) + 16;
    if (chunk < 0x20 || chunk + 12 > size || std::memcmp(bytes + chunk, "JPEG", 4) != 0)
        return std::nullopt;
    const uint32_t capacity = le32(bytes + chunk + 4);
    const uint32_t jpeg_size = le32(bytes + chunk + 8);
    const uint64_t data = chunk + 12;
    if (jpeg_size < 4 || jpeg_size > capacity || data + capacity > file_size)
        return std::nullopt;
    GalleryLayout layout;
    layout.jpeg_offset = static_cast<uint32_t>(data);
    layout.jpeg_size = jpeg_size;
    layout.json_offset = data + capacity;
    return layout;
}

// The whole number after "key": in a photo's JSON.
std::optional<uint64_t> json_number(const std::string& json, const char* key)
{
    const std::string needle = std::string("\"") + key + "\":";
    auto at = json.find(needle);
    if (at == std::string::npos)
        return std::nullopt;
    at += needle.size();
    while (at < json.size() && json[at] == ' ')
        ++at;
    uint64_t value = 0;
    int digits = 0;
    for (; at < json.size() && json[at] >= '0' && json[at] <= '9'; ++at) {
        if (++digits > 19)
            return std::nullopt;
        value = value * 10 + static_cast<uint64_t>(json[at] - '0');
    }
    if (digits == 0)
        return std::nullopt;
    return value;
}

// A gallery file's name, GA<type>_<uid>: its uid, or 0 when it is not one.
uint64_t gallery_uid(const std::wstring& name)
{
    if (name.size() < 5 || (name[0] != L'G' && name[0] != L'g') || (name[1] != L'A' && name[1] != L'a'))
        return 0;
    std::size_t i = 2;
    for (; i < name.size() && iswxdigit(name[i]); ++i) {
    }
    if (i == 2 || i - 2 > 8 || i >= name.size() || name[i] != L'_')
        return 0;
    uint64_t uid = 0;
    int digits = 0;
    for (++i; i < name.size(); ++i) {
        if (name[i] < L'0' || name[i] > L'9' || ++digits > 19)
            return 0;
        uid = uid * 10 + static_cast<uint64_t>(name[i] - L'0');
    }
    return digits ? uid : 0;
}

struct GalleryFile {
    std::wstring name;
    uint64_t uid = 0;
    uint64_t stamp = 0;   // from "creat"; 0: not there
    uint32_t width = 0;
    uint32_t height = 0;
};

// Reads what the listing needs from a gallery file: false when it is not one.
bool read_gallery_file(const std::wstring& path, GalleryFile& out)
{
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ,
                              FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    bool ok = false;
    LARGE_INTEGER size{};
    char head[0x1000];
    DWORD got = 0;
    if (GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart <= kGalleryMaxBytes &&
        ReadFile(file, head, sizeof head, &got, nullptr)) {
        const auto file_size = static_cast<uint64_t>(size.QuadPart);
        if (const auto layout = gallery_layout(head, got, file_size)) {
            ok = true;
            // The JSON chunk: when the photo was taken, and its size.
            char tag[8];
            DWORD n = 0;
            LARGE_INTEGER at{};
            at.QuadPart = static_cast<LONGLONG>(layout->json_offset);
            if (layout->json_offset + sizeof tag <= file_size &&
                SetFilePointerEx(file, at, nullptr, FILE_BEGIN) &&
                ReadFile(file, tag, sizeof tag, &n, nullptr) && n == sizeof tag &&
                std::memcmp(tag, "JSON", 4) == 0) {
                std::string json(std::min(le32(tag + 4), kJsonMaxBytes), '\0');
                if (!json.empty() && ReadFile(file, json.data(), static_cast<DWORD>(json.size()), &n, nullptr)) {
                    json.resize(n);
                    json.resize(std::min(json.size(), json.find('\0')));
                    // Unix time from 2000 to 2100, as 100 ns ticks since 1601.
                    if (const auto creat = json_number(json, "creat");
                        creat && *creat >= 946684800ull && *creat < 4102444800ull)
                        out.stamp = (*creat + 11644473600ull) * 10000000ull;
                    if (const auto w = json_number(json, "width"); w && *w <= 65535)
                        out.width = static_cast<uint32_t>(*w);
                    if (const auto h = json_number(json, "height"); h && *h <= 65535)
                        out.height = static_cast<uint32_t>(*h);
                }
            }
        }
    }
    CloseHandle(file);
    return ok;
}

// The Camera app's photos in `folder`, one per uid: of its sizes, the one
// that keeps the most pixels once cut to `aspect`, then the smaller one (a
// wider one of as many pixels pads the photo out with a blur of itself).
void list_camera(const std::wstring& folder, double aspect, std::vector<Picture>& list)
{
    struct Candidate {
        GalleryFile file;
        double kept = 0.0;    // pixels left once cut to `aspect`
        uint64_t pixels = 0;
    };
    std::vector<Candidate> best;   // the gallery holds 32 photos
    each_file(folder, L"GA*_*", [&](const WIN32_FIND_DATAW& found) {
        Candidate c;
        c.file.name = found.cFileName;
        c.file.uid = gallery_uid(c.file.name);
        if (!c.file.uid || !read_gallery_file(folder + L"\\" + c.file.name, c.file))
            return;
        if (!c.file.stamp)
            c.file.stamp = write_stamp(found);
        const double w = c.file.width, h = c.file.height;
        if (w > 0 && h > 0)
            c.kept = w / h > aspect ? h * h * aspect : w * w / aspect;
        c.pixels = static_cast<uint64_t>(c.file.width) * c.file.height;
        const auto better = [](const Candidate& a, const Candidate& b) {
            if (std::abs(a.kept - b.kept) > 0.01 * std::max(a.kept, b.kept))
                return a.kept > b.kept;
            if (a.pixels != b.pixels)
                return a.pixels < b.pixels;
            return StrCmpLogicalW(a.file.name.c_str(), b.file.name.c_str()) < 0;
        };
        for (auto& b : best) {
            if (b.file.uid == c.file.uid) {
                if (better(c, b))
                    b = std::move(c);
                return;
            }
        }
        best.push_back(std::move(c));
    });
    for (auto& c : best)
        list.push_back({L"camera:" + std::to_wstring(c.file.uid), c.file.stamp,
                        folder + L"\\" + c.file.name, true, c.file.width, c.file.height});
}

// The Camera app's photos, newest first.
std::vector<Picture> camera_photos(const Settings& settings)
{
    std::vector<Picture> list;
    list_camera(settings.gallery, settings.aspect, list);
    std::sort(list.begin(), list.end(), newer);
    return list;
}

// A file's name for a tip or the window: a long one without its middle, and
// no ~ (the game's text codes start with one).
std::string short_name(std::wstring name)
{
    constexpr std::size_t kMost = 44, kEnd = 14;
    if (name.size() > kMost) {
        std::size_t head = kMost - kEnd - 3, tail = name.size() - kEnd;
        // Not between the two halves of a character.
        if (IS_HIGH_SURROGATE(name[head - 1]))
            --head;
        if (IS_LOW_SURROGATE(name[tail]))
            ++tail;
        name = name.substr(0, head) + L"..." + name.substr(tail);
    }
    std::replace(name.begin(), name.end(), L'~', L'-');
    return utf8(name);
}

// How a tip calls a picture: a camera photo by when it was taken, a picture
// file by its name.
std::string tip_name(const Picture& picture)
{
    if (!picture.camera)
        return short_name(is_imported(picture.name) ? picture.name.substr(kImportedPrefixSize) : picture.name);
    const FILETIME utc{static_cast<DWORD>(picture.stamp), static_cast<DWORD>(picture.stamp >> 32)};
    SYSTEMTIME at{}, local{};
    wchar_t date[80] = L"", time[80] = L"";
    if (picture.stamp && FileTimeToSystemTime(&utc, &at) &&
        SystemTimeToTzSpecificLocalTime(nullptr, &at, &local) &&
        GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_SHORTDATE, &local, nullptr, date, 80, nullptr) &&
        GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &local, nullptr, time, 80))
        return "camera photo, " + utf8(date) + " " + utf8(time);
    return "camera photo";
}

// The picture state.ini names: a camera photo in the game's gallery, or a file
// of the Imported Photos folder (2.1.0; whether or not the album is on).
// None: it is gone.
std::optional<Picture> find_picture(const Settings& settings, const std::wstring& name)
{
    if (is_imported(name)) {
        const auto file = imported::find(name.substr(kImportedPrefixSize));
        return file ? std::optional<Picture>(imported_picture(*file)) : std::nullopt;
    }
    for (auto& photo : camera_photos(settings)) {
        if (photo.name == name)
            return std::move(photo);
    }
    return std::nullopt;
}

// ------------------------------------------------------- the part shown ----

// A rectangle, in a picture's pixels or on the screen.
struct Box {
    double x = 0.0, y = 0.0, w = 0.0, h = 0.0;
};

// The part of a width x height picture made the wallpaper, in its pixels: the
// largest part with the screen's shape (`aspect`, width / height), zoomed in
// `zoom` times (1..kMaxZoom), at x, y across the room left (-1..1; 0: the
// middle). Whole pixels, as the picture is cut.
Box crop_part(double width, double height, double aspect, double zoom, double x, double y)
{
    Box part;
    if (!(width >= 1.0 && height >= 1.0 && aspect > 0.0))
        return part;
    double full_w = width, full_h = height;
    if (full_w / full_h > aspect)
        full_w = full_h * aspect;
    else
        full_h = full_w / aspect;
    zoom = std::isfinite(zoom) ? std::clamp(zoom, 1.0, kMaxZoom) : 1.0;
    part.w = std::clamp(std::round(full_w / zoom), 1.0, width);
    part.h = std::clamp(std::round(full_h / zoom), 1.0, height);
    const auto place = [](double room, double at) {
        return std::round(room * (0.5 + 0.5 * (std::isfinite(at) ? std::clamp(at, -1.0, 1.0) : 0.0)));
    };
    part.x = place(width - part.w, x);
    part.y = place(height - part.h, y);
    return part;
}

// Where the part is and how big: what the wallpaper window changes.
struct PartState {
    double zoom = 1.0;
    double x = 0.0;
    double y = 0.0;
};

// Moves the part by dx, dy of its own width and height, inside the picture.
void move_part(double width, double height, double aspect, PartState& s, double dx, double dy)
{
    const Box part = crop_part(width, height, aspect, s.zoom, s.x, s.y);
    if (part.w <= 0.0)
        return;
    const double room_x = width - part.w, room_y = height - part.h;
    if (room_x >= 1.0 && dx != 0.0)
        s.x = std::clamp(s.x + 2.0 * dx * part.w / room_x, -1.0, 1.0);
    if (room_y >= 1.0 && dy != 0.0)
        s.y = std::clamp(s.y + 2.0 * dy * part.h / room_y, -1.0, 1.0);
}

// Zooms the part `factor` times (above 1: in) about the picture's pixel px,
// py: that pixel stays where it is in the part (one outside the part counts
// as the nearest of its edge).
void zoom_part_at(double width, double height, double aspect, PartState& s, double factor, double px, double py)
{
    const Box before = crop_part(width, height, aspect, s.zoom, s.x, s.y);
    if (before.w <= 0.0 || before.h <= 0.0 || !(factor > 0.0) || !std::isfinite(px) || !std::isfinite(py))
        return;
    const double fx = std::clamp((px - before.x) / before.w, 0.0, 1.0);
    const double fy = std::clamp((py - before.y) / before.h, 0.0, 1.0);
    const double at_x = before.x + fx * before.w, at_y = before.y + fy * before.h;
    s.zoom = std::clamp(s.zoom * factor, 1.0, kMaxZoom);
    if (s.zoom < 1.0005)
        s.zoom = 1.0;
    const Box after = crop_part(width, height, aspect, s.zoom, 0.0, 0.0);
    const double room_x = width - after.w, room_y = height - after.h;
    s.x = room_x >= 1.0 ? std::clamp(2.0 * (at_x - fx * after.w) / room_x - 1.0, -1.0, 1.0) : 0.0;
    s.y = room_y >= 1.0 ? std::clamp(2.0 * (at_y - fy * after.h) / room_y - 1.0, -1.0, 1.0) : 0.0;
}

// Zooms the part `factor` times (above 1: in), about its middle.
void zoom_part(double width, double height, double aspect, PartState& s, double factor)
{
    const Box b = crop_part(width, height, aspect, s.zoom, s.x, s.y);
    zoom_part_at(width, height, aspect, s, factor, b.x + b.w / 2.0, b.y + b.h / 2.0);
}

// The part (with the shape `aspect`) that crop_part gives `box` for, as near
// as it can: the inverse of crop_part.
PartState part_of_box(double width, double height, double aspect, const Box& box)
{
    PartState s;
    if (!(width >= 1.0 && height >= 1.0 && aspect > 0.0 && box.h >= 1.0))
        return s;
    // The largest part with that shape, as crop_part has it (not rounded),
    // and the zooms crop_part rounds to the box's height and width: the
    // middle of those, else (a box not of crop_part's making) its height's.
    const double full_h = width / height > aspect ? height : width / aspect, full_w = full_h * aspect;
    double low = full_h / (box.h + 0.5), high = box.h > 0.5 ? full_h / (box.h - 0.5) : kMaxZoom;
    if (box.w >= 1.0) {
        low = std::max(low, full_w / (box.w + 0.5));
        high = std::min(high, box.w > 0.5 ? full_w / (box.w - 0.5) : kMaxZoom);
    }
    s.zoom = std::clamp(low < high ? (low + high) / 2.0 : full_h / box.h, 1.0, kMaxZoom);
    if (s.zoom < 1.0005)
        s.zoom = 1.0;
    const Box sized = crop_part(width, height, aspect, s.zoom, 0.0, 0.0);
    const double room_x = width - sized.w, room_y = height - sized.h;
    s.x = room_x >= 1.0 ? std::clamp(2.0 * box.x / room_x - 1.0, -1.0, 1.0) : 0.0;
    s.y = room_y >= 1.0 ? std::clamp(2.0 * box.y / room_y - 1.0, -1.0, 1.0) : 0.0;
    return s;
}

// Both screens (1.8.0): the lock screen shows the middle of the home screen's
// part, as tall and narrowed to its own shape.
PartState lock_part_from_home(double width, double height, double home_aspect, const PartState& home)
{
    const Box h = crop_part(width, height, home_aspect, home.zoom, home.x, home.y);
    Box l = h;
    l.w = std::clamp(std::round(h.h * kLockAspect), 1.0, std::max(1.0, h.w));
    l.x = h.x + std::round((h.w - l.w) / 2.0);
    return part_of_box(width, height, kLockAspect, l);
}

// ------------------------------------------------------------ decoding ----

struct Job {
    uint64_t serial = 0;
    Picture picture;
    double aspect = 0.64;
    uint32_t max_height = 1280;
    bool chosen = false;          // by the player now (else set again from the last run)
    uint8_t why = kRestore;
    std::string tip;              // said once it is set (empty: the usual)
    double zoom = 1.0;            // the part shown (State)
    double x = 0.0;
    double y = 0.0;
    bool preview = false;         // the whole picture, small, for the wallpaper window
    bool quiet = false;           // no tip or message once it is set (the lock screen's half of Both)
    double dim = 0.0;             // darker by this (1.8.0, the home screen's; darken)
    bool linear = false;          // as linear light (2.1.0, the lock screen's; to_linear)
};

struct Decoded {
    uint64_t serial = 0;
    Picture picture;
    bool chosen = false;
    uint8_t why = kRestore;
    std::string tip;
    bool quiet = false;
    double dim = 0.0;
    bool ok = false;
    std::string error;
    uint32_t source_width = 0;
    uint32_t source_height = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    std::vector<uint8_t> rgba;
};

std::string hresult_text(const char* step, HRESULT hr)
{
    char text[96];
    std::snprintf(text, sizeof text, "%s failed (0x%08lX)", step, static_cast<unsigned long>(hr));
    return text;
}

// A picture opened for reading. A camera photo's JPEG is read from inside its
// gallery file, kept in `bytes` while anything made from it is used.
struct Opened {
    std::string bytes;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICBitmapSource> source;   // what is cut and scaled: the frame, or a picture file's colours over black
    bool swapped = false;              // `source` has red and blue the other way round
    uint16_t orientation = 1;          // how the picture lies in its file (2.1.0; a camera photo: upright)
    UINT width = 0;                    // its size, upright
    UINT height = 0;
};

// Opens `picture`; false, with `error`, when it cannot be read.
bool open_picture(IWICImagingFactory* factory, const Picture& picture, Opened& o, std::string& error)
{
    HRESULT hr = S_OK;
    if (picture.camera) {
        auto file = read_file(picture.path, kGalleryMaxBytes);
        if (!file) {
            error = "the file could not be read";
            return false;
        }
        o.bytes = std::move(*file);
        const auto layout = gallery_layout(o.bytes.data(), o.bytes.size(), o.bytes.size());
        if (!layout) {
            error = "no photo inside (not a gallery file this plugin knows)";
            return false;
        }
        hr = factory->CreateStream(&o.stream);
        if (SUCCEEDED(hr))
            hr = o.stream->InitializeFromMemory(reinterpret_cast<BYTE*>(o.bytes.data()) + layout->jpeg_offset,
                                                layout->jpeg_size);
        if (SUCCEEDED(hr))
            hr = factory->CreateDecoderFromStream(o.stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand,
                                                  &o.decoder);
    } else {
        hr = factory->CreateDecoderFromFilename(picture.path.c_str(), nullptr, GENERIC_READ,
                                                WICDecodeMetadataCacheOnDemand, &o.decoder);
    }
    if (FAILED(hr)) {
        error = picture.camera ? hresult_text("opening the picture", hr) : picture_file::why(hr, picture.path);
        return false;
    }
    hr = o.decoder->GetFrame(0, &o.frame);
    if (SUCCEEDED(hr))
        hr = o.frame->GetSize(&o.width, &o.height);
    if (FAILED(hr) || o.width == 0 || o.height == 0) {
        error = FAILED(hr) ? hresult_text("reading the picture", hr) : "the picture is empty";
        return false;
    }
    o.source = o.frame;
    if (picture.camera)
        return true;
    // (2.1.0) A picture file: it may lie on its side, and be see-through in
    // parts: those are black in a wallpaper, as nothing is behind it. In 32-bit
    // colour before it is scaled (a palette can't be).
    o.orientation = picture_file::orientation(o.frame.Get());
    if (picture_file::on_its_side(o.orientation))
        std::swap(o.width, o.height);
    hr = picture_file::as_32bit(factory, o.frame.Get(), true, o.source, o.swapped);
    if (FAILED(hr)) {
        error = hresult_text("reading its colours", hr);
        return false;
    }
    return true;
}

// Scales `source` (all or a part of `o`'s, w x h as it lies in its file) into
// `out`, out_w x out_h and upright: tight RGBA8, opaque.
bool to_rgba(IWICImagingFactory* factory, const Opened& o, IWICBitmapSource* source, UINT w, UINT h, UINT out_w,
             UINT out_h, Decoded& out)
{
    const bool side = picture_file::on_its_side(o.orientation);
    const UINT to_w = side ? out_h : out_w, to_h = side ? out_w : out_h;   // before it is turned upright
    HRESULT hr = S_OK;
    ComPtr<IWICBitmapSource> scaled = source;
    if (to_w != w || to_h != h) {
        ComPtr<IWICBitmapScaler> scaler;
        hr = factory->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(hr)) {
            hr = scaler->Initialize(source, to_w, to_h, WICBitmapInterpolationModeHighQualityCubic);
            if (FAILED(hr))
                hr = scaler->Initialize(source, to_w, to_h, WICBitmapInterpolationModeFant);
        }
        if (FAILED(hr)) {
            out.error = hresult_text("scaling", hr);
            return false;
        }
        scaled = scaler;
    }
    // A picture file's colours are 32-bit already, each times its alpha: they
    // stay so, which is the picture over black.
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppRGBA;
    if (o.source.Get() != static_cast<IWICBitmapSource*>(o.frame.Get()))
        format = o.swapped ? GUID_WICPixelFormat32bppPBGRA : GUID_WICPixelFormat32bppPRGBA;
    ComPtr<IWICFormatConverter> converter;
    hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr))
        hr = converter->Initialize(scaled.Get(), format, WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeMedianCut);
    if (FAILED(hr)) {
        out.error = hresult_text("converting", hr);
        return false;
    }
    try {
        out.rgba.resize(static_cast<std::size_t>(out_w) * out_h * 4u);
    } catch (...) {
        out.error = "out of memory";
        return false;
    }
    hr = converter->CopyPixels(nullptr, to_w * 4u, static_cast<UINT>(out.rgba.size()), out.rgba.data());
    if (FAILED(hr)) {
        out.rgba.clear();
        out.error = hresult_text("reading the pixels", hr);
        return false;
    }
    // A wallpaper has nothing to see through.
    for (std::size_t i = 3; i < out.rgba.size(); i += 4)
        out.rgba[i] = 0xFF;
    if (o.swapped)
        picture_file::swap_red_blue(out.rgba);
    picture_file::turn_upright(out.rgba, out_w, out_h, o.orientation);
    out.width = out_w;
    out.height = out_h;
    out.ok = true;
    return true;
}

// The size of the wallpaper window's copy of a w x h picture: all of it, at
// most kPreviewSide a side and kPreviewPixels in all.
void preview_size(UINT w, UINT h, UINT& out_w, UINT& out_h)
{
    const double scale = std::min({1.0, kPreviewSide / static_cast<double>(w), kPreviewSide / static_cast<double>(h),
                                   std::sqrt(kPreviewPixels / (static_cast<double>(w) * h))});
    out_w = std::clamp<UINT>(static_cast<UINT>(std::lround(w * scale)), 1u, kPreviewSide);
    out_h = std::clamp<UINT>(static_cast<UINT>(std::lround(h * scale)), 1u, kPreviewSide);
    while (static_cast<double>(out_w) * out_h > kPreviewPixels) {
        if (out_w >= out_h)
            --out_w;
        else
            --out_h;
    }
}

// Darkens tight RGBA8 pixels by `dim` (0..1) as black that strong drawn over
// them would (1.8.0, the darkness bar): each colour times 1 - dim, alpha kept.
void darken(std::vector<uint8_t>& rgba, double dim)
{
    const double keep = 1.0 - std::clamp(dim, 0.0, 1.0);
    if (!(keep < 1.0))
        return;
    uint8_t table[256];
    for (int c = 0; c < 256; ++c)
        table[c] = static_cast<uint8_t>(std::lround(c * keep));
    for (std::size_t i = 0; i + 3 < rgba.size(); i += 4) {
        rgba[i] = table[rgba[i]];
        rgba[i + 1] = table[rgba[i + 1]];
        rgba[i + 2] = table[rgba[i + 2]];
    }
}

// Tight RGBA8 pixels as linear light (2.1.0), for the lock screen: its script
// draws a picture into the phone's screen as it is, and the game takes what is
// there for linear light, so a picture's own values came out too light, its
// colours washed out (a colour chart on both screens, game run fv21c: 128
// looked as 190 does on the home screen, 64 as 137, a dark orange olive).
// Eight bits are few for the dark end of linear light, where one step is a
// visible one: what rounding takes from a pixel goes to its neighbours
// (Floyd and Steinberg's way, row by row there and back), so a dark sky shows
// no steps.
void to_linear(std::vector<uint8_t>& rgba, uint32_t width, uint32_t height)
{
    if (width == 0 || height == 0 || rgba.size() != static_cast<std::size_t>(width) * height * 4u)
        return;
    float light[256];
    for (int v = 0; v < 256; ++v) {
        const double s = v / 255.0;
        light[v] = static_cast<float>(255.0 * (s <= 0.04045 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4)));
    }
    // What this row and the next still owe, three colours a pixel, with one
    // pixel to spare at each end.
    const std::size_t row = (static_cast<std::size_t>(width) + 2) * 3;
    std::vector<float> now(row, 0.0f), next(row, 0.0f);
    for (uint32_t y = 0; y < height; ++y) {
        const bool back = y % 2 != 0;
        const std::ptrdiff_t step = back ? -3 : 3;
        for (uint32_t i = 0; i < width; ++i) {
            const uint32_t x = back ? width - 1 - i : i;
            uint8_t* const px = &rgba[(static_cast<std::size_t>(y) * width + x) * 4u];
            const std::ptrdiff_t at = (static_cast<std::ptrdiff_t>(x) + 1) * 3;
            for (std::ptrdiff_t c = 0; c < 3; ++c) {
                const float want = light[px[c]] + now[static_cast<std::size_t>(at + c)];
                const float given = std::clamp(std::floor(want + 0.5f), 0.0f, 255.0f);
                // Black and white stay so, whatever their neighbours owe.
                const bool end = px[c] == 0 || px[c] == 255;
                const float owed = end ? 0.0f : std::clamp(want - given, -1.0f, 1.0f);
                px[c] = end ? px[c] : static_cast<uint8_t>(given);
                now[static_cast<std::size_t>(at + step + c)] += owed * (7.0f / 16.0f);
                next[static_cast<std::size_t>(at - step + c)] += owed * (3.0f / 16.0f);
                next[static_cast<std::size_t>(at + c)] += owed * (5.0f / 16.0f);
                next[static_cast<std::size_t>(at + step + c)] += owed * (1.0f / 16.0f);
            }
        }
        now.swap(next);
        std::fill(next.begin(), next.end(), 0.0f);
    }
}

// Reads a picture and cuts the part shown out of it (crop_part), scaled to at
// most `max_height` tall (and kMaxSide wide), darkened by the job's `dim`:
// tight RGBA8, opaque; the lock screen's as linear light. A preview job gets
// the whole picture instead, small (preview_size), as it is.
Decoded decode(IWICImagingFactory* factory, const Job& job)
{
    Decoded out;
    out.serial = job.serial;
    out.picture = job.picture;
    out.chosen = job.chosen;
    out.why = job.why;
    out.tip = job.tip;
    out.quiet = job.quiet;
    out.dim = job.preview ? 0.0 : std::clamp(job.dim, 0.0, kMaxDim);
    if (!factory) {
        out.error = "Windows Imaging Component is not available";
        return out;
    }
    Opened o;
    if (!open_picture(factory, job.picture, o, out.error))
        return out;
    const UINT width = o.width, height = o.height;
    out.source_width = width;
    out.source_height = height;
    const auto in_file = [&](const Box& b) {
        return picture_file::area_in_file(
            {static_cast<int>(b.x), static_cast<int>(b.y), static_cast<int>(b.w), static_cast<int>(b.h)},
            static_cast<int>(width), static_cast<int>(height), o.orientation);
    };
    if (job.preview) {
        UINT out_w = 0, out_h = 0;
        preview_size(width, height, out_w, out_h);
        const auto all = in_file({0.0, 0.0, static_cast<double>(width), static_cast<double>(height)});
        to_rgba(factory, o, o.source.Get(), static_cast<UINT>(all.w), static_cast<UINT>(all.h), out_w, out_h, out);
        return out;
    }

    const auto part = in_file(crop_part(width, height, job.aspect, job.zoom, job.x, job.y));
    const WICRect rect{part.x, part.y, part.w, part.h};
    ComPtr<IWICBitmapClipper> clipper;
    HRESULT hr = factory->CreateBitmapClipper(&clipper);
    if (SUCCEEDED(hr))
        hr = clipper->Initialize(o.source.Get(), &rect);
    if (FAILED(hr)) {
        out.error = hresult_text("cropping", hr);
        return out;
    }
    // The size of the unzoomed part, scaled down to fit: a zoomed part is
    // scaled up to it, so every part of a picture has the same size.
    const Box whole = crop_part(width, height, job.aspect, 1.0, 0.0, 0.0);
    const double scale = std::min({1.0, job.max_height / whole.h, kMaxSide / whole.w});
    const UINT out_w = std::max<UINT>(1u, static_cast<UINT>(std::lround(whole.w * scale)));
    const UINT out_h = std::max<UINT>(1u, static_cast<UINT>(std::lround(whole.h * scale)));
    if (to_rgba(factory, o, clipper.Get(), static_cast<UINT>(part.w), static_cast<UINT>(part.h), out_w, out_h, out)) {
        darken(out.rgba, out.dim);
        if (job.linear)
            to_linear(out.rgba, out.width, out.height);
    }
    return out;
}

// ------------------------------------------------------------- worker ----

// One thread reads pictures; only the newest job is kept.
class Worker {
public:
    ~Worker() { stop(); }

    void post(Job job)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            job_ = std::move(job);
        }
        if (!thread_) {
            HANDLE thread = CreateThread(nullptr, 0, &Worker::run, this, 0, nullptr);
            if (!thread)
                return;
            thread_ = thread;
        }
        wake_.notify_one();
    }

    std::optional<Decoded> take()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        std::optional<Decoded> out = std::move(done_);
        done_.reset();
        return out;
    }

    void stop()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stopping_ = true;
        }
        wake_.notify_one();
        if (thread_) {
            // A read can take a moment; the module is pinned, so a thread
            // still reading at exit runs no unloaded code.
            WaitForSingleObject(thread_, 3000);
            CloseHandle(thread_);
            thread_ = nullptr;
        }
    }

private:
    static DWORD WINAPI run(void* self)
    {
        static_cast<Worker*>(self)->loop();
        return 0;
    }

    void loop()
    {
        const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        {
            ComPtr<IWICImagingFactory> factory;
            if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                        IID_PPV_ARGS(&factory))))
                factory.Reset();
            for (;;) {
                Job job;
                {
                    std::unique_lock<std::mutex> lock(mutex_);
                    wake_.wait(lock, [this] { return stopping_ || job_.has_value(); });
                    if (stopping_)
                        break;
                    job = std::move(*job_);
                    job_.reset();
                }
                Decoded decoded = decode(factory.Get(), job);
                std::lock_guard<std::mutex> lock(mutex_);
                done_ = std::move(decoded);
            }
        }
        if (SUCCEEDED(com))
            CoUninitialize();
    }

    std::mutex mutex_;
    std::condition_variable wake_;
    std::optional<Job> job_;
    std::optional<Decoded> done_;
    bool stopping_ = false;
    HANDLE thread_ = nullptr;
};

// ------------------------------------------------- the wallpaper window ----
// Drawn on VISE's overlay by the plugin, or into a picture by the console
// test, through a Painter.

struct Rgba {
    float r = 1.0f, g = 1.0f, b = 1.0f, a = 1.0f;
};

struct Painter {
    std::function<void(const Box&, Rgba, float rounding)> fill;
    std::function<void(const Box&, Rgba, float rounding, float thickness)> outline;
    std::function<void(double x1, double y1, double x2, double y2, Rgba, float thickness)> line;
    // Text with its top left at x, y.
    std::function<void(double x, double y, const std::string&, float size, int32_t weight, Rgba)> text;
    std::function<void(const std::string&, float size, int32_t weight, float& w, float& h)> measure;
    // Draws the whole photo in the box; false: it is not there (yet).
    std::function<bool(const Box&)> photo;
    // Draws only inside the box until unclip; both may be empty.
    std::function<void(const Box&)> clip;
    std::function<void()> unclip;
};

// An entry of the window's key list: its keys and what they do.
struct KeyHint {
    std::vector<std::string> keys;
    std::string label;
    bool active = true;   // false: it does nothing now (drawn faint)
    bool pad = false;     // the keys are a controller's buttons (A, B, X, LB, RB, RS, D-pad)
    bool room_x = true;   // the arrow keys' glyph: false draws Left and Right faint
    bool room_y = true;   // and Up and Down
};

// Drawn in a key list in place of a key's name (no key's name starts with
// \x1f): the four arrow keys as on a keyboard, and the mouse with its left
// button lit (to drag) or its wheel lit (to zoom).
const char* const kArrowKeys = "\x1f" "arrow keys";
const char* const kMouseDrag = "\x1f" "mouse drag";
const char* const kMouseWheel = "\x1f" "mouse wheel";
// How much taller than a cap the glyphs are drawn (centred on the cap's row).
constexpr double kArrowKeysTall = 1.25, kMouseTall = 1.12, kMouseWide = 0.62;

// The arrow keys' glyph, `h` tall: the size of each of its keys, and the gap
// between them.
double arrow_key_size(double h, double& gap)
{
    gap = std::max(1.0, h * 0.07);
    return (h - gap) / 2.0;
}

double arrow_keys_width(double h)
{
    double gap = 0.0;
    const double key = arrow_key_size(h, gap);
    return 3.0 * key + 2.0 * gap;
}

// A small solid triangle pointing `dir` (0 left, 1 up, 2 down, 3 right),
// centred on cx, cy, `s` across its base: lines under a pixel apart.
void draw_triangle(const Painter& paint, double cx, double cy, double s, int dir, Rgba c)
{
    if (!paint.line)
        return;
    const double half = s / 2.0, depth = s * 0.6;
    const int steps = std::max(2, static_cast<int>(std::ceil(depth / 0.7)));
    for (int i = 0; i < steps; ++i) {
        const double t = depth * i / steps;              // from the base towards the tip
        const double w = half * (1.0 - t / depth);
        const double along = t - depth / 2.0;            // from the middle, towards the tip
        switch (dir) {
        case 0:
            paint.line(cx - along, cy - w, cx - along, cy + w, c, 1.0f);
            break;
        case 3:
            paint.line(cx + along, cy - w, cx + along, cy + w, c, 1.0f);
            break;
        case 1:
            paint.line(cx - w, cy - along, cx + w, cy - along, c, 1.0f);
            break;
        default:
            paint.line(cx - w, cy + along, cx + w, cy + along, c, 1.0f);
            break;
        }
    }
}

// The four arrow keys, `h` tall at x, y: Up above Left, Down and Right. Left
// and Right faint without room_x, Up and Down without room_y.
void draw_arrow_keys(const Painter& paint, double x, double y, double h, float f, float a, bool room_x, bool room_y)
{
    double gap = 0.0;
    const double key = arrow_key_size(h, gap);
    const float rounding = static_cast<float>(key * 0.24);
    const float edge = std::max(1.0f, f * 0.06f);
    const struct {
        double x, y;
        int dir;
        bool on;
    } keys[4] = {
        {x + key + gap, y, 1, room_y},
        {x, y + key + gap, 0, room_x},
        {x + key + gap, y + key + gap, 2, room_y},
        {x + 2.0 * (key + gap), y + key + gap, 3, room_x},
    };
    for (const auto& k : keys) {
        const float ka = k.on ? a : a * 0.38f;
        paint.fill({k.x, k.y, key, key}, {1.0f, 1.0f, 1.0f, 0.13f * ka}, rounding);
        paint.outline({k.x, k.y, key, key}, {1.0f, 1.0f, 1.0f, 0.55f * ka}, rounding, edge);
        draw_triangle(paint, k.x + key / 2.0, k.y + key / 2.0, key * 0.46, k.dir, {1.0f, 1.0f, 1.0f, 0.96f * ka});
    }
}

// A mouse filling w x h at x, y: its body, the seams of its buttons, and its
// wheel (to zoom) or its left button (to drag) lit.
void draw_mouse(const Painter& paint, double x, double y, double w, double h, float f, float a, bool wheel)
{
    const float edge = std::max(1.0f, f * 0.07f);
    const float round = static_cast<float>(w * 0.48);
    paint.fill({x, y, w, h}, {1.0f, 1.0f, 1.0f, 0.13f * a}, round);
    paint.outline({x, y, w, h}, {1.0f, 1.0f, 1.0f, 0.55f * a}, round, edge);
    const double split = y + h * 0.44;   // the buttons' bottom edge
    const Rgba seam{1.0f, 1.0f, 1.0f, 0.55f * a}, lit{1.0f, 1.0f, 1.0f, 0.96f * a};
    const double ww = std::max(2.0, w * 0.22), wy = y + h * 0.1, wh = h * 0.24;   // the wheel
    if (paint.line) {
        paint.line(x, split, x + w, split, seam, edge);
        if (wheel) {
            paint.line(x + w / 2.0, y, x + w / 2.0, wy, seam, edge);
            paint.line(x + w / 2.0, wy + wh, x + w / 2.0, split, seam, edge);
        } else {
            paint.line(x + w / 2.0, y, x + w / 2.0, split, seam, edge);
        }
    }
    if (wheel) {
        paint.fill({x + (w - ww) / 2.0, wy, ww, wh}, lit, static_cast<float>(ww / 2.0));
    } else {
        const double in = edge * 1.6;
        paint.fill({x + in, y + in, w / 2.0 - in * 1.5, split - y - in * 1.5}, lit, static_cast<float>(round - in));
    }
}

// A controller's face button, drawn round.
bool round_button(const std::string& k)
{
    return k == "A" || k == "B" || k == "X" || k == "Y";
}

// How wide a key's cap is drawn: a key's as its name, at least square; a
// face button and the D-pad square.
double cap_width(const std::string& k, bool pad, float tw, float cap_h, float cap_pad)
{
    if (k == kArrowKeys)
        return arrow_keys_width(cap_h * kArrowKeysTall);
    if (k == kMouseDrag || k == kMouseWheel)
        return cap_h * kMouseTall * kMouseWide;
    if (pad && (round_button(k) || k == "D-pad"))
        return cap_h;
    return std::max<double>(tw + 2.0f * cap_pad, cap_h);
}

// One cap at x, y (w x h): a key's, or a controller's button (`pad`): A, B,
// X and Y round, white with a black letter, a stick (RS, LS) as a pill, the
// D-pad as a cross; or a glyph (kArrowKeys, kMouseDrag, kMouseWheel). `a`:
// its strength (faint when it does nothing now); tw, th: its name's size at
// `f`; room_x, room_y: for the arrow keys.
void draw_cap(const Painter& paint, const std::string& k, bool pad, double x, double y, double w, double h,
              float f, float a, float tw, float th, bool room_x = true, bool room_y = true)
{
    if (k == kArrowKeys) {
        const double gh = h * kArrowKeysTall;
        draw_arrow_keys(paint, x, y - (gh - h) / 2.0, gh, f, a, room_x, room_y);
        return;
    }
    if (k == kMouseDrag || k == kMouseWheel) {
        const double gh = h * kMouseTall;
        draw_mouse(paint, x, y - (gh - h) / 2.0, w, gh, f, a, k == kMouseWheel);
        return;
    }
    if (pad && round_button(k)) {
        paint.fill({x, y, w, h}, {1.0f, 1.0f, 1.0f, 0.92f * a}, static_cast<float>(h / 2.0));
        paint.text(x + (w - tw) / 2.0, y + (h - th) / 2.0, k, f, VISE_TEXT_WEIGHT_BOLD, {0.0f, 0.0f, 0.0f, a});
        return;
    }
    const float rounding = pad && (k == "RS" || k == "LS") ? static_cast<float>(h / 2.0) : f * 0.3f;
    paint.fill({x, y, w, h}, {1.0f, 1.0f, 1.0f, 0.13f * a}, rounding);
    paint.outline({x, y, w, h}, {1.0f, 1.0f, 1.0f, 0.55f * a}, rounding, std::max(1.0f, f * 0.07f));
    if (pad && k == "D-pad") {
        const double t = h * 0.2, l = h * 0.62;
        const Rgba c{1.0f, 1.0f, 1.0f, 0.92f * a};
        paint.fill({x + (w - l) / 2.0, y + (h - t) / 2.0, l, t}, c, static_cast<float>(t * 0.3));
        paint.fill({x + (w - t) / 2.0, y + (h - l) / 2.0, t, l}, c, static_cast<float>(t * 0.3));
        return;
    }
    paint.text(x + (w - tw) / 2.0, y + (h - th) / 2.0, k, f, VISE_TEXT_WEIGHT_BOLD, {1.0f, 1.0f, 1.0f, 0.96f * a});
}

// What the window shows.
struct EditorScreen {
    std::string name;                 // the photo's
    uint32_t width = 0;               // the photo's size; 0: not known yet
    uint32_t height = 0;
    double aspect = 0.64;             // the home screen's (width / height)
    PartState part;                   // with the shape of the screen chosen (both: the home screen's)
    std::string note;                 // where the photo is not shown: why
    std::vector<KeyHint> keys;
    // The screens (1.8.0): a choice once the lock screen's script runs.
    bool screens = false;
    int target = kHomeScreen;         // the screen chosen (Target)
    bool lock_off = false;            // lock_screen is off in the settings (2.0.0)
    bool pad = false;                 // a controller's Y switches the screen (else Tab)
    // The darkness (1.8.0), by screen (kHomeScreen, kLockScreen): a bar under
    // each phone shown sets its screen's.
    double dim[2] = {0.0, kLockDim};
    int dim_hot = -1;                 // the bar under the cursor or being dragged (-1: none)
};

// Where the window's parts went.
struct EditorLayout {
    float font = 0.0f;
    Box window, photo, frame, phone, screen, shown;
    // Both screens: the lock screen's phone (the ones above are the home screen's).
    Box phone2, screen2, shown2;
    Box screens[kTargets];            // the screens' choices (1.8.0; none without a choice)
    // The darkness bars (1.8.0), by screen: their tracks (none: not shown),
    // and where a press takes each.
    Box dims[2], dim_hits[2];
};

// The shape of the part for a screen: the lock screen's own, else the home
// screen's (both: the home screen's; the lock screen shows its middle).
double target_aspect(int target, double home_aspect)
{
    return target == kLockScreen ? kLockAspect : home_aspect;
}

// A padlock `h` tall, centred on cx, its top at y: the lock screen's mark on
// the window's phone, as the lock screen has one over its clock.
void draw_padlock(const Painter& paint, double cx, double y, double h, Rgba c)
{
    const double bw = h * 0.8, bh = h * 0.56;   // its body
    const double by = y + h - bh;
    const float t = static_cast<float>(std::max(1.5, h * 0.13));
    // Its shackle: a rounded outline, its lower half under the body.
    const double r = h * 0.25;
    paint.outline({cx - r, y + t / 2.0, 2.0 * r, by - y + bh / 2.0}, c, static_cast<float>(r), t);
    paint.fill({cx - bw / 2.0, by, bw, bh}, c, static_cast<float>(h * 0.1));
}

// What the lock screen's script draws over its photo, on the screen `s`:
// black at `dim` over all of it (the darkness its bar sets; none at 0), a
// shade from the top (40 % at the edge, none 440 of its 1080 units down) and
// one at the bottom (none at 860, 40 % at the edge), for its clock and its
// cards.
void draw_lock_shades(const Painter& paint, const Box& s, double dim)
{
    if (dim > 0.0)
        paint.fill(s, {0.0f, 0.0f, 0.0f, static_cast<float>(std::min(dim, kMaxDim))}, 0.0f);
    const auto shade = [&](double from, double to, float a_from, float a_to, int strips) {
        for (int i = 0; i < strips; ++i) {
            const double y0 = std::round(from + (to - from) * i / strips);
            const double y1 = std::round(from + (to - from) * (i + 1) / strips);
            const float a = a_from + (a_to - a_from) * (static_cast<float>(i) + 0.5f) / strips;
            if (y1 > y0 && a > 0.0f)
                paint.fill({s.x, y0, s.w, y1 - y0}, {0.0f, 0.0f, 0.0f, a}, 0.0f);
        }
    };
    shade(s.y, s.y + s.h * 440.0 / 1080.0, 0.40f, 0.0f, 24);
    shade(s.y + s.h * 860.0 / 1080.0, s.y + s.h, 0.0f, 0.40f, 12);
}

// Whether the window shows a darkness bar for `screen` (kHomeScreen,
// kLockScreen) with `target` chosen: the one under each phone shown.
bool dim_shown(int target, int screen)
{
    return target == kBothScreens || target == screen;
}

// The darkness `dim` as the bar says it: a whole percent.
std::string dim_text(double dim)
{
    char text[16];
    std::snprintf(text, sizeof text, "%d%%", static_cast<int>(std::lround(std::clamp(dim, 0.0, 1.0) * 100.0)));
    return text;
}

// A darkness bar (1.8.0) in the row x, y (w x h) under a phone: "Darkness",
// a track with a knob at `dim` (0 at its left end, kMaxDim at its right) and
// the darkness in percent. `hot`: under the cursor or being dragged (a bigger
// knob). Returns the track; `hit`: where a press takes the bar.
Box draw_dim_bar(const Painter& paint, double x, double y, double w, double h, double dim, float f, float text_size,
                 bool hot, Box& hit)
{
    float lw = 0.0f, lh = 0.0f, mw = 0.0f, mh = 0.0f;
    paint.measure("Darkness", text_size, VISE_TEXT_WEIGHT_REGULAR, lw, lh);
    paint.measure(dim_text(kMaxDim), text_size, VISE_TEXT_WEIGHT_BOLD, mw, mh);   // the widest it says
    const double gap = f * 0.5, knob = f * 0.5, cy = y + h / 2.0;
    const double tx = x + lw + gap + knob;
    const double tw = std::max<double>(f * 2.0, w - lw - mw - 2.0 * gap - 2.0 * knob);
    const double th = std::max(3.0, f * 0.26);
    const Box track{tx, cy - th / 2.0, tw, th};
    const double at = std::clamp(dim / kMaxDim, 0.0, 1.0);
    paint.text(x, cy - lh / 2.0, "Darkness", text_size, VISE_TEXT_WEIGHT_REGULAR, {1.0f, 1.0f, 1.0f, 0.65f});
    paint.fill(track, {1.0f, 1.0f, 1.0f, 0.22f}, static_cast<float>(th / 2.0));
    if (tw * at >= 1.0)
        paint.fill({tx, track.y, tw * at, th}, {1.0f, 1.0f, 1.0f, 0.85f}, static_cast<float>(th / 2.0));
    const double r = hot ? knob * 1.25 : knob;
    const Box k{tx + tw * at - r, cy - r, 2.0 * r, 2.0 * r};
    paint.fill(k, {1.0f, 1.0f, 1.0f, 1.0f}, static_cast<float>(r));
    paint.outline(k, {0.0f, 0.0f, 0.0f, 0.45f}, static_cast<float>(r), std::max(1.0f, f * 0.07f));
    const std::string said = dim_text(dim);
    float vw = 0.0f, vh = 0.0f;
    paint.measure(said, text_size, VISE_TEXT_WEIGHT_BOLD, vw, vh);
    paint.text(x + w - vw, cy - vh / 2.0, said, text_size, VISE_TEXT_WEIGHT_BOLD, {1.0f, 1.0f, 1.0f, 0.9f});
    hit = {tx - knob * 1.5, y, tw + knob * 3.0, h};
    return track;
}

EditorLayout draw_editor(const Painter& paint, float W, float H, const EditorScreen& s)
{
    EditorLayout L;
    if (!(W > 0.0f && H > 0.0f) || !paint.fill || !paint.outline || !paint.text || !paint.measure)
        return L;
    const float f = std::clamp(H * 0.0185f, 12.0f, 34.0f);
    L.font = f;
    const Rgba white{1.0f, 1.0f, 1.0f, 1.0f};
    const bool known = s.width > 0 && s.height > 0;
    // Before its size is known: a camera photo's shape.
    const double pic_w = known ? s.width : 1920.0, pic_h = known ? s.height : 1080.0;
    const double home_aspect = s.aspect > 0.0 ? s.aspect : 0.64;
    const int target = s.screens ? std::clamp(s.target, 0, kTargets - 1) : kHomeScreen;
    const double aspect = target_aspect(target, home_aspect);   // the outline's
    const bool both = target == kBothScreens;

    const double pad = f * 1.3, gap = f * 2.0;
    const double title_h = f * 1.6, sub_h = f * 1.35, row_gap = f * 0.9, keys_gap = f * 1.2;
    const float cap_h = f * 1.45f, cap_pad = f * 0.45f, cap_gap = f * 0.3f, label_gap = f * 0.55f,
                entry_gap = f * 1.7f, line_h = f * 2.0f;
    // The phones: their screens as tall as the photo's room, one phone per
    // screen the photo goes to (each in its screen's shape), the screen's
    // name under it when there is a choice of screens, and under that its
    // darkness bar (1.8.0).
    const double box_h = H * 0.5;
    const double bezel = f * 0.55, bezel_v = f * 1.3;
    const double sh = box_h * 0.94, sw = sh * aspect, sw2 = both ? sh * kLockAspect : 0.0;
    const double phone_w = sw + 2.0 * bezel, phone_w2 = both ? sw2 + 2.0 * bezel : 0.0;
    const double phones_gap = both ? f * 1.2 : 0.0;
    const double phones_w = phone_w + phones_gap + phone_w2;
    const double phone_h = sh + 2.0 * bezel_v;
    const double caption_h = s.screens ? f * 1.6 : 0.0;
    const double bar_h = f * 1.7;
    const double under_h = caption_h + bar_h;   // under a phone
    // The photo: at most about half the screen each way, with room for the
    // phones beside it.
    const double room_w = W * 0.92 - 2.0 * pad;
    const double box_w = std::max(W * 0.2, std::min(W * 0.52, room_w - gap - phones_w));
    const double scale = std::min(box_w / pic_w, box_h / pic_h);
    const double pw = pic_w * scale, ph = pic_h * scale;
    const double row_h = std::max(ph, phone_h + under_h);
    const double row_w = pw + gap + phones_w;

    // The key list's entries, each as wide as its key caps and its label.
    std::vector<double> entry_w(s.keys.size(), 0.0);
    double one_line = 0.0;
    for (std::size_t i = 0; i < s.keys.size(); ++i) {
        double w = 0.0;
        for (const auto& k : s.keys[i].keys) {
            float tw = 0.0f, th = 0.0f;
            paint.measure(k, f, VISE_TEXT_WEIGHT_BOLD, tw, th);
            w += cap_width(k, s.keys[i].pad, tw, cap_h, cap_pad) + cap_gap;
        }
        float tw = 0.0f, th = 0.0f;
        paint.measure(s.keys[i].label, f, VISE_TEXT_WEIGHT_REGULAR, tw, th);
        w += (s.keys[i].keys.empty() ? 0.0 : label_gap - cap_gap) + tw;
        entry_w[i] = w;
        one_line += (i ? entry_gap : 0.0) + w;
    }

    // The screens' row (1.8.0): the key that switches, then a pill for each
    // screen, as wide as its name in bold.
    const std::string switch_key = s.pad ? "Y" : "Tab";
    float switch_tw = 0.0f, switch_th = 0.0f;
    double switch_w = 0.0, screens_w = 0.0;
    double pill_w[kTargets] = {};
    const double pill_pad = f * 0.8, pill_gap = f * 0.4;
    if (s.screens) {
        paint.measure(switch_key, f, VISE_TEXT_WEIGHT_BOLD, switch_tw, switch_th);
        switch_w = cap_width(switch_key, s.pad, switch_tw, cap_h, cap_pad);
        screens_w = switch_w + label_gap;
        for (int t = 0; t < kTargets; ++t) {
            float tw = 0.0f, th = 0.0f;
            paint.measure(kTargetLabels[t], f, VISE_TEXT_WEIGHT_BOLD, tw, th);
            pill_w[t] = tw + 2.0 * pill_pad;
            screens_w += (t ? pill_gap : 0.0) + pill_w[t];
        }
    }
    const double screens_h = s.screens ? cap_h + row_gap : 0.0;

    // The window: as wide as the photo and the phones, or as the key list on
    // one line, the title row and the screens' row, when the screen has room.
    const float title_size = f * 1.25f, text_size = f * 0.9f;
    std::string subtitle = "The part inside the outline becomes the phone's wallpaper.";
    if (s.screens) {
        if (target == kLockScreen)
            subtitle = "The part inside the outline becomes the lock screen's wallpaper.";
        else if (both)
            subtitle = "The part inside the outline becomes the home screen's wallpaper; the lock screen shows the "
                       "part between the dashed lines.";
        else
            subtitle = "The part inside the outline becomes the home screen's wallpaper.";
        if (target != kHomeScreen && s.lock_off)
            subtitle += " The lock screen is off in FramedVI's settings.";
    }
    float title_w = 0.0f, name_w = 0.0f, sub_w = 0.0f, ignored_h = 0.0f;
    paint.measure("Wallpaper", title_size, VISE_TEXT_WEIGHT_BOLD, title_w, ignored_h);
    if (!s.name.empty())
        paint.measure(s.name, text_size, VISE_TEXT_WEIGHT_REGULAR, name_w, ignored_h);
    paint.measure(subtitle, text_size, VISE_TEXT_WEIGHT_REGULAR, sub_w, ignored_h);
    const double wanted = std::max<double>({one_line, sub_w, title_w + gap + name_w, screens_w});
    const double content_w = std::max(row_w, std::min(wanted, room_w));

    // The key list's lines: onto the next one when one is full.
    std::vector<double> entry_x(s.keys.size(), 0.0), entry_y(s.keys.size(), 0.0);
    double lx = 0.0, ly = 0.0;
    int lines = s.keys.empty() ? 0 : 1;
    for (std::size_t i = 0; i < s.keys.size(); ++i) {
        if (lx > 0.0 && lx + entry_w[i] > content_w + 0.5) {
            lx = 0.0;
            ly += line_h;
            ++lines;
        }
        entry_x[i] = lx;
        entry_y[i] = ly;
        lx += entry_w[i] + entry_gap;
    }
    const double keys_h = lines ? (lines - 1) * line_h + cap_h : 0.0;

    const double win_w = content_w + 2.0 * pad;
    const double win_h =
        pad + title_h + sub_h + row_gap + screens_h + row_h + (lines ? keys_gap + keys_h : 0.0) + pad;
    L.window = {std::max(0.0, (W - win_w) / 2.0), std::max(0.0, (H - win_h) / 2.0), win_w, win_h};
    const Box& win = L.window;
    const float round_win = f * 0.8f;
    paint.fill(win, {0.05f, 0.055f, 0.07f, 0.95f}, round_win);
    paint.outline(win, {1.0f, 1.0f, 1.0f, 0.12f}, round_win, 1.0f);

    // The title, the photo's name, and what the outline means.
    const double left = win.x + pad, top = win.y + pad;
    paint.text(left, top, "Wallpaper", title_size, VISE_TEXT_WEIGHT_BOLD, white);
    if (!s.name.empty())
        paint.text(win.x + win.w - pad - name_w, top + (title_size - text_size) * 0.55, s.name, text_size,
                   VISE_TEXT_WEIGHT_REGULAR, {1.0f, 1.0f, 1.0f, 0.6f});
    paint.text(left, top + title_h, subtitle, text_size, VISE_TEXT_WEIGHT_REGULAR, {1.0f, 1.0f, 1.0f, 0.72f});

    // The screens: the key that switches them, then the screens, the one
    // chosen lit.
    double row_top = top + title_h + sub_h + row_gap;
    if (s.screens) {
        double x = left;
        draw_cap(paint, switch_key, s.pad, x, row_top, switch_w, cap_h, f, 1.0f, switch_tw, switch_th);
        x += switch_w + label_gap;
        for (int t = 0; t < kTargets; ++t) {
            const Box pill{x, row_top, pill_w[t], cap_h};
            L.screens[t] = pill;
            const bool on = t == target;
            const float round = static_cast<float>(cap_h / 2.0);
            if (on) {
                paint.fill(pill, {1.0f, 1.0f, 1.0f, 0.92f}, round);
            } else {
                paint.fill(pill, {1.0f, 1.0f, 1.0f, 0.07f}, round);
                paint.outline(pill, {1.0f, 1.0f, 1.0f, 0.3f}, round, std::max(1.0f, f * 0.07f));
            }
            const int32_t weight = on ? VISE_TEXT_WEIGHT_BOLD : VISE_TEXT_WEIGHT_REGULAR;
            float tw = 0.0f, th = 0.0f;
            paint.measure(kTargetLabels[t], f, weight, tw, th);
            paint.text(pill.x + (pill.w - tw) / 2.0, pill.y + (cap_h - th) / 2.0, kTargetLabels[t], f, weight,
                       on ? Rgba{0.04f, 0.04f, 0.06f, 1.0f} : Rgba{1.0f, 1.0f, 1.0f, 0.85f});
            x += pill_w[t] + pill_gap;
        }
        row_top += screens_h;
    }

    // The photo and the phones, side by side in the middle.
    const double row_left = left + (content_w - row_w) / 2.0;
    const double phones_top = row_top + (row_h - (phone_h + under_h)) / 2.0;
    L.photo = {row_left, row_top + (row_h - ph) / 2.0, pw, ph};
    L.phone = {row_left + pw + gap, phones_top, phone_w, phone_h};
    L.screen = {L.phone.x + bezel, L.phone.y + bezel_v, sw, sh};
    if (both) {
        L.phone2 = {L.phone.x + phone_w + phones_gap, phones_top, phone_w2, phone_h};
        L.screen2 = {L.phone2.x + bezel, L.phone2.y + bezel_v, sw2, sh};
    }
    const Box& photo = L.photo;

    // The photo, and on it the part kept: the rest dimmed, the part outlined.
    const bool has_photo = known && paint.photo && paint.photo(photo);
    if (!has_photo) {
        paint.fill(photo, {0.13f, 0.13f, 0.16f, 1.0f}, 0.0f);
        const std::string note = s.note.empty() ? "Reading the photo..." : s.note;
        float nw = 0.0f, nh = 0.0f;
        paint.measure(note, f, VISE_TEXT_WEIGHT_REGULAR, nw, nh);
        paint.text(photo.x + (photo.w - nw) / 2.0, photo.y + (photo.h - nh) / 2.0, note, f,
                   VISE_TEXT_WEIGHT_REGULAR, {1.0f, 1.0f, 1.0f, 0.75f});
    }
    Box part;
    if (known) {
        part = crop_part(s.width, s.height, aspect, s.part.zoom, s.part.x, s.part.y);
        const double k = pw / s.width;
        L.frame = {photo.x + part.x * k, photo.y + part.y * k, part.w * k, part.h * k};
        const Box& fr = L.frame;
        const Rgba dim{0.0f, 0.0f, 0.0f, 0.62f};
        const Box around[4] = {
            {photo.x, photo.y, photo.w, fr.y - photo.y},
            {photo.x, fr.y + fr.h, photo.w, photo.y + photo.h - (fr.y + fr.h)},
            {photo.x, fr.y, fr.x - photo.x, fr.h},
            {fr.x + fr.w, fr.y, photo.x + photo.w - (fr.x + fr.w), fr.h},
        };
        for (const auto& b : around) {
            if (b.w >= 0.5 && b.h >= 0.5)
                paint.fill(b, dim, 0.0f);
        }
        if (paint.line) {
            const Rgba third{1.0f, 1.0f, 1.0f, 0.25f};
            for (int i = 1; i <= 2; ++i) {
                paint.line(fr.x + fr.w * i / 3.0, fr.y, fr.x + fr.w * i / 3.0, fr.y + fr.h, third, 1.0f);
                paint.line(fr.x, fr.y + fr.h * i / 3.0, fr.x + fr.w, fr.y + fr.h * i / 3.0, third, 1.0f);
            }
        }
        const float t = std::max(2.0f, f * 0.12f);
        paint.outline(fr, {1.0f, 1.0f, 1.0f, 0.95f}, 0.0f, t);
        if (paint.line) {
            // Corner marks.
            const double m = std::min(fr.w, fr.h) * 0.14;
            const float tc = t * 2.0f;
            const double x0 = fr.x, x1 = fr.x + fr.w, y0 = fr.y, y1 = fr.y + fr.h;
            paint.line(x0, y0, x0 + m, y0, white, tc);
            paint.line(x0, y0, x0, y0 + m, white, tc);
            paint.line(x1, y0, x1 - m, y0, white, tc);
            paint.line(x1, y0, x1, y0 + m, white, tc);
            paint.line(x0, y1, x0 + m, y1, white, tc);
            paint.line(x0, y1, x0, y1 - m, white, tc);
            paint.line(x1, y1, x1 - m, y1, white, tc);
            paint.line(x1, y1, x1, y1 - m, white, tc);
        }
        const double kx = sw / part.w, ky = sh / part.h;
        L.shown = {L.screen.x - part.x * kx, L.screen.y - part.y * ky, s.width * kx, s.height * ky};
        if (both) {
            // The lock screen's part: its sides, dashed, inside the outline.
            const PartState lp_state = lock_part_from_home(s.width, s.height, home_aspect, s.part);
            const Box lp = crop_part(s.width, s.height, kLockAspect, lp_state.zoom, lp_state.x, lp_state.y);
            if (paint.line) {
                const Rgba dash{1.0f, 1.0f, 1.0f, 0.9f};
                const float dt = std::max(1.5f, t * 0.75f);
                const double on = std::max(3.0, f * 0.45), off = std::max(2.0, f * 0.3);
                for (const double side : {lp.x, lp.x + lp.w}) {
                    const double x = photo.x + side * k;
                    for (double y = photo.y + lp.y * k; y < photo.y + (lp.y + lp.h) * k; y += on + off)
                        paint.line(x, y, x, std::min(y + on, photo.y + (lp.y + lp.h) * k), dash, dt);
                }
            }
            const double kx2 = sw2 / lp.w, ky2 = sh / lp.h;
            L.shown2 = {L.screen2.x - lp.x * kx2, L.screen2.y - lp.y * ky2, s.width * kx2, s.height * ky2};
        }
    }

    // A phone, showing its part as dark as its screen's bar says: the lock
    // screen's with the lock screen's shades over the photo and a padlock;
    // the screen's name under it when there is a choice, then its bar.
    const auto phone = [&](const Box& body, const Box& screen, const Box& shown, bool lock, const char* name) {
        const int which = lock ? kLockScreen : kHomeScreen;
        const double dim = std::clamp(s.dim[which], 0.0, kMaxDim);
        const float round_phone = static_cast<float>(body.w * 0.13);
        paint.fill(body, {0.02f, 0.02f, 0.025f, 1.0f}, round_phone);
        paint.outline(body, {1.0f, 1.0f, 1.0f, 0.25f}, round_phone, std::max(1.0f, f * 0.08f));
        paint.fill({body.x + body.w * 0.39, body.y + bezel_v * 0.38, body.w * 0.22, f * 0.24},
                   {1.0f, 1.0f, 1.0f, 0.14f}, f * 0.12f);
        bool on_phone = false;
        if (has_photo && known && paint.clip && paint.unclip) {
            paint.clip(screen);
            on_phone = paint.photo(shown);
            paint.unclip();
        }
        if (!on_phone)
            paint.fill(screen, {0.13f, 0.13f, 0.16f, 1.0f}, 0.0f);
        else if (lock)
            draw_lock_shades(paint, screen, dim);
        else if (dim > 0.0)
            paint.fill(screen, {0.0f, 0.0f, 0.0f, static_cast<float>(dim)}, 0.0f);
        if (lock)
            draw_padlock(paint, screen.x + screen.w / 2.0, screen.y + screen.h * 0.04,
                         std::max(f * 0.8, screen.h * 0.03), {1.0f, 1.0f, 1.0f, 0.9f});
        if (s.screens) {
            float tw = 0.0f, th = 0.0f;
            paint.measure(name, text_size, VISE_TEXT_WEIGHT_REGULAR, tw, th);
            paint.text(body.x + (body.w - tw) / 2.0, body.y + body.h + (caption_h - th) / 2.0, name, text_size,
                       VISE_TEXT_WEIGHT_REGULAR, {1.0f, 1.0f, 1.0f, 0.65f});
        }
        L.dims[which] = draw_dim_bar(paint, body.x, body.y + body.h + caption_h, body.w, bar_h, dim, f, text_size,
                                     s.dim_hot == which, L.dim_hits[which]);
    };
    phone(L.phone, L.screen, L.shown, target == kLockScreen, kTargetLabels[target == kLockScreen]);
    if (both)
        phone(L.phone2, L.screen2, L.shown2, true, kTargetLabels[kLockScreen]);

    // The keys.
    const double keys_top = row_top + row_h + keys_gap;
    for (std::size_t i = 0; i < s.keys.size(); ++i) {
        const KeyHint& e = s.keys[i];
        const float a = e.active ? 1.0f : 0.38f;
        double cx = left + entry_x[i];
        const double cy = keys_top + entry_y[i];
        for (const auto& k : e.keys) {
            float tw = 0.0f, th = 0.0f;
            paint.measure(k, f, VISE_TEXT_WEIGHT_BOLD, tw, th);
            const double cw = cap_width(k, e.pad, tw, cap_h, cap_pad);
            draw_cap(paint, k, e.pad, cx, cy, cw, cap_h, f, a, tw, th, e.room_x, e.room_y);
            cx += cw + cap_gap;
        }
        float tw = 0.0f, th = 0.0f;
        paint.measure(e.label, f, VISE_TEXT_WEIGHT_REGULAR, tw, th);
        const double lx0 = e.keys.empty() ? cx : cx - cap_gap + label_gap;
        paint.text(lx0, cy + (cap_h - th) / 2.0, e.label, f, VISE_TEXT_WEIGHT_REGULAR, {1.0f, 1.0f, 1.0f, 0.9f * a});
    }
    return L;
}

// The window's key list for these keys and part. `mouse`: the mouse works in
// the window too (the game's input is held while it is open); `pad`: a
// controller was used last, so its buttons instead. The keys move in one
// entry (the arrow keys drawn as on a keyboard when they are the four), with
// the mouse beside them when it works. The zoom: its keys if any are named
// (none by default), then the wheel when the mouse works; with neither, Num -
// and Num +, which always zoom.
std::vector<KeyHint> editor_hints(const Keys& keys_now, uint32_t width, uint32_t height, double aspect,
                                  const PartState& part, bool mouse = false, bool pad = false)
{
    const auto& k = keys_now.labels;
    const auto pair = [](const std::string& a, const std::string& b) {
        std::vector<std::string> keys;
        if (!a.empty())
            keys.push_back(a);
        if (!b.empty())
            keys.push_back(b);
        return keys;
    };
    bool room_x = true, room_y = true;
    if (width && height) {
        const Box p = crop_part(width, height, aspect, part.zoom, part.x, part.y);
        room_x = width - p.w >= 1.0;
        room_y = height - p.h >= 1.0;
    }
    char zoom[48];
    std::snprintf(zoom, sizeof zoom, "Zoom %.1fx", part.zoom);
    std::vector<KeyHint> hints;
    const auto add = [&](std::vector<std::string> keys, std::string label, bool active) {
        if (!keys.empty())
            hints.push_back({std::move(keys), std::move(label), active});
    };
    if (pad) {
        hints.push_back({{"RS", "D-pad"}, "Move", room_x || room_y, true});
        hints.push_back({{"LB", "RB"}, zoom, true, true});
        hints.push_back({{"LT", "RT"}, "Darkness", true, true});   // 1.8.0: the bars
        hints.push_back({{"X"}, "Fit", true, true});
        hints.push_back({{"A"}, "Set as wallpaper", true, true});
        hints.push_back({{"B"}, "Cancel", true, true});
        return hints;
    }
    KeyHint move;
    const uint32_t* const vk = keys_now.editor;
    if (vk[kLeft] == VK_LEFT && vk[kRight] == VK_RIGHT && vk[kUp] == VK_UP && vk[kDown] == VK_DOWN) {
        move.keys = {kArrowKeys};
    } else {
        for (const int d : {kLeft, kRight, kUp, kDown}) {
            if (!k[d].empty())
                move.keys.push_back(k[d]);
        }
    }
    if (mouse)
        move.keys.push_back(kMouseDrag);
    move.label = "Move";
    move.active = room_x || room_y;
    move.room_x = room_x;
    move.room_y = room_y;
    if (!move.keys.empty())
        hints.push_back(std::move(move));
    std::vector<std::string> zoom_keys = pair(k[kZoomOut], k[kZoomIn]);
    if (mouse)
        zoom_keys.push_back(kMouseWheel);
    else if (zoom_keys.empty())
        zoom_keys = {"Num -", "Num +"};
    add(std::move(zoom_keys), zoom, true);
    add(pair(k[kFit], {}), "Fit", true);
    add(pair(k[kSet], {}), "Set as wallpaper", true);
    add(pair("Esc", k[kCancel]), "Cancel", true);
    return hints;
}

// ---------------------------------------------------- the window's mouse ----

bool contains(const Box& b, double x, double y)
{
    return b.w > 0.0 && b.h > 0.0 && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

// The picture's pixel under the point x, y of the window drawn as `L`: on the
// photo, or on a phone's screen (which shows the part, or with both screens
// the lock screen's middle of it). False: none.
bool photo_point(const EditorLayout& L, double width, double height, double aspect, const PartState& s, double x,
                 double y, double& px, double& py)
{
    if (!(width >= 1.0 && height >= 1.0))
        return false;
    if (contains(L.photo, x, y)) {
        px = (x - L.photo.x) * width / L.photo.w;
        py = (y - L.photo.y) * height / L.photo.h;
        return true;
    }
    if (contains(L.screen, x, y)) {
        const Box part = crop_part(width, height, aspect, s.zoom, s.x, s.y);
        px = part.x + (x - L.screen.x) * part.w / L.screen.w;
        py = part.y + (y - L.screen.y) * part.h / L.screen.h;
        return true;
    }
    if (contains(L.screen2, x, y)) {
        // Both screens: the lock screen's phone shows the middle of the part.
        const PartState lock = lock_part_from_home(width, height, aspect, s);
        const Box part = crop_part(width, height, kLockAspect, lock.zoom, lock.x, lock.y);
        px = part.x + (x - L.screen2.x) * part.w / L.screen2.w;
        py = part.y + (y - L.screen2.y) * part.h / L.screen2.h;
        return true;
    }
    return false;
}

// The darkness at x on the bar of `screen` (kHomeScreen, kLockScreen) in the
// window drawn as `L` (1.8.0): 0 at its track's left end, kMaxDim at its
// right, to the whole percent. False: that bar isn't shown.
bool dim_at(const EditorLayout& L, int screen, double x, double& dim)
{
    const Box& t = L.dims[screen];
    if (!(t.w > 0.0))
        return false;
    dim = std::round(std::clamp((x - t.x) / t.w, 0.0, 1.0) * kMaxDim * 100.0) / 100.0;
    return true;
}

// The darkness bar a press at x, y takes in the window drawn as `L` (1.8.0):
// its screen, or -1.
int dim_bar_at(const EditorLayout& L, double x, double y)
{
    for (const int s : {kHomeScreen, kLockScreen}) {
        if (L.dims[s].w > 0.0 && contains(L.dim_hits[s], x, y))
            return s;
    }
    return -1;
}

// One notch of the mouse wheel on a darkness bar (`notches`: up more, down
// less), to the whole percent.
double dim_by_wheel(double dim, double notches)
{
    return std::clamp(std::round((dim + notches * kWheelDim) * 100.0) / 100.0, 0.0, kMaxDim);
}

// Moves the part as a drag of dx, dy (the overlay's pixels) in the window
// drawn as `L`: on the photo the outline goes with the cursor; on the phone
// the picture does, so the part goes the other way.
void drag_part(const EditorLayout& L, double width, double height, double aspect, PartState& s, bool on_phone,
               double dx, double dy)
{
    const Box part = crop_part(width, height, aspect, s.zoom, s.x, s.y);
    if (part.w <= 0.0 || part.h <= 0.0)
        return;
    double px = 0.0, py = 0.0;   // in the picture's pixels
    if (on_phone) {
        if (L.screen.w <= 0.0 || L.screen.h <= 0.0)
            return;
        px = -dx * part.w / L.screen.w;
        py = -dy * part.h / L.screen.h;
    } else {
        if (L.photo.w <= 0.0 || L.photo.h <= 0.0)
            return;
        px = dx * width / L.photo.w;
        py = dy * height / L.photo.h;
    }
    move_part(width, height, aspect, s, px / part.w, py / part.h);
}

// ------------------------------------------- holding the game's input ----
// (1.6.0) VODKA reads the keyboard and the mouse for the game only while the
// game's window is the one in front: each read asks GetForegroundWindow,
// which vodka.exe calls through its import table (VODKA's larp-hle,
// gameinput/mnk.rs and gameinput.rs; mouselook.rs holds the cursor only
// then). While the wallpaper window is open the plugin points that entry at
// held_foreground, which then answers "no window", as when the player has
// switched to another one: VODKA lets go of the mouse (the cursor shows) and
// gives the game no keys, mouse buttons or wheel. The controller is held the
// same way, through XInputGetState (see "the controller" below). The
// plugin's own calls, and VISE's, go through their own import tables and
// still see the game in front. The answer is the real one again by itself
// unless the overlay keeps asking for the hold (hold_input, each frame the
// window is drawn), so a window that stops being drawn holds nothing.
// Nothing is changed on disk, and the entry is put back at shutdown.

using ForegroundFn = HWND(WINAPI*)();
std::atomic<ForegroundFn> g_foreground{nullptr};        // what the entry held before
std::atomic<ForegroundFn> g_user32_foreground{nullptr}; // user32's own
std::atomic<uint64_t> g_hold_until{0};                  // GetTickCount64: held until then (0: not held)
std::vector<std::pair<void**, void*>> g_hold_slots;     // the entries pointed here, and what they held

HWND WINAPI held_foreground()
{
    const uint64_t until = g_hold_until.load(std::memory_order_relaxed);
    if (until && GetTickCount64() < until)
        return nullptr;
    ForegroundFn real = g_foreground.load(std::memory_order_relaxed);
    if (!real || real == &held_foreground)
        real = g_user32_foreground.load(std::memory_order_relaxed);
    return real && real != &held_foreground ? real() : nullptr;
}

// Holds the game's input for `ms` milliseconds from now.
void hold_input(uint64_t ms)
{
    g_hold_until.store(GetTickCount64() + ms, std::memory_order_relaxed);
}

void let_go()
{
    g_hold_until.store(0, std::memory_order_relaxed);
}

// The import table entries through which `module` calls `name` of `dll`: by
// that name, or any entry holding `now` (its address).
std::vector<void**> import_slots(HMODULE module, const char* dll, const char* name, const void* now)
{
    std::vector<void**> slots;
    auto* const base = reinterpret_cast<uint8_t*>(module);
    if (!base)
        return slots;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return slots;
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR_MAGIC)
        return slots;
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress || dir.Size < sizeof(IMAGE_IMPORT_DESCRIPTOR))
        return slots;
    for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
        const bool from_dll = _stricmp(reinterpret_cast<const char*>(base + d->Name), dll) == 0;
        auto* const iat = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk);
        const auto* const names =
            d->OriginalFirstThunk ? reinterpret_cast<const IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk) : nullptr;
        for (std::size_t i = 0; iat[i].u1.Function; ++i) {
            bool match = now && reinterpret_cast<const void*>(iat[i].u1.Function) == now;
            if (!match && from_dll && names && names[i].u1.AddressOfData &&
                !IMAGE_SNAP_BY_ORDINAL(names[i].u1.Ordinal)) {
                const auto* by_name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names[i].u1.AddressOfData);
                match = std::strcmp(reinterpret_cast<const char*>(by_name->Name), name) == 0;
            }
            if (match)
                slots.push_back(reinterpret_cast<void**>(&iat[i].u1.Function));
        }
    }
    return slots;
}

bool set_slot(void** slot, void* value)
{
    DWORD old = 0;
    if (!VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old))
        return false;
    InterlockedExchangePointer(slot, value);
    DWORD ignored = 0;
    VirtualProtect(slot, sizeof(void*), old, &ignored);
    return true;
}

// Puts back what the entries pointed here held (those still pointed here).
void unhold_foreground()
{
    let_go();
    for (const auto& [slot, was] : g_hold_slots) {
        if (*slot == reinterpret_cast<void*>(&held_foreground))
            set_slot(slot, was);
    }
    g_hold_slots.clear();
}

// Points `module`'s GetForegroundWindow at held_foreground: empty when done
// (or done already), else why not.
std::string hold_foreground(HMODULE module)
{
    if (!g_hold_slots.empty())
        return {};
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    const auto real = user32 ? reinterpret_cast<ForegroundFn>(GetProcAddress(user32, "GetForegroundWindow")) : nullptr;
    g_user32_foreground.store(real);
    const auto slots = import_slots(module, "user32.dll", "GetForegroundWindow", reinterpret_cast<const void*>(real));
    if (slots.empty())
        return "it does not call GetForegroundWindow through its import table";
    for (void** slot : slots) {
        void* const was = *slot;
        if (was == reinterpret_cast<void*>(&held_foreground))
            continue;
        if (!g_foreground.load())
            g_foreground.store(reinterpret_cast<ForegroundFn>(was));
        if (!set_slot(slot, reinterpret_cast<void*>(&held_foreground))) {
            const DWORD error = GetLastError();
            unhold_foreground();
            return "its import table could not be written (error " + std::to_string(error) + ")";
        }
        g_hold_slots.emplace_back(slot, was);
    }
    return {};
}

// ------------------------------------------- the key that opens the window ----
// (2.1.1) P opens the window, and another mod can have P for something else:
// RefinedVI, which gives each of the game's actions a key of its own, opens the
// pause menu with it, and both came at once. The game's keyboard is what VODKA
// reads with GetAsyncKeyState, which vodka.exe calls through its import table,
// and RefinedVI asks through the same entry. So while the card offers the
// window the plugin answers there that its key is not down; taken while down,
// it stays taken until it is let go. All other keys, and the plugin's own calls
// and VISE's (import tables of their own), are answered as they are. Nothing is
// changed on disk, and the entry is put back at shutdown.

using KeyStateFn = SHORT(WINAPI*)(int);
std::atomic<KeyStateFn> g_key_state{nullptr};          // what the entry held before
std::atomic<KeyStateFn> g_user32_key_state{nullptr};   // user32's own
std::vector<std::pair<void**, void*>> g_key_slots;     // the entries pointed here, and what they held
std::atomic<uint32_t> g_take_key{0};                   // the key kept from the game
std::atomic<uint64_t> g_take_key_until{0};             // GetTickCount64: kept until then
std::atomic<bool> g_take_key_held[2];                  // taken while down, not let go since (the key; its number pad twin)

SHORT WINAPI held_key_state(int vk)
{
    KeyStateFn real = g_key_state.load(std::memory_order_relaxed);
    if (!real || real == &held_key_state)
        real = g_user32_key_state.load(std::memory_order_relaxed);
    const SHORT state = real && real != &held_key_state ? real(vk) : SHORT{0};
    const uint32_t key = g_take_key.load(std::memory_order_relaxed);
    if (!key || vk <= 0 || !is_key(static_cast<uint32_t>(vk), key))
        return state;
    auto& held = g_take_key_held[static_cast<uint32_t>(vk) == key ? 0 : 1];
    if (GetTickCount64() >= g_take_key_until.load(std::memory_order_relaxed) && !held.load(std::memory_order_relaxed))
        return state;
    held.store(state < 0, std::memory_order_relaxed);
    return 0;
}

// Keeps key `vk` from the game for `ms` milliseconds from now.
void take_key(uint32_t vk, uint64_t ms)
{
    if (g_take_key.exchange(vk, std::memory_order_relaxed) != vk) {
        for (auto& held : g_take_key_held)
            held.store(false, std::memory_order_relaxed);
    }
    g_take_key_until.store(GetTickCount64() + ms, std::memory_order_relaxed);
}

// Puts back what the entries pointed here held (those still pointed here).
void unhold_key()
{
    g_take_key.store(0);
    g_take_key_until.store(0);
    for (const auto& [slot, was] : g_key_slots) {
        if (*slot == reinterpret_cast<void*>(&held_key_state))
            set_slot(slot, was);
    }
    g_key_slots.clear();
}

// Points `module`'s GetAsyncKeyState at held_key_state: empty when done (or
// done already), else why not.
std::string hold_key(HMODULE module)
{
    if (!g_key_slots.empty())
        return {};
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    const auto real = user32 ? reinterpret_cast<KeyStateFn>(GetProcAddress(user32, "GetAsyncKeyState")) : nullptr;
    g_user32_key_state.store(real);
    const auto slots = import_slots(module, "user32.dll", "GetAsyncKeyState", reinterpret_cast<const void*>(real));
    if (slots.empty())
        return "it does not call GetAsyncKeyState through its import table";
    for (void** slot : slots) {
        void* const was = *slot;
        if (was == reinterpret_cast<void*>(&held_key_state))
            continue;
        if (!g_key_state.load())
            g_key_state.store(reinterpret_cast<KeyStateFn>(was));
        if (!set_slot(slot, reinterpret_cast<void*>(&held_key_state))) {
            const DWORD error = GetLastError();
            unhold_key();
            return "its import table could not be written (error " + std::to_string(error) + ")";
        }
        g_key_slots.emplace_back(slot, was);
    }
    return {};
}

// (2.1.1) Whether a cursor that may move in `clip` is pinned to a spot.
bool is_pin(const RECT& clip)
{
    return clip.right - clip.left <= 4 || clip.bottom - clip.top <= 4;
}

// (2.1.1) Lets the cursor move while the window is open. VODKA lets go of it
// by itself (see held_foreground); a mod with a mouse look of its own (RefinedVI)
// leaves it pinned to the middle of the picture, and pins it again once the
// window has closed. True: it was pinned.
bool free_cursor()
{
    RECT clip{};
    return GetClipCursor(&clip) && is_pin(clip) && ClipCursor(nullptr);
}

// The wheel in the window: it comes to VODKA's window as messages, and VISE
// gives plugins no mouse. A hook on the messages that window's thread takes
// (WH_GETMESSAGE) counts the turns while the window wants them. (2.1.1) It
// keeps those from the game's window: VODKA takes no wheel while the window is
// open, but a mod listening there does (RefinedVI: the next weapon).
std::atomic<bool> g_wheel_wanted{false};
std::atomic<int> g_wheel{0};
HHOOK g_wheel_hook = nullptr;
DWORD g_wheel_thread = 0;

LRESULT CALLBACK wheel_hook(int code, WPARAM wparam, LPARAM lparam)
{
    if (code == HC_ACTION && wparam == PM_REMOVE && g_wheel_wanted.load(std::memory_order_relaxed)) {
        auto* msg = reinterpret_cast<MSG*>(lparam);
        if (msg && msg->message == WM_MOUSEWHEEL) {
            g_wheel.fetch_add(GET_WHEEL_DELTA_WPARAM(msg->wParam), std::memory_order_relaxed);
            msg->message = WM_NULL;
        }
    }
    return CallNextHookEx(nullptr, code, wparam, lparam);
}

// Counts the wheel's turns in the messages `thread` takes; false: the hook
// could not be set.
bool follow_wheel(DWORD thread)
{
    if (!thread)
        return false;
    if (g_wheel_hook && g_wheel_thread == thread)
        return true;
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&wheel_hook), &self);
    HHOOK const hook = SetWindowsHookExW(WH_GETMESSAGE, &wheel_hook, self, thread);
    if (!hook)
        return false;
    if (g_wheel_hook)
        UnhookWindowsHookEx(g_wheel_hook);
    g_wheel_hook = hook;
    g_wheel_thread = thread;
    return true;
}

void stop_wheel()
{
    g_wheel_wanted.store(false);
    if (g_wheel_hook)
        UnhookWindowsHookEx(g_wheel_hook);
    g_wheel_hook = nullptr;
    g_wheel_thread = 0;
}

// --------------------------------------------- while the game is paused ----
// (2.1.1) In the game's pause menu VISE's tick stands still, and the tick is
// what closes the window: one that stayed open there (another mod opened the
// pause menu with the key that opens the window) took every key and could not
// be closed. VISE's overlay goes on being drawn, so its frames tell: with no
// tick for a while nothing of the plugin is drawn and nothing is held, and the
// window closes as soon as the game goes on. Keys pressed in between are the
// pause menu's.

std::atomic<uint64_t> g_tick_at{0};       // GetTickCount64 at the last tick (0: none yet)
std::atomic<uint32_t> g_tick_frames{0};   // the overlay's frames since

void tick_came()
{
    g_tick_at.store(GetTickCount64(), std::memory_order_relaxed);
    g_tick_frames.store(0, std::memory_order_relaxed);
}

bool game_paused()
{
    const uint64_t at = g_tick_at.load(std::memory_order_relaxed);
    return at && g_tick_frames.load(std::memory_order_relaxed) >= kPausedFrames &&
           GetTickCount64() - at >= kPausedMs;
}

// ------------------------------------------------------- the controller ----
// (1.6.0) VODKA reads a controller through XInputGetState, which vodka.exe
// calls through its import table (into VISE's stand-in xinput1_4.dll, and on
// to Windows'): its Host source asks about every slot with a controller at
// each poll and takes the whole state (larp-hle gameinput.rs; a slot without
// one only once a second, on a thread of its own, as asking about it is
// slow). The plugin points that entry at held_xinput, which asks what the
// entry held before and, while the game's input is held (the wallpaper
// window open), answers with nothing down; while the card offers the window,
// without the right stick's click (g_take_buttons). The packet number goes up
// at each change of what is kept, so a reader that skips an unchanged packet
// sees it. VODKA's answers also tell the plugin which slots have a
// controller and whether one was used last (g_pad_mode); the plugin reads
// the controller itself through what the entry held (VISE's stand-in: VISE's
// menu keeps its buttons from it too). Nothing is changed on disk, and the
// entry is put back at shutdown. An Xbox controller (any XInput one) comes
// this way. A DualShock 4 or DualSense VODKA reads itself over HID
// (playstation.rs): such a pad goes on reaching the game while the window is
// open, and does not work the window.
// With SDL3.dll beside vodka.exe (newer launchers install it), VODKA reads
// every controller through SDL (gameinput.rs host(), sdl.rs) and never asks
// the entry: the plugin can't keep a controller from the game then, so the
// window and the card take none (pad_live). VISE's menu opens with LB + D-pad
// Right (and its own pair, RB + D-pad Left by default) and reads the
// controller past the stand-in; while it is open the stand-in keeps the
// D-pad, A, B and X from everyone but it (vise_xinput_get_suppress_mask), so
// the window leaves the controller alone until it closes, and takes what is
// still down then as held from before (the B or A that closed it). A ViceHook
// mod's blockGameInput keeps buttons through the stand-in's other mask, which
// has no getter: B closing such a mod's menu over the window would close the
// window too (no mod of the user's does that, 2026-12-19).

using XInputFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
std::atomic<XInputFn> g_xinput{nullptr};               // what the entry held before
std::vector<std::pair<void**, void*>> g_pad_slots;     // the entries pointed here, and what they held
std::atomic<uint64_t> g_take_until{0};                 // GetTickCount64: buttons kept from the game until then
std::atomic<WORD> g_take_buttons{0};                   // which
std::atomic<bool> g_pad_seen[XUSER_MAX_COUNT];         // the slot had a controller at VODKA's last ask
std::atomic<uint32_t> g_pad_was[XUSER_MAX_COUNT];      // what it showed used then (pad_bits)
std::atomic<WORD> g_take_held[XUSER_MAX_COUNT];        // taken buttons not let go since (still kept)
std::atomic<uint64_t> g_pad_asked{0};                  // GetTickCount64 at VODKA's last ask (0: none yet)
using MaskFn = uint32_t(__cdecl*)();
std::atomic<MaskFn> g_pad_mask{nullptr};               // VISE's stand-in: the buttons its menu keeps
std::atomic<bool> g_pad_ok{false};                     // the entry points at held_xinput
std::atomic<int> g_pad_mode{0};                        // 1: a controller was used last; 0: the keyboard or mouse
std::atomic<uint32_t> g_pad_kept{0};                   // what the last answer kept from the game
std::atomic<uint32_t> g_pad_epoch{0};                  // added to the packet number
constexpr uint32_t kKeepAll = 0x10000;

// What of a controller's state shows it used: its buttons down, and a bit
// each (16 up) for a stick or trigger pushed well past rest.
uint32_t pad_bits(const XINPUT_GAMEPAD& g)
{
    const auto past = [](SHORT x, SHORT y) { return std::hypot(double(x), double(y)) > kStickUsed; };
    return g.wButtons | (past(g.sThumbLX, g.sThumbLY) ? 1u << 16 : 0u) |
           (past(g.sThumbRX, g.sThumbRY) ? 1u << 17 : 0u) | (g.bLeftTrigger > kTriggerUsed ? 1u << 18 : 0u) |
           (g.bRightTrigger > kTriggerUsed ? 1u << 19 : 0u);
}

// Whether a controller was used since VODKA's last ask: a button gone down,
// or a stick or trigger gone past rest. One that rests pushed (a pedal, a
// throttle) counts once, not at every ask.
bool pad_used(uint32_t now, uint32_t was)
{
    return (now & ~was) != 0;
}

DWORD WINAPI held_xinput(DWORD index, XINPUT_STATE* state)
{
    const XInputFn real = g_xinput.load(std::memory_order_relaxed);
    if (!real || real == &held_xinput)
        return ERROR_DEVICE_NOT_CONNECTED;
    const DWORD result = real(index, state);
    const bool ok = result == ERROR_SUCCESS && state;
    const uint64_t now = GetTickCount64();
    g_pad_asked.store(now, std::memory_order_relaxed);
    WORD latched = 0;
    const WORD take = now < g_take_until.load(std::memory_order_relaxed) ? g_take_buttons.load(std::memory_order_relaxed)
                                                                        : WORD{0};
    if (index < XUSER_MAX_COUNT) {
        g_pad_seen[index].store(ok, std::memory_order_relaxed);
        if (ok) {
            const uint32_t bits = pad_bits(state->Gamepad);
            if (pad_used(bits, g_pad_was[index].exchange(bits, std::memory_order_relaxed)))
                g_pad_mode.store(1, std::memory_order_relaxed);
            // A button taken while down stays taken until let go, also once
            // the card that took it is gone.
            const WORD down = state->Gamepad.wButtons;
            latched = static_cast<WORD>((g_take_held[index].load(std::memory_order_relaxed) | (take & down)) & down);
            g_take_held[index].store(latched, std::memory_order_relaxed);
        }
    }
    if (!ok)
        return result;
    const uint64_t held = g_hold_until.load(std::memory_order_relaxed);
    uint32_t kept = 0;
    if (held && now < held)
        kept = kKeepAll;
    else
        kept = static_cast<WORD>(take | latched);
    if (kept == kKeepAll)
        state->Gamepad = XINPUT_GAMEPAD{};
    else if (kept)
        state->Gamepad.wButtons = static_cast<WORD>(state->Gamepad.wButtons & ~kept);
    if (g_pad_kept.exchange(kept, std::memory_order_relaxed) != kept)
        g_pad_epoch.fetch_add(1, std::memory_order_relaxed);
    state->dwPacketNumber += g_pad_epoch.load(std::memory_order_relaxed);
    return result;
}

// Keeps `buttons` from the game for `ms` milliseconds from now.
void take_buttons(WORD buttons, uint64_t ms)
{
    g_take_buttons.store(buttons, std::memory_order_relaxed);
    g_take_until.store(GetTickCount64() + ms, std::memory_order_relaxed);
}

// Puts back what the entries pointed here held (those still pointed here).
void unhold_pad()
{
    g_pad_ok.store(false);
    g_take_until.store(0);
    g_pad_mask.store(nullptr);
    for (const auto& [slot, was] : g_pad_slots) {
        if (*slot == reinterpret_cast<void*>(&held_xinput))
            set_slot(slot, was);
    }
    g_pad_slots.clear();
}

// Points `module`'s XInputGetState (xinput1_4.dll) at held_xinput: empty when
// done (or done already), else why not.
std::string hold_pad(HMODULE module)
{
    if (!g_pad_slots.empty())
        return {};
    HMODULE xinput = GetModuleHandleW(L"xinput1_4.dll");
    const auto now = xinput ? reinterpret_cast<XInputFn>(GetProcAddress(xinput, "XInputGetState")) : nullptr;
    const auto slots = import_slots(module, "xinput1_4.dll", "XInputGetState", reinterpret_cast<const void*>(now));
    if (slots.empty())
        return "it does not call XInputGetState (xinput1_4.dll) through its import table";
    for (void** slot : slots) {
        void* const was = *slot;
        if (was == reinterpret_cast<void*>(&held_xinput))
            continue;
        if (!g_xinput.load())
            g_xinput.store(reinterpret_cast<XInputFn>(was));
        if (!set_slot(slot, reinterpret_cast<void*>(&held_xinput))) {
            const DWORD error = GetLastError();
            unhold_pad();
            return "its import table could not be written (error " + std::to_string(error) + ")";
        }
        g_pad_slots.emplace_back(slot, was);
    }
    // VISE's stand-in tells which buttons its menu keeps (none: closed).
    g_pad_mask.store(xinput ? reinterpret_cast<MaskFn>(GetProcAddress(xinput, "vise_xinput_get_suppress_mask"))
                            : nullptr);
    g_pad_ok.store(!g_pad_slots.empty());
    return {};
}

// Whether VODKA reads its controllers through the entry pointed here (asked
// lately): only then is a controller kept from the game while the window is
// open, so only then do the window and the card take one.
bool pad_live()
{
    if (!g_pad_ok.load(std::memory_order_relaxed))
        return false;
    const uint64_t asked = g_pad_asked.load(std::memory_order_relaxed);
    return asked && GetTickCount64() - asked < kPadAskedMs;
}

// Whether VISE's menu has the controller now (its buttons kept from all else).
bool pad_taken_by_vise()
{
    const MaskFn mask = g_pad_mask.load(std::memory_order_relaxed);
    return mask && (mask() & 0xFFFFu) != 0;
}

// The controllers, as the window reads them (all of them as one).
struct PadRead {
    bool any = false;            // a controller is there
    WORD buttons = 0;
    double x = 0.0, y = 0.0;     // the right stick past its dead zone, -1..1 (y: up)
    double lt = 0.0, rt = 0.0;   // the triggers past their dead zone, 0..1 (1.8.0: the darkness)
    bool held = false;           // one of the window's buttons down, or the right stick pushed
};

// A trigger past XInput's dead zone, scaled to 0..1 from there.
double trigger_past(BYTE value)
{
    return value <= XINPUT_GAMEPAD_TRIGGER_THRESHOLD
               ? 0.0
               : (value - XINPUT_GAMEPAD_TRIGGER_THRESHOLD) / (255.0 - XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
}

// A stick past `dead`, scaled to 0..1 from there (round: a diagonal is no
// faster).
void stick_past(SHORT sx, SHORT sy, int dead, double& x, double& y)
{
    const double fx = sx, fy = sy, m = std::hypot(fx, fy);
    x = y = 0.0;
    if (m <= dead)
        return;
    const double out = (std::min(m, 32767.0) - dead) / (32767.0 - dead);
    x = fx / m * out;
    y = fy / m * out;
}

// What the controllers have down now (the slots VODKA found one in).
PadRead read_pads()
{
    PadRead pad;
    const XInputFn real = g_xinput.load(std::memory_order_relaxed);
    if (!g_pad_ok.load(std::memory_order_relaxed) || !real || real == &held_xinput)
        return pad;
    for (DWORD i = 0; i < XUSER_MAX_COUNT; ++i) {
        if (!g_pad_seen[i].load(std::memory_order_relaxed))
            continue;
        XINPUT_STATE state{};
        if (real(i, &state) != ERROR_SUCCESS)
            continue;
        const XINPUT_GAMEPAD& g = state.Gamepad;
        pad.any = true;
        pad.buttons = static_cast<WORD>(pad.buttons | g.wButtons);
        double x = 0.0, y = 0.0;
        stick_past(g.sThumbRX, g.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE, x, y);
        if (x * x + y * y > pad.x * pad.x + pad.y * pad.y) {
            pad.x = x;
            pad.y = y;
        }
        pad.lt = std::max(pad.lt, trigger_past(g.bLeftTrigger));
        pad.rt = std::max(pad.rt, trigger_past(g.bRightTrigger));
        // The left stick doesn't work the window, and the triggers (the
        // darkness) don't keep the game held once it closes: one resting a
        // little pushed (a pedal) must not hold the game at every close.
        if ((g.wButtons & kPadWindow) || x != 0.0 || y != 0.0)
            pad.held = true;
    }
    return pad;
}

// What the card and the window keep between frames of reading the controller.
struct PadFrames {
    WORD was = 0;               // the buttons at the last read
    bool blocked = false;       // VISE's menu had the controller then
    WORD ignore = 0;            // down from before: they move nothing until let go
    bool stick_ignore = false;  // the right stick pushed from before: it moves nothing until back
    bool stick_pushed = false;  // the right stick well pushed at the last read
    bool trigger_ignore[2] = {};   // LT, RT pressed from before: nothing until let go (1.8.0)
    bool trigger_pushed[2] = {};   // LT, RT well pressed at the last read
};

// One frame's read of the controllers (`pad`, from read_pads), for the card
// or the window: the buttons that went down since the last read (`pressed`),
// and what may move the part (returned). Unless `fresh` (read at the frame
// right before, and the window not just opened), what is down is taken as
// held from before: no press, and it moves nothing until let go (the right
// stick and the triggers: until back at rest), so a D-pad held to go through
// the photos, the B that closed VISE's menu, or a pedal resting pressed, does
// nothing in the window. While `blocked` (VISE's menu has the controller)
// nothing at all. `used`: a press, or the right stick or a trigger gone well
// past rest (the controller's buttons shown).
PadRead pad_frame(PadFrames& f, PadRead pad, bool fresh, bool blocked, WORD& pressed, bool& used)
{
    fresh = fresh && !f.blocked;
    const WORD was = fresh ? f.was : pad.buttons;
    pressed = blocked ? WORD{0} : static_cast<WORD>(pad.buttons & ~was);
    f.was = pad.buttons;
    f.blocked = blocked;
    const bool stick = pad.x != 0.0 || pad.y != 0.0;
    double* const triggers[2] = {&pad.lt, &pad.rt};
    if (!fresh) {
        f.ignore = pad.buttons;
        f.stick_ignore = stick;
        for (int i = 0; i < 2; ++i)
            f.trigger_ignore[i] = *triggers[i] > 0.0;
    }
    f.ignore = static_cast<WORD>(f.ignore & pad.buttons);
    if (!stick)
        f.stick_ignore = false;
    const bool pushed = std::hypot(pad.x, pad.y) > 0.4;
    used = !blocked && (pressed != 0 || (pushed && !f.stick_pushed && !f.stick_ignore));
    f.stick_pushed = pushed;
    for (int i = 0; i < 2; ++i) {
        if (!(*triggers[i] > 0.0))
            f.trigger_ignore[i] = false;
        const bool down = *triggers[i] > 0.4;
        used = used || (!blocked && down && !f.trigger_pushed[i] && !f.trigger_ignore[i]);
        f.trigger_pushed[i] = down;
    }
    if (blocked)
        return PadRead{};
    pad.buttons = static_cast<WORD>(pad.buttons & ~f.ignore);
    if (f.stick_ignore)
        pad.x = pad.y = 0.0;
    for (int i = 0; i < 2; ++i) {
        if (f.trigger_ignore[i])
            *triggers[i] = 0.0;
    }
    return pad;
}

// The keyboard or the mouse used: the window and the card show keys again.
void kbm_used()
{
    g_pad_mode.store(0, std::memory_order_relaxed);
}

} // namespace

// ------------------------------------------------------------- JSON ----
// (1.8.0) What the lock screen's script says: tolerant of spaces, no more.

// Where the value of "key" starts in a JSON object's text (npos: no such key).
std::size_t json_value_at(const std::string& json, const char* key)
{
    const auto space = [&](std::size_t i) {
        while (i < json.size() && (json[i] == ' ' || json[i] == '\t' || json[i] == '\r' || json[i] == '\n'))
            ++i;
        return i;
    };
    const std::string quoted = std::string("\"") + key + "\"";
    for (auto at = json.find(quoted); at != std::string::npos; at = json.find(quoted, at + 1)) {
        const std::size_t i = space(at + quoted.size());
        if (i < json.size() && json[i] == ':')
            return space(i + 1);
    }
    return std::string::npos;
}

std::optional<bool> json_bool(const std::string& json, const char* key)
{
    const auto at = json_value_at(json, key);
    if (at == std::string::npos)
        return std::nullopt;
    if (json.compare(at, 4, "true") == 0)
        return true;
    if (json.compare(at, 5, "false") == 0)
        return false;
    return std::nullopt;
}

std::optional<double> json_double(const std::string& json, const char* key)
{
    const auto at = json_value_at(json, key);
    if (at == std::string::npos || at >= json.size())
        return std::nullopt;
    const char* start = json.c_str() + at;
    char* end = nullptr;
    const double value = std::strtod(start, &end);
    if (end == start || !std::isfinite(value))
        return std::nullopt;
    return value;
}

// A string value without escapes (else none).
std::optional<std::string> json_string(const std::string& json, const char* key)
{
    const auto at = json_value_at(json, key);
    if (at == std::string::npos || at >= json.size() || json[at] != '"')
        return std::nullopt;
    const auto end = json.find('"', at + 1);
    if (end == std::string::npos)
        return std::nullopt;
    std::string text = json.substr(at + 1, end - at - 1);
    if (text.find('\\') != std::string::npos)
        return std::nullopt;
    return text;
}

#ifndef FRAMEDVI_TEST

namespace {

// ----------------------------------------------------- the Gallery app ----
// The photo open in the phone's Gallery app, for GTA VI Xbox 1.0.2.1 (the
// plugin checks the build and the code it calls, and leaves the Gallery
// alone on any other):
//  - the UI binding table (VISE's game_ui.cpp reads the same): groups of 16
//    entries, 0x190 bytes each, 16 control bytes (0x80: empty) and then the
//    entries {u32 name, u64 binding}; a binding has its object's handle at
//    +0x4C0 and its class at +0x4C8; a handle is resolved under the UI lock;
//  - the Gallery's object (UiGallery), its fields from +8: +0x08 its screen
//    (0x82E1A59B: one picture open), +0x40 the picture's place (from 1) and
//    the count, +0x48 a photo's hash (JOAAT "gallery_app_<uid>", the uid of
//    its files GA..._<uid>; 0 for the pictures the game comes with, whose
//    asset key is at +0x58, and for the Imported Photos album's (2.1.0), which
//    have VISE's picture key there).
// The pictures the game comes with are not offered: their textures are
// streamed, and VODKA keeps streamed textures on the graphics card only.

constexpr uint32_t kTitleStamp = 0x6AF783D4;          // the game's COFF time stamp
constexpr uint64_t kBindingTable = 0x9E24948;
constexpr uint64_t kResolve = 0x1540FD0;
constexpr uint64_t kLock = 0x4B40;
constexpr uint64_t kUnlock = 0x4D9DAB0;
constexpr uint64_t kLockObject = 0xAAD44E0;
constexpr uint32_t kGalleryName = 0x6E47F8C0;          // JOAAT "UiGallery"
constexpr uint32_t kGalleryClass = 0xC3DE74CA;
constexpr uint32_t kGalleryOnePicture = 0x82E1A59B;    // its screen with one picture open

struct CodeCheck {
    uint64_t rva;
    uint8_t bytes[8];
    const char* what;
};

const CodeCheck kCodeChecks[] = {
    {kResolve, {0x56, 0x48, 0x83, 0xEC, 0x30, 0x85, 0xC9, 0x0F}, "the game's handle resolver"},
    {kLock, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53}, "the game's UI lock"},
    {kUnlock, {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A}, "the game's UI unlock"},
};

using game::plausible;
using game::rd;

bool call_lock(uint64_t base, bool take)
{
    using Fn = void(__fastcall*)(void*);
    const auto fn = reinterpret_cast<Fn>(static_cast<uintptr_t>(base + (take ? kLock : kUnlock)));
    __try {
        fn(reinterpret_cast<void*>(static_cast<uintptr_t>(base + kLockObject)));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool call_resolve(uint64_t base, uint32_t handle, uint64_t& object)
{
    using Fn = void*(__fastcall*)(uint32_t);
    const auto fn = reinterpret_cast<Fn>(static_cast<uintptr_t>(base + kResolve));
    __try {
        object = reinterpret_cast<uint64_t>(fn(handle));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Empty: the game is the build this plugin knows, with the code it calls.
std::string check_image(uint64_t base, uint32_t stamp)
{
    if (stamp != kTitleStamp) {
        char text[96];
        std::snprintf(text, sizeof text, "the game is not the build this plugin knows (time stamp 0x%08X)",
                      static_cast<unsigned>(stamp));
        return text;
    }
    for (const auto& c : kCodeChecks) {
        uint8_t bytes[8] = {};
        if (!rd(base + c.rva, bytes, sizeof bytes) || std::memcmp(bytes, c.bytes, sizeof bytes) != 0)
            return std::string(c.what) + " is not the code this plugin knows";
    }
    return {};
}

uint32_t joaat(const std::string& text)
{
    uint32_t h = 0;
    for (const unsigned char c : text) {
        h += (c >= 'A' && c <= 'Z') ? c + 32u : c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

struct GalleryView {
    bool open = false;      // the Gallery app is open
    uint64_t object = 0;    // the Gallery's UI object (2.1.0: the Imported Photos album is added through it)
    uint32_t screen = 0;
    uint32_t index = 0;     // the picture's place, from 1
    uint32_t count = 0;
    uint32_t hash = 0;      // a photo: JOAAT "gallery_app_<uid>"; 0: one of the game's pictures, or of ours
    uint64_t key = 0;       // such a picture's own key
    bool imported = false;  // ... which is one of the Imported Photos album's (2.1.0)
    bool picture() const { return open && screen == kGalleryOnePicture && (hash != 0 || imported); }
};

// Reads the Gallery app's object; false: a call into the game faulted.
bool read_gallery(uint64_t base, GalleryView& view)
{
    view = {};
    const uint64_t table = base + kBindingTable;
    uint32_t groups = 0;
    uint64_t storage = 0;
    if (!rd(table, groups) || !rd(table + 8, storage) || groups == 0 || groups > 65536 ||
        (groups & (groups - 1)) != 0 || !plausible(storage))
        return true;
    uint32_t handle = 0;
    bool found = false;
    for (uint32_t g = 0; g < groups && !found; ++g) {
        const uint64_t group = storage + 0x190ull * g;
        uint8_t control[16];
        if (!rd(group, control, sizeof control))
            return true;
        for (uint32_t s = 0; s < 16; ++s) {
            if (control[s] & 0x80)
                continue;
            const uint64_t entry = group + 0x10 + 0x18ull * s;
            uint32_t name = 0, klass = 0;
            uint64_t binding = 0;
            if (!rd(entry, name) || name != kGalleryName || !rd(entry + 8, binding) || !rd(binding + 0x4C8, klass) ||
                klass != kGalleryClass || !rd(binding + 0x4C0, handle) || (handle & 0x8000000Fu) != 0x80000002u)
                continue;
            found = true;
            break;
        }
    }
    if (!found)
        return true;
    if (!call_lock(base, true))
        return false;
    uint64_t object = 0;
    const bool resolved = call_resolve(base, handle, object);
    if (!call_lock(base, false) || !resolved)
        return false;
    if (!plausible(object))
        return true;
    const uint64_t f = object + 8;
    view.open = rd(f + 0x08, view.screen) && rd(f + 0x40, view.index) && rd(f + 0x44, view.count) &&
                rd(f + 0x48, view.hash) && rd(f + 0x58, view.key);
    if (!view.open)
        view = {};
    else
        view.object = object;
    return true;
}

// What the key card shows (drawn on VISE's overlay thread).
struct HudState {
    bool phone_open = false;
    bool picture = false;        // a photo is open in the Gallery, and a key or the controller opens the window
    std::string key = "P";       // the key that does ("": none)
    bool pad = false;            // the controller's right stick click does too
    std::string message;         // what P did, for a moment
    uint64_t message_until = 0;  // GetTickCount64
};

// VISE's UI drawing table for plugins (vise_core_get_ui_bridge; the same
// layout as vise_luau_ui_bridge_v1 and VISE's ViseUiDrawBridge). Its calls
// draw on VISE's overlay and belong on its thread, inside a HUD callback.
struct UiBridge {
    uint32_t size = sizeof(UiBridge);
    void* ctx = nullptr;
    int(VISE_CALL* begin_window)(void*, const char*, float, float, float, float, uint32_t) = nullptr;
    void(VISE_CALL* end_window)(void*) = nullptr;
    void(VISE_CALL* text)(void*, const char*) = nullptr;
    int(VISE_CALL* button)(void*, const char*) = nullptr;
    int(VISE_CALL* checkbox)(void*, const char*, int*) = nullptr;
    int(VISE_CALL* slider_float)(void*, const char*, float*, float, float) = nullptr;
    int(VISE_CALL* slider_int)(void*, const char*, int*, int, int) = nullptr;
    void(VISE_CALL* separator)(void*) = nullptr;
    void(VISE_CALL* same_line)(void*) = nullptr;
    void(VISE_CALL* push_style_color)(void*, uint32_t, float, float, float, float) = nullptr;
    void(VISE_CALL* pop_style_color)(void*, int) = nullptr;
    void(VISE_CALL* draw_rect)(void*, float, float, float, float, float, float, float, float, float) = nullptr;
    void(VISE_CALL* draw_text)(void*, float, float, const char*, float, float, float, float) = nullptr;
    void(VISE_CALL* draw_line)(void*, float, float, float, float, float, float, float, float, float) = nullptr;
    int(VISE_CALL* draw_image)(void*, const char*, float, float, float, float, float, float, float, float) = nullptr;
    uint32_t(VISE_CALL* load_font)(void*, const char*, float) = nullptr;
    int(VISE_CALL* push_font)(void*, uint32_t) = nullptr;
    void(VISE_CALL* pop_font)(void*) = nullptr;
    void(VISE_CALL* measure_text)(void*, const char*, uint32_t, float*, float*) = nullptr;
    void(VISE_CALL* draw_text_ex)(void*, float, float, const char*, float, float, float, float, uint32_t) = nullptr;
    uint32_t(VISE_CALL* create_canvas)(void*, uint32_t, uint32_t) = nullptr;
    int(VISE_CALL* update_canvas)(void*, uint32_t, const uint8_t*, std::size_t, uint32_t) = nullptr;
    int(VISE_CALL* draw_canvas)(void*, uint32_t, float, float, float, float, float, float, float, float) = nullptr;
    void(VISE_CALL* destroy_canvas)(void*, uint32_t) = nullptr;
    void(VISE_CALL* get_viewport_size)(void*, float*, float*) = nullptr;
    void(VISE_CALL* push_clip_rect)(void*, float, float, float, float) = nullptr;
    void(VISE_CALL* pop_clip_rect)(void*) = nullptr;
    void(VISE_CALL* draw_rect_outline)(void*, float, float, float, float, float, float, float, float, float,
                                       float) = nullptr;
};

using GetUiBridge = int(VISE_CALL*)(void* out_bridge, uint32_t bridge_size);

// The wallpaper window, shared by the tick (opens, closes, sets) and the
// overlay thread (draws it, moves the part with the keys held).
struct Editor {
    bool open = false;
    uint64_t serial = 0;              // its photo's preview job
    Picture photo;
    uint32_t hash = 0;                // the Gallery photo it was opened on (0: one of Imported Photos)
    uint64_t key = 0;                 // that one's key (2.1.0)
    std::string name;                 // the photo's, as the window says it
    uint32_t width = 0;               // the photo's size (0: not known yet)
    uint32_t height = 0;
    PartState part;                   // with the shape of `target` (target_aspect)
    int target = kHomeScreen;         // the screen it goes to (1.8.0; the home screen until the lock screen's script runs)
    double dim[2] = {0.0, kLockDim};  // the darkness its bars set (1.8.0): the home screen's, the lock screen's
    std::string note;                 // why there is no photo to show
    // The photo, small, for the overlay thread to hand to VISE once.
    std::vector<uint8_t> pixels;
    uint32_t pixels_w = 0;
    uint32_t pixels_h = 0;
    uint64_t pixels_serial = 0;
};

// The keys the window moves the part with, polled on the overlay thread.
enum HeldKey : int { kHeldLeft = 0, kHeldRight, kHeldUp, kHeldDown, kHeldOut, kHeldIn, kHeldKeys };

// The mouse dragging a darkness bar (1.8.0): this plus its screen
// (kHomeScreen, kLockScreen), as Plugin::drag.
constexpr int kDragDim = 3;

// --------------------------------------------- the phone's Settings app ----
// (1.5.1) The wallpaper chosen in the phone's Settings app is the phone's own.
// The phone script writes its key into the home object's wallpaper field each
// time the home screen builds (the phone opening, or coming back from an app)
// and tells the UI through the game's field-notify function (kNotifyRva).
// Once a wallpaper is set through VISE, VISE writes it back over the
// script's at once, for the rest of the run, so a choice made in the Settings
// app did not show while a photo was set; VISE has no call that stops it.
// The plugin hooks that function (VISE ABI 1.6, "hooks") and notes every field
// the game tells of, with the 8 bytes there and whether VISE (vise_core.dll)
// is the caller. The tick picks out the game's own writes to the wallpaper
// field of the home VISE logged last, checks the object's class, and follows
// the key:
//  - the first key seen in a run is the phone's own;
//  - another key later is a new choice in the Settings app: it becomes the
//    phone's own, and when something of ours was set in the run, VISE is given
//    that key (so VISE writes the game's choice from then on) and a photo set
//    makes way for it, in this run and the next;
//  - (1.5.2) the phone's own key again is the home building, or the
//    wallpaper the Settings app shows ticked chosen again. The game writes
//    the field only when a home builds (in the frame VISE logs it) and when a
//    wallpaper is chosen in the Settings app (traced: not when coming back
//    from an app, not while moving over the home's tiles). So it counts as a
//    choice, and a photo set makes way for it, when the Settings app is open
//    by VISE's phone state (watch_screen: the tile focused last is Settings,
//    no tile is focused now, no overlay is drawn, for kSettingsSettle
//    seconds at least: a page turned from the Settings tile leaves no tile
//    focused for a frame or two) and in the last kBuildQuiet seconds no home
//    was built and the home's grid was not filled again.
// The game tells of about 90 fields a second with the phone open, few
// otherwise; each note is a guarded 8-byte read and a few stores.

using NotifyFn = uint64_t(__fastcall*)(uint64_t, uint64_t, uint64_t, uint64_t);

// One field the game told of. `seq` is its place + 1 once written, 0 while
// it is being written (a sequence lock: the tick reads the rest between two
// equal reads of it).
struct Note {
    std::atomic<uint64_t> seq{0};
    std::atomic<uint64_t> field{0};
    std::atomic<uint64_t> value{0};
    std::atomic<uint32_t> from_vise{0};
};
constexpr uint64_t kNotes = 1024;
Note g_notes[kNotes];
std::atomic<uint64_t> g_note_head{0};   // places taken
NotifyFn g_notify = nullptr;            // the function as it was (VISE writes it)
uint64_t g_vise_lo = 0;                 // vise_core.dll's image
uint64_t g_vise_hi = 0;

// In place of the game's field-notify function, on whatever thread the game
// calls it from: notes the field, then runs the function as it was.
uint64_t __fastcall on_notify(uint64_t field, uint64_t b, uint64_t c, uint64_t d)
{
    uint64_t value = 0;
    if ((field & 7) == 0 && rd(field, value) && value != 0) {
        const uint64_t from = reinterpret_cast<uint64_t>(_ReturnAddress());
        const uint64_t at = g_note_head.fetch_add(1, std::memory_order_relaxed);
        Note& note = g_notes[at % kNotes];
        note.seq.store(0, std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);
        note.field.store(field, std::memory_order_relaxed);
        note.value.store(value, std::memory_order_relaxed);
        note.from_vise.store(from >= g_vise_lo && from < g_vise_hi ? 1u : 0u, std::memory_order_relaxed);
        note.seq.store(at + 1, std::memory_order_release);
    }
    return g_notify(field, b, c, d);
}

struct NoteCopy {
    uint64_t field = 0;
    uint64_t value = 0;
    bool from_vise = false;
};

// Note `at`: 1 copied, 0 written over by a later one, -1 not written yet.
int take_note(uint64_t at, NoteCopy& out)
{
    const Note& note = g_notes[at % kNotes];
    const uint64_t seq = note.seq.load(std::memory_order_acquire);
    if (seq > at + 1)
        return 0;
    if (seq != at + 1)
        return g_note_head.load(std::memory_order_acquire) > at + kNotes ? 0 : -1;
    out.field = note.field.load(std::memory_order_relaxed);
    out.value = note.value.load(std::memory_order_relaxed);
    out.from_vise = note.from_vise.load(std::memory_order_relaxed) != 0;
    std::atomic_thread_fence(std::memory_order_acquire);
    return note.seq.load(std::memory_order_relaxed) == at + 1 ? 1 : 0;
}

// The image of a module loaded in this process: [lo, hi).
void module_image(HMODULE module, uint64_t& lo, uint64_t& hi)
{
    lo = hi = 0;
    const auto base = reinterpret_cast<const uint8_t*>(module);
    if (!base)
        return;
    const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return;
    const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return;
    lo = reinterpret_cast<uint64_t>(base);
    hi = lo + nt->OptionalHeader.SizeOfImage;
}

// `field` is the wallpaper field of a home object (its class checked).
bool home_field(uint64_t field)
{
    uint64_t klass = 0;
    uint32_t type = 0;
    return field > kHomeWallpaperField + 8 && rd(field - kHomeWallpaperField - 8, klass) && plausible(klass) &&
           rd(klass + 0x18, type) && type == kHomeClass;
}

// ------------------------------------------------------------- plugin ----

using GetGameUiApi = int(VISE_CALL*)(void* out_api, uint32_t api_size);

constexpr std::size_t kNeededTable =
    offsetof(vise_gameui_api_v1, picture_rgba) + sizeof(vise_gameui_api_v1::picture_rgba);

const char* status_name(vise_status_t status)
{
    switch (status) {
    case VISE_OK: return "ok";
    case VISE_ERR_INVALID_ARG: return "invalid_arg";
    case VISE_ERR_ABI_MISMATCH: return "abi_mismatch";
    case VISE_ERR_NOT_SUPPORTED: return "not_supported";
    case VISE_ERR_ALREADY_REGISTERED: return "already_registered";
    case VISE_ERR_OUT_OF_MEMORY: return "out_of_memory";
    case VISE_ERR_NOT_FOUND: return "not_found";
    case VISE_ERR_UNAVAILABLE: return "unavailable";
    case VISE_ERR_INTERNAL: return "internal";
    default: return "unknown";
    }
}

struct Release {
    uint64_t key = 0;
    uint32_t tries = 0;
};

struct Plugin {
    const vise_host_api_v1* host = nullptr;
    vise_handle_t tick{};

    std::wstring folder;     // the mod's own folder
    Settings settings;
    State state;
    Worker worker;
    Worker preview_worker;   // the wallpaper window's copies

    double clock = 0.0;
    bool have_api = false;
    bool api_refused = false;
    vise_gameui_api_v1 api{};
    double next_api = 0.0;

    uint64_t serial = 0;        // the job whose picture is wanted
    std::optional<Decoded> ready;
    uint64_t ready_key = 0;     // `ready` handed to VISE, not set yet
    double next_apply = 0.0;
    uint32_t apply_tries = 0;
    bool restore_started = false;

    uint64_t shown_key = 0;     // our picture set as the wallpaper now
    bool overridden = false;    // a wallpaper was set through VISE in this run
    std::vector<Release> releases;
    double next_release = 0.0;

    // The phone's own wallpaper (see the top of the file).
    bool log_ok = false;        // read_log is there
    uint64_t log_sequence = 0;
    uint64_t home = 0;          // the home object's field base, from VISE's log
    bool own_done = false;      // read, or given up, in this run
    double own_open = 0.0;      // how long the phone was open while it was not
    bool own_seen = false;      // seen in this run: read, or written by the game (watch_choice)

    // The phone's Settings app (see "the phone's Settings app").
    vise_handle_t hook_handle{};
    bool hooked = false;
    uint64_t notes_read = 0;    // the next note to look at
    bool home_check_warned = false;
    double home_at = 0.0;       // `clock` when VISE's log gave the home
    uint32_t last_tile = 0;     // the home tile focused last (VISE's phone state); 0: none
    bool settings_was_open = false;   // the Settings app open at the last tick
    double settings_since = 0.0;      // `clock` when it was first seen open
    bool in_settings = false;   // open long enough, at this tick or the last (watch_screen)
    uint64_t grid_gen = 0;      // the home grid's fills and clears, counted by VISE
    double grid_at = 0.0;       // `clock` when they last changed (or a fill was open)

    // The Gallery app (see "the Gallery app").
    uint64_t base = 0;          // the game's image, checked; 0: the Gallery is not read
    double next_watch = 0.0;
    GalleryView view;
    bool phone_open = false;
    std::optional<Picture> current;   // the picture of ours set, or being read
    // Two pictures of VISE's (it has 16 for everyone), filled in turn: the
    // one not on the screen takes the next wallpaper.
    uint64_t slot_keys[2]{};
    int slot_shown = -1;
    int ready_slot = -1;
    // The keys now: replaced whole when FramedVI.ini changes (the
    // pause menu's Manage Mods page writes it); each thread takes them with
    // keys_now(). The tick looks at the file's time every half second.
    std::shared_ptr<const Keys> keys;
    FILETIME settings_written{};
    double next_settings = 0.0;
    // Keys, counted on the game window's thread, and the controller's
    // buttons, counted on VISE's overlay thread.
    std::atomic<int> key_open{0};   // the wallpaper window wanted: gallery_key
    std::atomic<int> pad_open{0};   // the same: the controller's right stick click
    std::atomic<int> key_set{0};
    std::atomic<int> key_cancel{0};
    std::atomic<int> key_fit{0};
    vise_handle_t key_handle{};
    vise_handle_t hud_handle{};
    bool have_key = false;
    bool have_hud = false;
    std::mutex hud_mutex;
    HudState hud;               // under hud_mutex

    // The wallpaper window (see "the wallpaper window").
    UiBridge bridge;            // VISE's UI drawing table
    bool have_bridge = false;
    bool can_edit = false;      // the window can be drawn: else P sets the photo as it is
    std::mutex editor_mutex;
    Editor editor;              // under editor_mutex
    std::atomic<bool> editing{false};   // editor.open, for the key thread
    bool editor_open = false;   // the tick's own view of it
    uint64_t preview_serial = 0;
    int editor_away = 0;        // watches in a row without its photo open in the Gallery
    std::atomic<bool> canvas_failed{false};
    bool canvas_logged = false;
    // The overlay thread's own.
    uint32_t canvas = 0;        // VISE's canvas holding the photo
    uint32_t canvas_w = 0;
    uint32_t canvas_h = 0;
    uint64_t canvas_serial = 0; // the preview job whose photo it holds
    bool held[kHeldKeys] = {};
    double held_since[kHeldKeys] = {};
    LARGE_INTEGER last_frame{};

    // The game's input, held while the window is open (see "holding the
    // game's input"): set up the first time the window opens.
    bool hold_tried = false;              // the tick's own
    int pad_said = 0;                     // the tick's: 1 said a controller works the window, 2 that it can't
    std::atomic<bool> holding{false};
    bool key_tried = false;               // the tick's: its key's hold, set up the first time a photo is open (2.1.1)
    std::atomic<bool> paused{false};      // the game was paused at a frame since the last tick (2.1.1)
    std::atomic<bool> cursor_freed{false};   // the cursor was pinned to a spot, and let go (2.1.1)
    bool cursor_said = false;             // the tick's: the log said so
    // The mouse in the window, the overlay thread's own.
    EditorLayout layout;                  // where the window's parts were drawn last
    bool button_down = true;              // the button at the last frame (a press needs a let-go first)
    int drag = 0;                         // 0: none; 1: on the photo; 2: on the phone; kDragDim + screen: a darkness bar
    double mouse_x = 0.0, mouse_y = 0.0;  // the cursor at the last frame, in the overlay's pixels
    bool mouse_seen = false;              // the cursor was known at the last frame
    bool was_drawn = false;               // the window was drawn at the last frame
    uint64_t release_until = 0;           // closed: held while its keys are, up to then (GetTickCount64)
    // The controller, the overlay thread's own (see "the controller").
    uint64_t frame = 0;                   // on_hud's calls
    uint64_t pad_frame = ~0ull;           // the frame the controller was read at last
    PadFrames pad_frames;                 // what that read left (pad_frame())
    bool held_fresh = false;              // the window just opened: keys down then move nothing until let go
    bool key_ignore[kHeldKeys] = {};      // such keys

    // The lock screen (1.8.0, 2.0.0; see "the lock screen").
    bool have_events = false;             // VISE's events: the lock screen's script can be told
    vise_handle_t hello_handle{};
    std::atomic<bool> lock_here{false};   // its script said it can show a photo (the window offers it)
    std::atomic<int> lock_off{0};         // lock_screen in the settings: 1 off, 0 on (for the overlay thread)
    std::atomic<int> hellos{0};           // its script's hellos, for the tick to answer
    std::atomic<bool> resend{false};      // a hello: the settings and the home to its script again
    bool settings_dirty = true;           // lock_screen to its script at the next tick
    bool home_dirty = false;              // the phone's home to its script at the next tick
    bool home_told = false;               // its script was told the home once (the log says so once)
    uint64_t homes = 0;                   // homes VISE logged in this run
    std::mutex hello_mutex;
    std::string hello_version;            // under hello_mutex: its version, as its last hello said
    bool hello_can = false;               // under hello_mutex: that hello said it can show a photo
    std::string lock_told;                // the tick's: what the log said of it last
    std::atomic<bool> lock_photo_on{true};   // lock_screen_photo, for the overlay thread
    Worker lock_worker;                   // reads the lock screen's photo
    uint64_t lock_serial = 0;             // the job whose picture is wanted
    std::optional<Decoded> lock_ready;
    double lock_next_apply = 0.0;
    uint32_t lock_tries = 0;
    std::wstring lock_tried;              // the photo of state.lock looked for in this run (restore)
    uint64_t lock_key = 0;                // our picture on the lock screen (0: none yet)
    uint32_t lock_w = 0;
    uint32_t lock_h = 0;
    std::wstring lock_shown;              // the photo in it
    bool lock_dirty = false;              // its script is told again at the next tick
    bool lock_pending = false;            // a photo for it is being read: it is told once it is
    double lock_pending_since = 0.0;
    std::atomic<int> key_screen{0};       // Tab (or Y) in the window: the next screen
    std::atomic<int> key_screen_back{0};  // Shift+Tab: the one before
};

Plugin* g_plugin = nullptr;

void log(vise_log_level_t level, const std::string& text)
{
    if (!g_plugin || !g_plugin->host || !g_plugin->host->log)
        return;
    const std::string line = "[FramedVI] " + text;
    g_plugin->host->log(g_plugin->host->ctx, level, {line.data(), line.size()});
}

// The keys now, for any thread.
std::shared_ptr<const Keys> keys_now(const Plugin& p)
{
    return std::atomic_load(&p.keys);
}

// Every half second: the keys, lock_screen and lock_screen_photo read again
// when FramedVI.ini was written since (the pause menu's Manage Mods
// page changes them while the game runs). The other settings wait for the
// next start.
void watch_settings(Plugin& p)
{
    if (p.clock < p.next_settings)
        return;
    p.next_settings = p.clock + 0.5;
    FILETIME written{};
    if (!settings_written(p.folder, written) || CompareFileTime(&written, &p.settings_written) == 0)
        return;
    const auto bytes = read_file(p.folder + L"\\FramedVI.ini", 64 * 1024);
    if (!bytes)
        return;   // being written: the next look
    p.settings_written = written;
    const Pairs pairs = parse_pairs(*bytes);
    // The lock screen on or off (2.0.0): its script told at the next tick.
    const bool lock_screen = !is_off(lookup(pairs, L"lock_screen", L"1"));
    if (lock_screen != p.settings.lock_screen) {
        p.settings.lock_screen = lock_screen;
        p.lock_off.store(lock_screen ? 0 : 1);
        p.settings_dirty = true;
        log(VISE_LOG_INFO, std::string("lock_screen read again from FramedVI.ini: ") +
                               (lock_screen ? "on" : "off"));
    }
    // The lock screen's photo on or off (1.8.0): told at the next tick.
    const bool lock_photo = !is_off(lookup(pairs, L"lock_screen_photo", L"1"));
    if (lock_photo != p.settings.lock_photo) {
        p.settings.lock_photo = lock_photo;
        p.lock_photo_on.store(lock_photo);
        p.lock_dirty = true;
        log(VISE_LOG_INFO, std::string("lock_screen_photo read again from FramedVI.ini: ") +
                               (lock_photo ? "on" : "off"));
    }
    // The Imported Photos album on or off, or its folder another (2.1.0): at once.
    const bool imported_on = !is_off(lookup(pairs, L"imported_photos", L"1"));
    const std::wstring imported_folder = lookup(pairs, L"imported_folder");
    if (imported_on != p.settings.imported || imported_folder != p.settings.imported_folder) {
        p.settings.imported = imported_on;
        p.settings.imported_folder = imported_folder;
        imported::set(imported_on, imported::folder_for(imported_folder, p.folder), imported_folder.empty());
    }
    std::shared_ptr<const Keys> fresh = std::make_shared<Keys>(read_keys(pairs));
    const std::string now = keys_text(*fresh);
    if (now == keys_text(*keys_now(p)))
        return;
    std::atomic_store(&p.keys, fresh);
    log(VISE_LOG_INFO, "keys read again from FramedVI.ini: " + now);
}

void tip(Plugin& p, const std::string& text)
{
    if (!p.settings.tips || !p.api.notice_show)
        return;
    uint32_t id = 0;
    const auto status =
        p.api.notice_show(p.api.ctx, kNoticeTip, "", text.c_str(), 0, 3.0f, nullptr, 0, &id);
    if (status != VISE_OK)
        log(VISE_LOG_DEBUG, std::string("tip not shown: ") + status_name(status));
}

// The card says `text` for a moment, when there are no tips to say it.
void hud_message(Plugin& p, const std::string& text)
{
    if (p.settings.tips && p.api.notice_show)
        return;
    std::lock_guard<std::mutex> lock(p.hud_mutex);
    p.hud.message = text;
    p.hud.message_until = GetTickCount64() + 2500;
}

// Whether VISE's game UI table reaches `field` (fields are appended).
template <typename Field>
bool has(const vise_gameui_api_v1& table, std::size_t offset, Field field)
{
    return field != nullptr && table.size >= offset + sizeof(field);
}
#define HAS(table, name) has((table), offsetof(vise_gameui_api_v1, name), (table).name)

bool get_api(Plugin& p)
{
    HMODULE core = GetModuleHandleW(L"vise_core.dll");
    if (!core)
        return false;
    const auto get = reinterpret_cast<GetGameUiApi>(GetProcAddress(core, "vise_core_get_gameui_api"));
    if (!get) {
        log(VISE_LOG_ERROR, "this VISE has no game UI table for native plugins; no wallpaper can be set");
        p.api_refused = true;
        return false;
    }
    vise_gameui_api_v1 table{};
    if (get(&table, static_cast<uint32_t>(sizeof table)) != 1)
        return false;
    if (table.version != VISE_GAMEUI_API_VERSION || !table.ctx || table.size < kNeededTable ||
        !table.phone_wallpaper_set || !table.picture_rgba || !table.picture_release) {
        log(VISE_LOG_ERROR, "VISE's game UI table is older than this plugin needs (version " +
                                std::to_string(table.version) + ", " + std::to_string(table.size) +
                                " bytes); no wallpaper can be set");
        p.api_refused = true;
        return false;
    }
    p.api = table;
    p.have_api = true;
    if (p.hooked && !HAS(table, phone_screen_state))
        log(VISE_LOG_INFO, "this VISE does not give the phone's screen state: choosing in the phone's Settings "
                           "app the wallpaper it shows ticked leaves the photo");
    const char* text = nullptr;
    if (table.status && table.status(table.ctx, &text) == VISE_OK && text)
        log(VISE_LOG_INFO, std::string("game UI ready (") + (table.available ? "available" : "not available") + ")");
    return true;
}

// Forgets the picture waiting to be set; one already handed to VISE is freed.
void drop_ready(Plugin& p)
{
    // Its slot takes the next picture.
    p.ready_key = 0;
    p.ready_slot = -1;
    p.ready.reset();
}

void queue(Plugin& p, const Picture& picture, uint8_t why, std::string tip_text = {})
{
    Job job;
    job.serial = ++p.serial;
    job.picture = picture;
    job.aspect = p.settings.aspect;
    job.max_height = p.settings.max_height;
    job.chosen = why != kRestore;
    job.why = why;
    job.tip = std::move(tip_text);
    job.zoom = p.state.zoom;
    job.x = p.state.x;
    job.y = p.state.y;
    job.dim = p.state.dim;
    p.current = picture;
    drop_ready(p);
    p.apply_tries = 0;
    p.worker.post(std::move(job));
}

// ------------------------------------------------ the phone's own wallpaper ----

// Reads 8 bytes of the game's memory, or says it could not.
bool read_guarded(uint64_t address, uint64_t& out)
{
    __try {
        out = *reinterpret_cast<const volatile uint64_t*>(static_cast<uintptr_t>(address));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool read_u64(uint64_t address, uint64_t& out)
{
    if (address < 0x10000 || (address & 7) != 0)
        return false;
    MEMORY_BASIC_INFORMATION info{};
    if (!VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(address)), &info, sizeof info) ||
        info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) != 0 ||
        (info.Protect & (PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ |
                         PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) == 0)
        return false;
    return read_guarded(address, out);
}

// One line of VISE's log: where the phone's home object is.
void VISE_CALL on_log_line(void* user, uint64_t, vise_log_level_t, vise_str_view_t message)
{
    static constexpr char prefix[] = "game ui phone: home registered home=";
    constexpr std::size_t length = sizeof prefix - 1;
    if (!user || !message.data || message.len <= length || std::memcmp(message.data, prefix, length) != 0)
        return;
    std::size_t i = length;
    if (message.len > i + 2 && message.data[i] == '0' && (message.data[i + 1] == 'x' || message.data[i + 1] == 'X'))
        i += 2;
    uint64_t value = 0;
    int digits = 0;
    for (; i < message.len; ++i) {
        const char c = message.data[i];
        int digit = -1;
        if (c >= '0' && c <= '9')
            digit = c - '0';
        else if (c >= 'a' && c <= 'f')
            digit = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F')
            digit = c - 'A' + 10;
        if (digit < 0)
            break;
        if (++digits > 16)
            return;
        value = (value << 4) | static_cast<uint64_t>(digit);
    }
    if (digits > 0) {
        // A new home: the phone opened, nothing on it focused yet. The lock
        // screen's script is told (2.0.0).
        auto& p = *static_cast<Plugin*>(user);
        p.home = value;
        p.home_at = p.clock;
        p.last_tile = 0;
        ++p.homes;
        p.home_dirty = true;
    }
}

bool is_ours(const Plugin& p, uint64_t key)
{
    if (key == p.shown_key || key == p.ready_key || key == p.slot_keys[0] || key == p.slot_keys[1])
        return true;
    for (const auto& r : p.releases) {
        if (r.key == key)
            return true;
    }
    return false;
}

// VISE's log since the last tick: where the phone's home is (on_log_line).
void follow_log(Plugin& p)
{
    if (p.log_ok && p.host->read_log(p.host->ctx, p.log_sequence, &on_log_line, &p, &p.log_sequence) != VISE_OK)
        p.log_ok = false;
}

// Reads the phone's own wallpaper while the phone is open, before this
// plugin sets anything in the run. Until then a picture from the last run
// waits (apply_ready); after kOwnWait seconds of the phone open without it,
// the wait ends and the key read in an earlier run (or the stock one) is used.
void learn_own(Plugin& p, double dt)
{
    if (p.own_done)
        return;
    if (p.overridden || !p.log_ok || !HAS(p.api, phone_is_open)) {
        // Once a wallpaper is set, VISE writes it over the game's own.
        p.own_done = true;
        if (!p.overridden)
            log(VISE_LOG_INFO, "this VISE does not say where the phone's home is; the phone's own wallpaper is " +
                                   (p.state.own_key ? "the one read before (" + hex(p.state.own_key) + ")"
                                                    : std::string("phone_home_background_01")));
        return;
    }
    int32_t open = 0;
    if (p.api.phone_is_open(p.api.ctx, &open) != VISE_OK || !open)
        return;
    uint64_t key = 0;
    if (p.home && read_u64(p.home + kHomeWallpaperField, key) && key != 0 && !is_ours(p, key)) {
        p.own_done = true;
        p.own_seen = true;
        log(VISE_LOG_INFO, "the phone's own wallpaper: " + hex(key));
        if (key != p.state.own_key) {
            p.state.own_key = key;
            if (!save_state(p.folder, p.state))
                log(VISE_LOG_WARN, "the phone's own wallpaper was not saved in '" + utf8(p.folder) + "'");
        }
        return;
    }
    p.own_open += dt;
    if (p.own_open >= kOwnWait) {
        p.own_done = true;
        log(VISE_LOG_INFO, std::string("the phone's own wallpaper could not be read (") +
                               (p.home ? "its home object gave " + hex(key) : std::string("VISE did not log its home")) +
                               "); using " +
                               (p.state.own_key ? "the one read before (" + hex(p.state.own_key) + ")"
                                                : std::string("phone_home_background_01")));
    }
}

void retire_shown(Plugin& p)
{
    // Its slot stays, for a later picture.
    p.shown_key = 0;
    p.slot_shown = -1;
}

void release_pending(Plugin& p)
{
    for (auto it = p.releases.begin(); it != p.releases.end();) {
        const auto status = p.api.picture_release(p.api.ctx, it->key);
        if (status == VISE_OK || status == VISE_ERR_NOT_FOUND || status == VISE_ERR_INVALID_ARG) {
            it = p.releases.erase(it);
            continue;
        }
        // Held by the phone until it lets go (often until it closes).
        if (++it->tries == 300)
            log(VISE_LOG_INFO, "an old wallpaper picture is still held; still trying to free it");
        ++it;
    }
}

// The phone's own wallpaper again. Nothing to do when nothing was set in
// this run; otherwise its key goes back in (VISE has no call that stops
// writing ours).
void show_stock(Plugin& p)
{
    ++p.serial;   // a picture still being read is no longer wanted
    drop_ready(p);
    p.current.reset();
    if (p.overridden) {
        const uint64_t key = p.state.own_key ? p.state.own_key : kStockWallpaper;
        const auto status = p.api.phone_wallpaper_set(p.api.ctx, key);
        if (status != VISE_OK)
            log(VISE_LOG_WARN, std::string("the phone's own wallpaper was not set: ") + status_name(status));
    }
    retire_shown(p);
}

// VISE's phone state, each tick: the home tile focused last, when the home's
// grid was last filled or cleared, and whether the Settings app is open (the
// home is there, no tile is focused, no overlay is drawn, and the tile
// focused last was Settings) and has been for kSettingsSettle. A choice made
// just before the state changed is read at the next tick, so the last tick's
// answer counts too.
void watch_screen(Plugin& p)
{
    bool now = false;
    if (HAS(p.api, phone_screen_state)) {
        vise_gameui_phone_state_v1 s{};
        s.size = sizeof s;
        if (p.api.phone_screen_state(p.api.ctx, &s) == VISE_OK) {
            const uint64_t grid = s.home_fill_generation + s.home_clear_generation;
            if (grid != p.grid_gen || s.home_fill_active) {
                p.grid_gen = grid;
                p.grid_at = p.clock;
            }
            if (!s.home_active)
                p.last_tile = 0;
            else if (s.focused_slot >= 0)
                p.last_tile = s.focused_tile_id;
            else
                now = !s.native_overlay_busy && p.last_tile == kSettingsTile;
        }
    }
    if (now && !p.settings_was_open)
        p.settings_since = p.clock;
    p.in_settings = (now || p.settings_was_open) && p.clock - p.settings_since >= kSettingsSettle;
    p.settings_was_open = now;
}

// The phone's own key written again (see "the phone's Settings app"): a photo
// makes way when it was chosen in the Settings app, not when the home or its
// grid was built.
void watch_own_again(Plugin& p, uint64_t key, uint64_t field)
{
    const bool photo = p.overridden && (p.shown_key != 0 || !p.state.current.empty());
    if (!photo || !p.in_settings || p.clock - p.home_at < kBuildQuiet || p.clock - p.grid_at < kBuildQuiet ||
        !home_field(field))
        return;
    p.state.current.clear();
    p.state.current_stamp = 0;
    show_stock(p);
    if (!save_state(p.folder, p.state))
        log(VISE_LOG_WARN, "the phone's own wallpaper was not saved in '" + utf8(p.folder) + "'");
    log(VISE_LOG_INFO, "the phone's Settings app chose the phone's own wallpaper: " + hex(key) +
                           "; the photo makes way for it");
}

// The key the game wrote last into the wallpaper field of the home VISE
// logged last, from the notes taken before this tick read VISE's log (a note
// comes after its home's "home registered" line); see "the phone's Settings
// app".
void watch_choice(Plugin& p, uint64_t head)
{
    if (!p.hooked || !p.log_ok)
        return;
    if (head - p.notes_read > kNotes)
        p.notes_read = head - kNotes;   // written over meanwhile (the game paused, say)
    const uint64_t field = p.home ? p.home + kHomeWallpaperField : 0;
    uint64_t key = 0;
    for (; p.notes_read < head; ++p.notes_read) {
        NoteCopy note;
        const int got = take_note(p.notes_read, note);
        if (got < 0)
            break;   // still being written: the next tick
        if (got > 0 && !note.from_vise && field && note.field == field && !is_ours(p, note.value))
            key = note.value;   // the last one counts
    }
    if (!key)
        return;
    if (p.own_seen && key == p.state.own_key) {
        watch_own_again(p, key, field);
        return;
    }
    if (!home_field(field)) {
        if (!p.home_check_warned) {
            p.home_check_warned = true;
            log(VISE_LOG_WARN, "a wallpaper key the game wrote (" + hex(key) + ") was not followed: " + hex(field) +
                                   " is not a home object's field now");
        }
        return;
    }
    const uint64_t was = p.state.own_key;
    p.state.own_key = key;
    if (!p.own_seen) {
        // The first one in this run is the phone's own, whatever was read before.
        p.own_seen = true;
        if (key != was) {
            log(VISE_LOG_INFO, "the phone's own wallpaper: " + hex(key) + (was ? " (was " + hex(was) + ")" : ""));
            if (!save_state(p.folder, p.state))
                log(VISE_LOG_WARN, "the phone's own wallpaper was not saved in '" + utf8(p.folder) + "'");
        }
        return;
    }
    // Another one: chosen in the phone's Settings app. With something of ours
    // set in this run, VISE is given it, and a photo makes way for it.
    const bool photo = p.overridden && (p.shown_key != 0 || !p.state.current.empty());
    if (p.overridden) {
        p.state.current.clear();
        p.state.current_stamp = 0;
        show_stock(p);
    }
    if (!save_state(p.folder, p.state))
        log(VISE_LOG_WARN, "the phone's own wallpaper was not saved in '" + utf8(p.folder) + "'");
    log(VISE_LOG_INFO, "the phone's Settings app chose another wallpaper: " + hex(key) + " (was " + hex(was) + ")" +
                           (photo ? "; the photo makes way for it" : ""));
}

void apply_ready(Plugin& p)
{
    Decoded& d = *p.ready;
    const std::string name = utf8(d.picture.name);
    if (!d.ok) {
        log(VISE_LOG_WARN, "could not read '" + name + "' (" + utf8(d.picture.path) + "): " + d.error);
        if (d.chosen)
            tip(p, "Wallpaper: could not read " + tip_name(d.picture));
        if (d.why == kGallery)
            hud_message(p, "This picture could not be used");
        drop_ready(p);
        return;
    }
    if (!p.ready_key) {
        // The slot not on the screen now.
        const int slot = p.slot_shown == 0 ? 1 : 0;
        const std::string picture_name = slot ? "framedvi_b" : "framedvi_a";
        uint64_t key = 0;
        const auto status = p.api.picture_rgba(p.api.ctx, picture_name.c_str(), d.width, d.height,
                                               d.rgba.data(), d.rgba.size(), &key);
        if (status == VISE_ERR_UNAVAILABLE || status == VISE_ERR_NOT_SUPPORTED ||
            status == VISE_ERR_OUT_OF_MEMORY) {
            // Pictures are not ready yet (loading), or no room until an old
            // one is freed: try again in a moment.
            if (status == VISE_ERR_OUT_OF_MEMORY)
                release_pending(p);
            if (++p.apply_tries == 30)
                log(VISE_LOG_INFO, "waiting to hand VISE '" + name + "' (" + status_name(status) + ")");
            if (status == VISE_ERR_OUT_OF_MEMORY && p.apply_tries > 150) {
                log(VISE_LOG_WARN, "no room for '" + name + "' among VISE's pictures; not set");
                if (d.chosen)
                    tip(p, "Wallpaper: no room for another picture right now");
                drop_ready(p);
                return;
            }
            p.next_apply = p.clock + 2.0;
            return;
        }
        if (status != VISE_OK) {
            log(VISE_LOG_WARN, "VISE did not take '" + name + "': " + status_name(status));
            if (d.chosen)
                tip(p, "Wallpaper: could not use " + tip_name(d.picture));
            drop_ready(p);
            return;
        }
        p.ready_key = key;
        p.ready_slot = slot;
        p.slot_keys[slot] = key;
    }
    // A picture from the last run waits for the phone's own wallpaper to be
    // read (the first time the phone opens): once set, it covers it.
    if (!d.chosen && !p.own_done)
        return;
    const uint64_t key = p.ready_key;
    const auto status = p.api.phone_wallpaper_set(p.api.ctx, key);
    if (status != VISE_OK) {
        log(VISE_LOG_WARN, "'" + name + "' was not set as the wallpaper: " + status_name(status));
        drop_ready(p);
        return;
    }
    p.overridden = true;
    p.own_done = true;
    p.ready_key = 0;
    p.shown_key = key;
    p.slot_shown = p.ready_slot;
    p.ready_slot = -1;
    {
        char line[512];
        std::snprintf(line, sizeof line, "wallpaper: '%s' (%ux%u from %ux%u%s)%s", name.c_str(), d.width, d.height,
                      d.source_width, d.source_height, d.dim > 0.0 ? (", darkness " + dim_text(d.dim)).c_str() : "",
                      d.chosen ? "" : ", set again from the last run");
        log(VISE_LOG_INFO, line);
    }
    if (d.why == kGallery) {
        tip(p, d.tip.empty() ? "Wallpaper: " + tip_name(d.picture) : d.tip);
        hud_message(p, "Wallpaper set");
    }
    p.ready.reset();
}

// ------------------------------------------------------ the lock screen ----
// (2.0.0) The mod's script, scripts\framedvi_lock_screen.luau, shows a
// lock screen when the player takes the phone out, drawn over all of the
// phone's screen (up to 2.0.0 that was Phone Lock Screen, a mod of its own,
// with a plugin of its own for what this plugin now sends). The script says
// hello once it runs (framedvi:hello,
// {"version":"2.1.0","wallpaper":1}: it can show a photo). This plugin tells
// it, at its first tick, again after each hello, and whenever they change:
//   framedvi:settings {"lock_screen":true}: lock_screen in the
//     settings (off: the phone opens on its home, as it always did);
//   framedvi:home {"home":"0x...","n":<homes logged>}: the phone's
//     home screen, as VISE's log gives it (on_log_line), whose reminders the
//     script reads itself with VISE's checked reads;
// and, after its hello, whenever the photo changes or lock_screen_photo is
// turned on or off, what to show behind it (framedvi:lock_screen):
//   {"photo":true,"key":"0x...","name":"framedvi_lock","width":w,
//    "height":h,"dim":0.30}: a picture of VISE's, cut to the lock screen's
//    shape (kLockAspect) and as linear light (to_linear), which its script
//    draws over its whole screen, with black `dim` strong over it (the
//    window's darkness bar; 0 to kMaxDim, kLockDim until set) and its shades;
//   {"photo":false}: its own background.
// The picture is one of VISE's (16 for everyone), always under the same name:
// a new photo takes its place (picture_rgba replaces it), while the lock
// screen is away (the window opens on the Gallery). Its script draws its own
// background under it, so a moment without the picture shows that.
constexpr char kHelloEvent[] = "framedvi:hello";
constexpr char kSettingsEvent[] = "framedvi:settings";
constexpr char kHomeEvent[] = "framedvi:home";
constexpr char kLockPhotoEvent[] = "framedvi:lock_screen";
constexpr char kLockPicture[] = "framedvi_lock";
// How the log names the screens: "a photo on ...".
const char* const kTargetPlaces[kTargets] = {"the home screen", "the lock screen", "both screens"};

vise_str_view_t str_view(const char* text)
{
    return {text, std::strlen(text)};
}

// The lock screen's script is there (VISE's script thread): the tick answers.
void VISE_CALL on_lock_hello(void* user, vise_str_view_t, vise_str_view_t payload)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p)
        return;
    const std::string json = payload.data && payload.len ? std::string(payload.data, payload.len) : std::string();
    const auto can = json_double(json, "wallpaper");
    {
        std::lock_guard<std::mutex> lock(p->hello_mutex);
        p->hello_version = json_string(json, "version").value_or("");
        p->hello_can = can && *can >= 1.0;
    }
    p->hellos.fetch_add(1);
    p->resend.store(true);
}

// lock_screen to the lock screen's script.
void send_settings(Plugin& p)
{
    p.settings_dirty = false;
    if (!p.have_events)
        return;
    const std::string payload = std::string("{\"lock_screen\":") + (p.settings.lock_screen ? "true" : "false") + "}";
    const auto status = p.host->emit_event(p.host->ctx, str_view(kSettingsEvent), {payload.data(), payload.size()},
                                           VISE_EVENT_EMIT_DEFERRED);
    if (status != VISE_OK)
        log(VISE_LOG_WARN, std::string("the lock screen's script was not told lock_screen: ") + status_name(status));
}

// The phone's home to the lock screen's script, for its reminders.
void send_home(Plugin& p)
{
    p.home_dirty = false;
    if (!p.have_events || !p.home)
        return;
    char payload[96];
    std::snprintf(payload, sizeof payload, "{\"home\":\"0x%016llX\",\"n\":%llu}", static_cast<unsigned long long>(p.home),
                  static_cast<unsigned long long>(p.homes));
    const auto status = p.host->emit_event(p.host->ctx, str_view(kHomeEvent), {payload, std::strlen(payload)},
                                           VISE_EVENT_EMIT_DEFERRED);
    if (status != VISE_OK) {
        log(VISE_LOG_WARN, std::string("the lock screen's script was not told where the phone's home is: ") +
                               status_name(status));
    } else if (!p.home_told) {
        p.home_told = true;
        log(VISE_LOG_INFO, "the lock screen's script was told where the phone's home is (for its reminders)");
    }
}

// Tells the lock screen's script what to show: our picture, or its own
// background (none yet, or lock_screen_photo off).
void send_lock(Plugin& p)
{
    if (!p.have_events)
        return;
    const bool photo = p.lock_key && p.settings.lock_photo;
    std::string payload = "{\"photo\":false}";
    std::string said = "the lock screen shows its own background";
    if (photo) {
        // The darkness to the hundredth, with a point whatever the locale says.
        const double dim = std::clamp(p.state.lock_dim, 0.0, kMaxDim);
        const int hundredths = static_cast<int>(std::lround(dim * 100.0));
        char dim_json[32];
        std::snprintf(dim_json, sizeof dim_json, ",\"dim\":%d.%02d}", hundredths / 100, hundredths % 100);
        payload = std::string("{\"photo\":true,\"key\":\"") + hex(p.lock_key) + "\",\"name\":\"" + kLockPicture +
                  "\",\"width\":" + std::to_string(p.lock_w) + ",\"height\":" + std::to_string(p.lock_h) + dim_json;
        said = "the lock screen shows '" + utf8(p.lock_shown) + "' (" + std::to_string(p.lock_w) + "x" +
               std::to_string(p.lock_h) + ", darkness " + dim_text(dim) + ")";
    } else if (!p.settings.lock_photo && !p.state.lock.empty()) {
        said += " (lock_screen_photo is off)";
    }
    const auto status = p.host->emit_event(p.host->ctx, str_view(kLockPhotoEvent), {payload.data(), payload.size()},
                                           VISE_EVENT_EMIT_DEFERRED);
    if (status != VISE_OK) {
        log(VISE_LOG_WARN, std::string("the lock screen's script was not told what to show: ") + status_name(status));
        return;
    }
    if (said != p.lock_told) {
        p.lock_told = said;
        log(VISE_LOG_INFO, said);
    }
}

// A photo for the lock screen read and handed to VISE, or not: the lock
// screen's script is told what it shows now (at the next tick).
void lock_done(Plugin& p)
{
    p.lock_ready.reset();
    p.lock_pending = false;
    p.lock_dirty = true;
}

// The lock screen's photo, read: handed to VISE (its picture replaced) and
// the lock screen's script told.
void apply_lock_ready(Plugin& p)
{
    Decoded& d = *p.lock_ready;
    const std::string name = utf8(d.picture.name);
    const bool say = d.why == kGallery && !d.quiet;
    if (!d.ok) {
        log(VISE_LOG_WARN, "could not read '" + name + "' (" + utf8(d.picture.path) + ") for the lock screen: " + d.error);
        if (say) {
            tip(p, "Lock screen: could not read " + tip_name(d.picture));
            hud_message(p, "This picture could not be used");
        }
        lock_done(p);
        return;
    }
    uint64_t key = 0;
    const auto status =
        p.api.picture_rgba(p.api.ctx, kLockPicture, d.width, d.height, d.rgba.data(), d.rgba.size(), &key);
    if (status == VISE_ERR_UNAVAILABLE || status == VISE_ERR_NOT_SUPPORTED || status == VISE_ERR_OUT_OF_MEMORY) {
        // Pictures not ready yet (loading), or no room: try again in a moment.
        if (++p.lock_tries == 30)
            log(VISE_LOG_INFO, "waiting to hand VISE '" + name + "' for the lock screen (" + status_name(status) + ")");
        if (status == VISE_ERR_OUT_OF_MEMORY && p.lock_tries > 150) {
            log(VISE_LOG_WARN, "no room for '" + name + "' among VISE's pictures; the lock screen keeps what it shows");
            if (say)
                tip(p, "Lock screen: no room for another picture right now");
            lock_done(p);
            return;
        }
        p.lock_next_apply = p.clock + 2.0;
        return;
    }
    if (status != VISE_OK) {
        log(VISE_LOG_WARN, "VISE did not take '" + name + "' for the lock screen: " + status_name(status));
        if (say)
            tip(p, "Lock screen: could not use " + tip_name(d.picture));
        lock_done(p);
        return;
    }
    p.lock_key = key;
    p.lock_w = d.width;
    p.lock_h = d.height;
    p.lock_shown = d.picture.name;
    {
        char line[512];
        std::snprintf(line, sizeof line, "lock screen: '%s' (%ux%u from %ux%u)%s", name.c_str(), d.width, d.height,
                      d.source_width, d.source_height, d.chosen ? "" : ", set again from the last run");
        log(VISE_LOG_INFO, line);
    }
    if (say) {
        tip(p, d.tip.empty() ? "Lock screen: " + tip_name(d.picture) : d.tip);
        hud_message(p, "Lock screen wallpaper set");
    }
    lock_done(p);
}

void queue_lock(Plugin& p, const Picture& picture, uint8_t why, const PartState& part, bool quiet,
                std::string tip_text = {})
{
    Job job;
    job.serial = ++p.lock_serial;
    job.picture = picture;
    job.aspect = kLockAspect;
    job.max_height = p.settings.max_height;
    job.chosen = why != kRestore;
    job.why = why;
    job.tip = std::move(tip_text);
    job.quiet = quiet;
    job.zoom = part.zoom;
    job.x = part.x;
    job.y = part.y;
    job.linear = true;
    p.lock_ready.reset();
    p.lock_tries = 0;
    p.lock_next_apply = 0.0;
    p.lock_pending = true;
    p.lock_pending_since = p.clock;
    p.lock_worker.post(std::move(job));
}

// lock_screen_photo on again in the settings (a photo was set for the lock
// screen while it was off): the rest of the file stays as it was.
void turn_lock_photo_on(Plugin& p)
{
    p.settings.lock_photo = true;
    p.lock_photo_on.store(true);
    const auto path = p.folder + L"\\FramedVI.ini";
    if (auto bytes = read_file(path, 64 * 1024)) {
        const std::string text = modsettings::set_lines(*bytes, {{"lock_screen_photo", "1"}});
        if (text != *bytes && !write_file(path, text))
            log(VISE_LOG_WARN, "lock_screen_photo could not be turned on in '" + utf8(path) + "'");
    }
    log(VISE_LOG_INFO, "lock_screen_photo turned on again: a photo was set for the lock screen");
}

// The photo chosen for the lock screen, with its part (with the lock screen's
// shape) and darkness: set it, and keep the choice. `quiet`: no tip or
// message (Both: the home screen's say it).
void choose_lock(Plugin& p, const Picture& picture, std::string text, const PartState& part, double dim, bool quiet)
{
    p.state.lock = picture.name;
    p.state.lock_stamp = picture.stamp;
    p.state.lock_zoom = part.zoom;
    p.state.lock_x = part.x;
    p.state.lock_y = part.y;
    p.state.lock_dim = std::clamp(dim, 0.0, kMaxDim);
    p.lock_tried = picture.name;
    if (!p.settings.lock_photo)
        turn_lock_photo_on(p);
    queue_lock(p, picture, kGallery, part, quiet, std::move(text));
    if (!save_state(p.folder, p.state))
        log(VISE_LOG_WARN, "the lock screen's choice was not saved in '" + utf8(p.folder) + "'");
}

// Each tick: the lock screen's script's hellos answered, the lock screen's photo
// from the last run read once it is there (or when lock_screen_photo is
// turned on), a photo read handed to VISE, and the lock screen told what to
// show when that changed.
void lock_screen(Plugin& p)
{
    if (p.hellos.exchange(0)) {
        bool can = false;
        std::string version;
        {
            std::lock_guard<std::mutex> lock(p.hello_mutex);
            can = p.hello_can;
            version = p.hello_version;
        }
        p.lock_here.store(can);
        if (version != kVersion)
            log(VISE_LOG_WARN, "the lock screen's script is " + (version.empty() ? std::string("of no version") : version) +
                                   ", this plugin " + kVersion + ": put in both from the same FramedVI");
        log(VISE_LOG_INFO, can ? "the lock screen's script is running: the wallpaper window offers the lock screen"
                               : "the lock screen's script is running but can't show a photo: the wallpaper window "
                                 "offers the home screen only");
        p.lock_told.clear();   // say what it is told again
        p.lock_dirty = true;   // the answer: what to show
    }
    if (!p.lock_here.load())
        return;
    if (p.settings.lock_photo && !p.state.lock.empty() && !p.lock_key && !p.lock_ready &&
        p.lock_tried != p.state.lock) {
        p.lock_tried = p.state.lock;
        if (const auto photo = find_picture(p.settings, p.state.lock))
            queue_lock(p, *photo, kRestore, PartState{p.state.lock_zoom, p.state.lock_x, p.state.lock_y}, true);
        else
            log(VISE_LOG_INFO, "'" + utf8(p.state.lock) + "' is gone; the lock screen keeps its own background");
    }
    if (auto done = p.lock_worker.take(); done && done->serial == p.lock_serial)
        p.lock_ready = std::move(done);
    if (p.lock_ready && p.clock >= p.lock_next_apply)
        apply_lock_ready(p);
    // Told what to show, once no photo for it is being read (so it isn't
    // told of its own background just before the photo comes), or after a
    // while anyway.
    if (p.lock_dirty && (!p.lock_pending || p.clock - p.lock_pending_since > 10.0)) {
        p.lock_dirty = false;
        send_lock(p);
    }
}

// ----------------------------------------------------- from the Gallery ----

// The picture chosen from the Gallery, with its part and darkness: set it,
// and keep the choice.
void choose(Plugin& p, const Picture& picture, std::string text, const PartState& part, double dim)
{
    p.state.current = picture.name;
    p.state.current_stamp = picture.stamp;
    p.state.zoom = part.zoom;
    p.state.x = part.x;
    p.state.y = part.y;
    p.state.dim = std::clamp(dim, 0.0, kMaxDim);
    queue(p, picture, kGallery, std::move(text));
    if (!save_state(p.folder, p.state))
        log(VISE_LOG_WARN, "the choice was not saved in '" + utf8(p.folder) + "'");
}

// The file of the photo open in the Gallery; none (and the player told) when
// it is not there.
std::optional<Picture> gallery_photo(Plugin& p)
{
    if (p.view.imported) {
        const imported::File* const file = imported::by_key(p.view.key);
        return file ? std::optional<Picture>(imported_picture(*file)) : std::nullopt;
    }
    const uint32_t hash = p.view.hash;
    if (!hash)
        return std::nullopt;
    std::vector<Picture> photos;
    list_camera(p.settings.gallery, p.settings.aspect, photos);
    for (const auto& photo : photos) {
        const uint64_t uid = _wcstoui64(photo.name.c_str() + 7, nullptr, 10);   // "camera:<uid>"
        if (joaat("gallery_app_" + std::to_string(uid)) == hash)
            return photo;
    }
    char text[96];
    std::snprintf(text, sizeof text, "the Gallery's photo (hash 0x%08X) has no file in ", hash);
    log(VISE_LOG_WARN, text + utf8(p.settings.gallery));
    hud_message(p, "This photo's file was not found");
    tip(p, "Wallpaper: this photo's file was not found");
    return std::nullopt;
}

// P with one of the player's photos open in the Gallery, and no window to
// show: the photo is set as it is (its middle).
void set_from_gallery(Plugin& p)
{
    if (const auto photo = gallery_photo(p)) {
        log(VISE_LOG_INFO, "from the Gallery: photo " + utf8(photo->name));
        choose(p, *photo, "Wallpaper: " + tip_name(*photo), PartState{}, p.state.dim);
    }
}

// ------------------------------------------------- the wallpaper window ----

// The window of this process in front: the game's (the plugin's own view, not
// the answer vodka.exe gets while the window is open). Null: another one is.
HWND game_window()
{
    const HWND window = GetForegroundWindow();
    DWORD process = 0;
    return window && GetWindowThreadProcessId(window, &process) && process == GetCurrentProcessId() ? window
                                                                                                    : nullptr;
}

// The window opened: the game's input is held while it is open (set up the
// first time), and the wheel followed.
void start_holding(Plugin& p)
{
    if (!p.hold_tried) {
        p.hold_tried = true;
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        const std::string exe = utf8(PathFindFileNameW(path));
        const std::string why = hold_foreground(GetModuleHandleW(nullptr));
        p.holding.store(why.empty());
        if (why.empty())
            log(VISE_LOG_INFO, "while the wallpaper window is open the game gets no keys or mouse (the plugin "
                               "answers " + exe + "'s GetForegroundWindow)");
        else
            log(VISE_LOG_WARN, "the game sees the wallpaper window's keys and mouse: " + exe + " " + why);
    }
    g_wheel.store(0);
    if (!p.holding.load())
        return;
    g_wheel_wanted.store(true);
    if (const HWND window = game_window()) {
        const DWORD thread = GetWindowThreadProcessId(window, nullptr);
        if (thread != g_wheel_thread && !follow_wheel(thread))
            log(VISE_LOG_WARN, "the wallpaper window can't follow the mouse wheel (Windows set no hook on the game "
                               "window's thread, error " + std::to_string(GetLastError()) + ")");
    }
}

void close_editor(Plugin& p, const char* why)
{
    if (!p.editor_open)
        return;
    {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        p.editor.open = false;
        p.editor.pixels.clear();
        p.editor.pixels.shrink_to_fit();
    }
    p.editor_open = false;
    p.editing.store(false);
    g_wheel_wanted.store(false);
    ++p.preview_serial;   // its photo, still being read, is no longer wanted
    log(VISE_LOG_INFO, std::string("wallpaper window closed (") + why + ")");
}

// P (or the controller's right stick click) with one of the player's photos
// open in the Gallery: the window, on it. `by`: what opened it, for the log.
void open_editor(Plugin& p, const std::string& by)
{
    const auto photo = gallery_photo(p);
    if (!photo)
        return;
    Job job;
    job.serial = ++p.preview_serial;
    job.picture = *photo;
    job.preview = true;
    p.preview_worker.post(std::move(job));
    int chosen = kHomeScreen;
    {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        Editor& e = p.editor;
        e.open = true;
        e.serial = p.preview_serial;
        e.photo = *photo;
        e.hash = p.view.hash;
        e.key = p.view.key;
        e.name = tip_name(*photo);
        if (photo->camera && !e.name.empty())
            e.name[0] = static_cast<char>(toupper(static_cast<unsigned char>(e.name[0])));
        e.width = photo->width;
        e.height = photo->height;
        // The screen chosen last (1.8.0; the home screen when Phone Lock
        // Screen can't show a photo), and that screen's part when it shows
        // this photo; else the other screen's; else all it can show.
        e.target = p.lock_here.load() ? std::clamp(p.state.target, 0, kTargets - 1) : kHomeScreen;
        chosen = e.target;
        const PartState home_part{p.state.zoom, p.state.x, p.state.y};
        const PartState lock_part{p.state.lock_zoom, p.state.lock_x, p.state.lock_y};
        const bool on_home = p.state.current == photo->name;
        const bool on_lock = p.lock_here.load() && p.state.lock == photo->name;
        e.part = PartState{};
        if (e.target == kLockScreen && on_lock)
            e.part = lock_part;
        else if (on_home)
            e.part = home_part;
        else if (on_lock)
            e.part = lock_part;
        // Each screen's darkness as set last (1.8.0).
        e.dim[kHomeScreen] = std::clamp(p.state.dim, 0.0, kMaxDim);
        e.dim[kLockScreen] = std::clamp(p.state.lock_dim, 0.0, kMaxDim);
        e.note.clear();
        e.pixels.clear();
        e.pixels_w = e.pixels_h = 0;
        e.pixels_serial = 0;
    }
    p.editor_open = true;
    p.editor_away = 0;
    p.editing.store(true);
    start_holding(p);
    log(VISE_LOG_INFO, "wallpaper window: photo " + utf8(photo->name) + " (opened with " + by +
                           (p.lock_here.load() ? std::string("; ") + kTargetPlaces[chosen] + " chosen" : "") +
                           ")");
}

// Space in the window: its photo and part become the wallpaper of the screen
// chosen (1.8.0: the home screen, the lock screen, or both; for both the lock
// screen shows the middle of the home screen's part), each screen as dark as
// its bar says.
void apply_editor(Plugin& p)
{
    Picture photo;
    PartState part;
    int target = kHomeScreen;
    uint32_t width = 0, height = 0;
    double dim[2] = {};
    {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        photo = p.editor.photo;
        part = p.editor.part;
        target = p.lock_here.load() ? std::clamp(p.editor.target, 0, kTargets - 1) : kHomeScreen;
        width = p.editor.width;
        height = p.editor.height;
        // To the whole percent, as the bars say it.
        for (int s = 0; s < 2; ++s)
            dim[s] = std::round(std::clamp(p.editor.dim[s], 0.0, kMaxDim) * 100.0) / 100.0;
    }
    close_editor(p, "set");
    const std::string darkness = target == kBothScreens ? "darkness " + dim_text(dim[kHomeScreen]) + " home, " +
                                                              dim_text(dim[kLockScreen]) + " lock"
                                                        : "darkness " + dim_text(dim[target]);
    char line[160];
    std::snprintf(line, sizeof line, " (zoom %.2f, x %.2f, y %.2f, %s)", part.zoom, part.x, part.y, darkness.c_str());
    log(VISE_LOG_INFO, "from the wallpaper window: photo " + utf8(photo.name) + " for " + kTargetPlaces[target] +
                           line);
    p.state.target = target;
    const std::string name = tip_name(photo);
    if (target == kLockScreen) {
        choose_lock(p, photo, "Lock screen: " + name, part, dim[kLockScreen], false);
        return;
    }
    if (target == kHomeScreen) {
        choose(p, photo, "Wallpaper: " + name, part, dim[kHomeScreen]);
        return;
    }
    choose(p, photo, "Wallpaper: " + name + " (home and lock screens)", part, dim[kHomeScreen]);
    choose_lock(p, photo, {}, width && height ? lock_part_from_home(width, height, p.settings.aspect, part) : part,
                dim[kLockScreen], true);
}

// The window's photo, read: handed to the overlay thread.
void take_preview(Plugin& p)
{
    auto done = p.preview_worker.take();
    if (!done || done->serial != p.preview_serial || !p.editor_open)
        return;
    std::lock_guard<std::mutex> lock(p.editor_mutex);
    Editor& e = p.editor;
    if (!done->ok) {
        e.note = "This photo could not be read";
        log(VISE_LOG_WARN, "the wallpaper window could not read '" + utf8(done->picture.name) + "': " + done->error);
        return;
    }
    if (e.width != done->source_width || e.height != done->source_height) {
        // Its file said another size: the decoder's is the one cut.
        e.width = done->source_width;
        e.height = done->source_height;
    }
    e.pixels = std::move(done->rgba);
    e.pixels_w = done->width;
    e.pixels_h = done->height;
    e.pixels_serial = done->serial;
}

// P, the window's cancel, fit and screen keys, and the window's photo.
void editor_keys(Plugin& p)
{
    const int open = p.key_open.exchange(0), pad_open = p.pad_open.exchange(0), set = p.key_set.exchange(0),
              cancel = p.key_cancel.exchange(0), fit = p.key_fit.exchange(0);
    const int screen_next = p.key_screen.exchange(0), screen_back = p.key_screen_back.exchange(0);
    if (p.paused.load()) {
        // The game goes on after a pause (2.1.1): what was pressed until now
        // was for its pause menu.
        close_editor(p, "the game was paused");
        p.paused.store(false);
        return;
    }
    if ((open || pad_open) && !p.editor_open && p.base && p.view.picture()) {
        if (p.can_edit)
            open_editor(p, open ? keys_now(p)->gallery_name : std::string("the controller's right stick"));
        else
            set_from_gallery(p);
    }
    if (!p.editor_open)
        return;
    if (cancel) {
        close_editor(p, "cancelled");
        return;
    }
    if (set) {
        apply_editor(p);
        return;
    }
    if (fit) {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        p.editor.part = PartState{};
    }
    if ((screen_next || screen_back) && p.lock_here.load()) {
        // The next screen (Tab, Y) or the one before (Shift+Tab); the part
        // stays where it is.
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        p.editor.target = ((p.editor.target + screen_next - screen_back) % kTargets + kTargets) % kTargets;
    }
    take_preview(p);
    if (p.cursor_freed.exchange(false) && !p.cursor_said) {
        p.cursor_said = true;
        log(VISE_LOG_INFO, "the mouse was held in one spot (by another mod): it moves while the wallpaper window is open");
    }
    if (p.canvas_failed.load() && !p.canvas_logged) {
        p.canvas_logged = true;
        log(VISE_LOG_WARN, "VISE gave no canvas for the wallpaper window's photo (it has 16 for everyone); "
                           "the outline is drawn without it");
    }
}

// Every 0.15 s: whether the phone is open, the Gallery's picture, the card.
void watch_phone(Plugin& p)
{
    if (p.clock < p.next_watch)
        return;
    p.next_watch = p.clock + 0.15;
    int32_t open = 0;
    p.phone_open = HAS(p.api, phone_is_open) && p.api.phone_is_open(p.api.ctx, &open) == VISE_OK && open != 0;
    GalleryView view;
    if (p.base && p.phone_open && !read_gallery(p.base, view)) {
        log(VISE_LOG_WARN, "a call into the game faulted while reading the Gallery app; setting from the "
                           "Gallery is off for this run");
        p.base = 0;
        view = {};
        imported::give_up("a call into the game faulted while reading the Gallery app");
    }
    view.imported = view.open && !view.hash && imported::by_key(view.key) != nullptr;
    p.view = view;
    // The window goes with its photo: the phone closed, the Gallery back to
    // an album, or another photo (twice in a row, not on a passing frame).
    if (p.editor_open) {
        uint32_t hash = 0;
        uint64_t key = 0;
        {
            std::lock_guard<std::mutex> lock(p.editor_mutex);
            hash = p.editor.hash;
            key = p.editor.key;
        }
        if (!p.phone_open || !view.picture() || view.hash != hash || (!hash && view.key != key)) {
            if (++p.editor_away >= 2)
                close_editor(p, "its photo is no longer open");
        } else {
            p.editor_away = 0;
        }
    }
    const auto keys = keys_now(p);
    const bool key = keys->gallery && p.have_key, pad = pad_live();
    // With a photo open its key is kept from the game (see "the key that opens
    // the window"): set up the first time.
    if (key && p.base && view.picture() && !p.key_tried) {
        p.key_tried = true;
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        const std::string exe = utf8(PathFindFileNameW(path));
        const std::string why = hold_key(GetModuleHandleW(nullptr));
        if (why.empty())
            log(VISE_LOG_INFO, "while a photo is open in the Gallery, " + keys->gallery_name +
                                   " is kept from the game and its other mods (the plugin answers " + exe +
                                   "'s GetAsyncKeyState)");
        else
            log(VISE_LOG_WARN, "the game sees " + keys->gallery_name + " too while a photo is open in the Gallery: " +
                                   exe + " " + why);
    }
    // With a photo open: whether a controller can work the window (VODKA may
    // read controllers through SDL3.dll, past the plugin), once, and again
    // only should that change.
    if (p.can_edit && p.base && view.picture() && g_pad_ok.load() && p.pad_said != (pad ? 1 : 2)) {
        p.pad_said = pad ? 1 : 2;
        if (pad)
            log(VISE_LOG_INFO, "a controller works the wallpaper window: VODKA reads controllers through "
                               "XInputGetState, so the game gets none of one while the window is open");
        else
            log(VISE_LOG_INFO, std::string("a controller can't work the wallpaper window: VODKA doesn't read "
                                           "controllers through XInputGetState") +
                                   (GetModuleHandleW(L"SDL3.dll") ? " (it reads them through SDL3.dll)" : "") +
                                   ", so the plugin can't keep one from the game; keys and the mouse work it");
    }
    std::lock_guard<std::mutex> lock(p.hud_mutex);
    p.hud.phone_open = p.phone_open;
    p.hud.picture = p.base && view.picture() && (key || pad);
    p.hud.key = key ? keys->gallery_name : std::string();
    p.hud.pad = pad;
}

// Counts the keys of ours (the game window's thread: no game calls here):
// gallery_key opens the window; in it, Esc, Tab and the window's keys. The keys
// that move the part are polled while they are held (on_hud). Any key makes
// the window and the card show keys again (not a controller's buttons).
void VISE_CALL on_key(void* user, uint32_t vk, int32_t down, uint32_t modifiers)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !down)
        return;
    if (!(modifiers & VISE_KEY_MOD_REPEAT))
        kbm_used();
    if (modifiers & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT | VISE_KEY_MOD_REPEAT))
        return;
    if (p->paused.load())   // the pause menu's (2.1.1)
        return;
    const auto keys = keys_now(*p);
    if (!p->editing.load()) {
        if (is_key(vk, keys->gallery))
            p->key_open.fetch_add(1);
        return;
    }
    if (vk == VK_ESCAPE || is_key(vk, keys->editor[kCancel]))
        p->key_cancel.fetch_add(1);
    else if (is_key(vk, keys->editor[kSet]))
        p->key_set.fetch_add(1);
    else if (is_key(vk, keys->editor[kFit]))
        p->key_fit.fetch_add(1);
    else if (vk == VK_TAB)   // the screen (1.8.0): fixed, as Esc is
        ((modifiers & VISE_KEY_MOD_SHIFT) ? p->key_screen_back : p->key_screen).fetch_add(1);
}

// Whether the game's window has the keyboard (keys typed elsewhere do nothing).
bool game_focused()
{
    return game_window() != nullptr;
}

bool held_down(uint32_t vk)
{
    if (!vk)
        return false;
    if (GetAsyncKeyState(static_cast<int>(vk)) < 0)
        return true;
    return vk >= '0' && vk <= '9' && GetAsyncKeyState(static_cast<int>(VK_NUMPAD0 + (vk - '0'))) < 0;
}

// Whether a key, mouse button or controller button the window uses is held
// (or a stick pushed): once it closes, the game's input stays held until they
// are let go (else VODKA would take one still down for a press, such as the
// left button for the game's attack, or A in the Gallery).
bool window_input_held(const Keys& keys)
{
    for (const int vk : {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_ADD, VK_SUBTRACT, VK_ESCAPE, VK_TAB}) {
        if (GetAsyncKeyState(vk) < 0)
            return true;
    }
    if (held_down(keys.gallery))
        return true;
    for (const uint32_t vk : keys.editor) {
        if (held_down(vk))
            return true;
    }
    return read_pads().held;
}

// The controllers now, for a frame of the card or the window (the overlay
// thread; see pad_frame): the buttons that went down since the last frame,
// and what may move the part. `restart`: the window just opened (what is down
// is held from before). A press or a push of the right stick makes the
// window and the card show the controller's buttons.
PadRead read_pad_frame(Plugin& p, WORD& pressed, bool restart = false)
{
    bool used = false;
    const PadRead pad = pad_frame(p.pad_frames, read_pads(), !restart && p.pad_frame + 1 == p.frame,
                                  pad_taken_by_vise(), pressed, used);
    p.pad_frame = p.frame;
    if (used)
        g_pad_mode.store(1, std::memory_order_relaxed);
    return pad;
}

// The primary mouse button (the right one when the buttons are swapped).
bool primary_button_down()
{
    return GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) < 0;
}

// Where the cursor is, in the overlay's pixels (W x H, drawn over `window`'s
// client area). False: it can't be told.
bool cursor_at(HWND window, float W, float H, double& x, double& y)
{
    POINT at{};
    RECT client{};
    if (!GetCursorPos(&at) || !ScreenToClient(window, &at) || !GetClientRect(window, &client) ||
        client.right <= 0 || client.bottom <= 0 || !(W > 0.0f && H > 0.0f))
        return false;
    x = at.x * static_cast<double>(W) / client.right;
    y = at.y * static_cast<double>(H) / client.bottom;
    return true;
}

// Whether Windows shows no cursor now (VODKA hides it over the game until the
// mouse moves after letting go of it).
bool cursor_hidden()
{
    CURSORINFO info{};
    info.cbSize = sizeof info;
    return GetCursorInfo(&info) && (!(info.flags & CURSOR_SHOWING) || !info.hCursor);
}

// The mouse moves and zooms the part (the overlay thread, under editor_mutex;
// only while the game's input is held, else VODKA keeps the cursor for the
// game's camera). A drag that starts on the photo moves the outline with the
// cursor, one on the phone moves the picture under its screen; the wheel
// zooms about the point under the cursor, or the part's middle elsewhere.
// (1.8.0) A press on a darkness bar puts its knob there, and the knob follows
// the cursor while the button is held; the wheel on a bar changes it 5 % a
// notch.
void move_with_mouse(Plugin& p, Editor& e, float W, float H)
{
    const int wheel = g_wheel.exchange(0, std::memory_order_relaxed);
    const HWND window = game_window();
    double x = 0.0, y = 0.0;
    if (!window || !cursor_at(window, W, H, x, y)) {
        // Another window in front: a click that brings the game back is no press.
        p.drag = 0;
        p.button_down = true;
        p.mouse_seen = false;
        return;
    }
    const bool down = primary_button_down();
    const bool pressed = down && !p.button_down;
    p.button_down = down;
    if (pressed || wheel || (p.mouse_seen && std::hypot(x - p.mouse_x, y - p.mouse_y) > 3.0))
        kbm_used();
    const bool known = e.width && e.height;
    const double aspect = target_aspect(e.target, p.settings.aspect);
    const EditorLayout& L = p.layout;
    int screen_clicked = -1, bar_pressed = -1;
    if (pressed) {
        for (int t = 0; t < kTargets; ++t) {
            if (contains(L.screens[t], x, y))
                screen_clicked = t;
        }
        bar_pressed = dim_bar_at(L, x, y);
    }
    if (!down) {
        p.drag = 0;
    } else if (screen_clicked >= 0) {
        // A screen's choice (1.8.0): that screen; the part stays where it is.
        p.drag = 0;
        if (p.lock_here.load())
            e.target = screen_clicked;
    } else if (bar_pressed >= 0) {
        // A darkness bar (1.8.0): its knob to the cursor, then dragged.
        p.drag = kDragDim + bar_pressed;
        dim_at(L, bar_pressed, x, e.dim[bar_pressed]);
    } else if (p.drag >= kDragDim) {
        dim_at(L, p.drag - kDragDim, x, e.dim[p.drag - kDragDim]);
    } else if (p.drag && known && p.mouse_seen) {
        drag_part(L, e.width, e.height, aspect, e.part, p.drag == 2, x - p.mouse_x, y - p.mouse_y);
    } else if (pressed && known) {
        p.drag = contains(L.photo, x, y) ? 1 : contains(L.screen, x, y) || contains(L.screen2, x, y) ? 2 : 0;
    }
    p.mouse_x = x;
    p.mouse_y = y;
    p.mouse_seen = true;
    if (const int bar = wheel ? dim_bar_at(L, x, y) : -1; bar >= 0) {
        e.dim[bar] = dim_by_wheel(e.dim[bar], wheel / static_cast<double>(WHEEL_DELTA));
    } else if (wheel && known) {
        const double factor = std::pow(kWheelZoom, wheel / static_cast<double>(WHEEL_DELTA));
        double px = 0.0, py = 0.0;
        if (photo_point(L, e.width, e.height, aspect, e.part, x, y, px, py))
            zoom_part_at(e.width, e.height, aspect, e.part, factor, px, py);
        else
            zoom_part(e.width, e.height, aspect, e.part, factor);
    }
}

// The keys held move the part (the overlay thread, under editor_mutex): a
// press moves it a step; held past a moment, it moves on steadily. So do the
// controller's D-pad, LB and RB; its right stick moves the part as far as it
// is pushed, and its triggers the darkness (1.8.0).
void move_with_keys(Plugin& p, Editor& e, double dt, const PadRead& pad)
{
    const auto keys_held = keys_now(p);
    const auto& keys = keys_held->editor;
    bool now[kHeldKeys] = {};
    if (game_focused()) {
        now[kHeldLeft] = held_down(keys[kLeft]);
        now[kHeldRight] = held_down(keys[kRight]);
        now[kHeldUp] = held_down(keys[kUp]);
        now[kHeldDown] = held_down(keys[kDown]);
        now[kHeldOut] = held_down(keys[kZoomOut]) || GetAsyncKeyState(VK_SUBTRACT) < 0;
        now[kHeldIn] = held_down(keys[kZoomIn]) || GetAsyncKeyState(VK_ADD) < 0;
    }
    // Keys down when the window opened (an arrow held to go through the
    // photos) move nothing until let go. The controller's: pad_frame.
    for (int k = 0; k < kHeldKeys; ++k) {
        if (p.held_fresh)
            p.key_ignore[k] = now[k];
        else if (!now[k])
            p.key_ignore[k] = false;
        if (p.key_ignore[k])
            now[k] = false;
    }
    p.held_fresh = false;
    const auto button = [&pad](WORD b) { return (pad.buttons & b) != 0; };
    now[kHeldLeft] = now[kHeldLeft] || button(XINPUT_GAMEPAD_DPAD_LEFT);
    now[kHeldRight] = now[kHeldRight] || button(XINPUT_GAMEPAD_DPAD_RIGHT);
    now[kHeldUp] = now[kHeldUp] || button(XINPUT_GAMEPAD_DPAD_UP);
    now[kHeldDown] = now[kHeldDown] || button(XINPUT_GAMEPAD_DPAD_DOWN);
    now[kHeldOut] = now[kHeldOut] || button(kPadZoomOut);
    now[kHeldIn] = now[kHeldIn] || button(kPadZoomIn);
    LARGE_INTEGER count{}, freq{};
    QueryPerformanceCounter(&count);
    QueryPerformanceFrequency(&freq);
    const double t = static_cast<double>(count.QuadPart) / static_cast<double>(freq.QuadPart);
    // This frame, per key: -1 a press (a step), else the seconds it moves on.
    double amount[kHeldKeys] = {};
    for (int k = 0; k < kHeldKeys; ++k) {
        if (now[k] && !p.held[k]) {
            p.held_since[k] = t;
            amount[k] = -1.0;
        } else if (now[k] && t - p.held_since[k] > 0.25) {
            amount[k] = dt;
        }
        p.held[k] = now[k];
    }
    // The triggers (1.8.0): LT lighter, RT darker, as fast as they are
    // pressed, on the bars shown (with both screens, both).
    if (const double change = (pad.rt - pad.lt) * kDimSpeed * dt; change != 0.0) {
        const int target = p.lock_here.load() ? e.target : kHomeScreen;
        for (const int s : {kHomeScreen, kLockScreen}) {
            if (dim_shown(target, s))
                e.dim[s] = std::clamp(e.dim[s] + change, 0.0, kMaxDim);
        }
    }
    if (!e.width || !e.height)
        return;
    // A tap: 1.5 % of the part's own size, or 1.5 % zoom. Held: 0.9 of its
    // size, or 1.8 times the zoom, a second.
    const double move_step = 0.015, move_speed = 0.9;
    const double zoom_step = std::log(1.015), zoom_speed = std::log(1.8);
    const auto by = [&](int k, double step, double speed) { return amount[k] < 0.0 ? step : amount[k] * speed; };
    double mx = by(kHeldRight, move_step, move_speed) - by(kHeldLeft, move_step, move_speed);
    double my = by(kHeldDown, move_step, move_speed) - by(kHeldUp, move_step, move_speed);
    // The right stick: as fast as a key held when pushed all the way, and
    // slower near the middle (by the square of how far), for fine moves.
    const double push = std::hypot(pad.x, pad.y);
    mx += pad.x * push * move_speed * dt;
    my -= pad.y * push * move_speed * dt;
    const double zoom = by(kHeldIn, zoom_step, zoom_speed) - by(kHeldOut, zoom_step, zoom_speed);
    const double aspect = target_aspect(e.target, p.settings.aspect);
    if (zoom != 0.0)
        zoom_part(e.width, e.height, aspect, e.part, std::exp(zoom));
    if (mx != 0.0 || my != 0.0)
        move_part(e.width, e.height, aspect, e.part, mx, my);
}

// The wallpaper window (the overlay thread): its photo handed to VISE once,
// the part moved by the keys held, then drawn. False: it is not open.
bool draw_window(Plugin& p, const vise_draw_api_v1* draw)
{
    std::vector<uint8_t> upload;
    uint32_t up_w = 0, up_h = 0;
    uint64_t up_serial = 0;
    EditorScreen screen;
    uint64_t serial = 0;
    const float W = draw->viewport_width, H = draw->viewport_height;
    const bool holding = p.holding.load();
    {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        Editor& e = p.editor;
        if (!e.open || p.paused.load()) {
            for (auto& h : p.held)
                h = false;
        } else {
            const bool opened = !p.was_drawn;
            if (opened) {
                // Just opened: a button held from before is no press, nor
                // does a key held from before move the part.
                p.button_down = true;
                p.drag = 0;
                p.mouse_seen = false;
                p.held_fresh = true;
            }
            LARGE_INTEGER count{}, freq{};
            QueryPerformanceCounter(&count);
            QueryPerformanceFrequency(&freq);
            double dt = p.last_frame.QuadPart
                            ? static_cast<double>(count.QuadPart - p.last_frame.QuadPart) / freq.QuadPart
                            : 0.0;
            dt = std::clamp(dt, 0.0, 0.1);
            p.last_frame = count;
            // The controller (only while VODKA reads it through the plugin, and
            // the game's window is in front, as the keys).
            WORD pressed = 0;
            const PadRead pad = pad_live() && game_focused() ? read_pad_frame(p, pressed, opened) : PadRead{};
            if (pressed & kPadSet)
                p.key_set.fetch_add(1);
            if (pressed & kPadCancel)
                p.key_cancel.fetch_add(1);
            if (pressed & kPadFit)
                p.key_fit.fetch_add(1);
            if (pressed & kPadScreen)
                p.key_screen.fetch_add(1);
            move_with_keys(p, e, dt, pad);
            if (holding) {
                if (game_focused() && free_cursor())
                    p.cursor_freed.store(true);
                move_with_mouse(p, e, W, H);
            }
            if (!e.pixels.empty()) {
                upload.swap(e.pixels);
                up_w = e.pixels_w;
                up_h = e.pixels_h;
                up_serial = e.pixels_serial;
            }
            serial = e.serial;
            screen.name = e.name;
            screen.width = e.width;
            screen.height = e.height;
            screen.aspect = p.settings.aspect;
            screen.part = e.part;
            screen.note = e.note;
            screen.screens = p.lock_here.load();
            screen.target = screen.screens ? e.target : kHomeScreen;
            screen.lock_off = p.lock_off.load() == 1;
            screen.dim[kHomeScreen] = e.dim[kHomeScreen];
            screen.dim[kLockScreen] = e.dim[kLockScreen];
            // The bar being dragged, else the one under the cursor (1.8.0).
            screen.dim_hot = p.drag >= kDragDim ? p.drag - kDragDim
                             : holding && p.mouse_seen ? dim_bar_at(p.layout, p.mouse_x, p.mouse_y)
                                                       : -1;
        }
    }
    // The game's input (see "holding the game's input" and "the
    // controller"): held a while past each frame the window is drawn; once
    // it closes, until the keys and buttons it uses are let go.
    const bool held = holding || pad_live();
    if (serial) {
        p.was_drawn = true;
        p.release_until = 0;
        if (held)
            hold_input(kHoldMs);
    } else {
        if (p.was_drawn) {
            p.was_drawn = false;
            p.release_until = GetTickCount64() + kReleaseMs;
        }
        if (p.release_until) {
            if (held && GetTickCount64() < p.release_until && window_input_held(*keys_now(p))) {
                hold_input(100);
            } else {
                p.release_until = 0;
                let_go();
            }
        }
    }
    const UiBridge& b = p.bridge;
    if (!serial) {
        // Closed: its photo goes back to VISE.
        if (p.canvas) {
            b.destroy_canvas(b.ctx, p.canvas);
            p.canvas = 0;
            p.canvas_serial = 0;
        }
        p.last_frame.QuadPart = 0;
        return false;
    }
    if (!upload.empty()) {
        if (p.canvas && (p.canvas_w != up_w || p.canvas_h != up_h)) {
            b.destroy_canvas(b.ctx, p.canvas);
            p.canvas = 0;
        }
        if (!p.canvas) {
            p.canvas = b.create_canvas(b.ctx, up_w, up_h);
            p.canvas_w = up_w;
            p.canvas_h = up_h;
        }
        if (p.canvas && !b.update_canvas(b.ctx, p.canvas, upload.data(), upload.size(), up_w * 4u)) {
            b.destroy_canvas(b.ctx, p.canvas);
            p.canvas = 0;
        }
        p.canvas_serial = p.canvas ? up_serial : 0;
        if (!p.canvas)
            p.canvas_failed.store(true);
    }
    const bool photo_ready = p.canvas && p.canvas_serial == serial;
    if (!photo_ready && screen.note.empty() && p.canvas_failed.load() && screen.width)
        screen.note = "The photo can't be shown (VISE has no room); the outline still works";
    const bool pad_shown = pad_live() && g_pad_mode.load(std::memory_order_relaxed) == 1;
    screen.pad = pad_shown;
    screen.keys = editor_hints(*keys_now(p), screen.width, screen.height, target_aspect(screen.target, screen.aspect),
                               screen.part, holding, pad_shown);

    const bool px = draw->size >= offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*) &&
                    draw->draw_text_px && draw->measure_text_px;
    Painter paint;
    paint.fill = [&](const Box& r, Rgba c, float rounding) {
        draw->draw_rect(draw->ctx, static_cast<float>(r.x), static_cast<float>(r.y), static_cast<float>(r.w),
                        static_cast<float>(r.h), c.r, c.g, c.b, c.a, rounding);
    };
    paint.outline = [&](const Box& r, Rgba c, float rounding, float thickness) {
        draw->draw_rect_outline(draw->ctx, static_cast<float>(r.x), static_cast<float>(r.y),
                                static_cast<float>(r.w), static_cast<float>(r.h), c.r, c.g, c.b, c.a, rounding,
                                thickness);
    };
    if (draw->draw_line) {
        paint.line = [&](double x1, double y1, double x2, double y2, Rgba c, float thickness) {
            draw->draw_line(draw->ctx, static_cast<float>(x1), static_cast<float>(y1), static_cast<float>(x2),
                            static_cast<float>(y2), c.r, c.g, c.b, c.a, thickness);
        };
    }
    paint.measure = [&](const std::string& s, float size, int32_t weight, float& w, float& h) {
        w = 0.0f;
        h = 0.0f;
        if (px)
            draw->measure_text_px(draw->ctx, {s.data(), s.size()}, size, weight, &w, &h);
        else if (draw->measure_text)
            draw->measure_text(draw->ctx, {s.data(), s.size()}, size / 16.0f, &w, &h);
        if (!(w > 0.0f))
            w = size * 0.55f * static_cast<float>(s.size());
        if (!(h > 0.0f))
            h = size * 1.2f;
    };
    paint.text = [&](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
        if (px)
            draw->draw_text_px(draw->ctx, static_cast<float>(x), static_cast<float>(y), {s.data(), s.size()}, size,
                               weight, c.r, c.g, c.b, c.a, VISE_TEXT_ALIGN_LEFT);
        else if (draw->draw_text)
            draw->draw_text(draw->ctx, static_cast<float>(x), static_cast<float>(y), {s.data(), s.size()},
                            size / 16.0f, c.r, c.g, c.b, c.a, VISE_TEXT_ALIGN_LEFT);
    };
    paint.photo = [&](const Box& r) {
        return photo_ready && b.draw_canvas(b.ctx, p.canvas, static_cast<float>(r.x), static_cast<float>(r.y),
                                            static_cast<float>(r.w), static_cast<float>(r.h), 1.0f, 1.0f, 1.0f,
                                            1.0f) != 0;
    };
    if (b.push_clip_rect && b.pop_clip_rect) {
        paint.clip = [&](const Box& r) {
            b.push_clip_rect(b.ctx, static_cast<float>(r.x), static_cast<float>(r.y), static_cast<float>(r.w),
                             static_cast<float>(r.h));
        };
        paint.unclip = [&] { b.pop_clip_rect(b.ctx); };
    }
    // Where its parts went: where the mouse finds them at the next frame.
    p.layout = draw_editor(paint, W, H, screen);
    // The cursor, as a dot, when Windows shows none (VODKA hides it over the
    // game until the mouse moves).
    if (holding && p.mouse_seen && cursor_hidden()) {
        const double r = std::max(4.0, p.layout.font * 0.32);
        const Box dot{p.mouse_x - r, p.mouse_y - r, 2.0 * r, 2.0 * r};
        paint.fill(dot, {1.0f, 1.0f, 1.0f, 0.95f}, static_cast<float>(r));
        paint.outline(dot, {0.0f, 0.0f, 0.0f, 0.8f}, static_cast<float>(r), std::max(1.0f, static_cast<float>(r) * 0.25f));
    }
    return true;
}

// The card beside the phone, or the wallpaper window (VISE's overlay
// thread: no game calls here).
void VISE_CALL on_hud(void* user, const vise_draw_api_v1* draw)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !draw || !draw->draw_rect || !draw->draw_rect_outline)
        return;
    ++p->frame;
    // The game paused (2.1.1): nothing is drawn over its pause menu, and no key
    // is kept from it (see "while the game is paused").
    g_tick_frames.fetch_add(1, std::memory_order_relaxed);
    if (game_paused())
        p->paused.store(true);
    if (p->can_edit && draw_window(*p, draw)) {
        take_key(keys_now(*p)->gallery, kTakeKeyMs);
        return;
    }
    if (p->paused.load())
        return;
    HudState h;
    {
        std::lock_guard<std::mutex> lock(p->hud_mutex);
        if (!p->hud.phone_open)
            return;
        h = p->hud;
    }
    // While the card offers the window, its key is the plugin's (2.1.1; see "the
    // key that opens the window").
    if (h.picture && !h.key.empty() && game_focused())
        take_key(keys_now(*p)->gallery, kTakeKeyMs);
    // The controller (see "the controller"): while a photo is open, the right
    // stick's click is kept from the game, and opens the window.
    if (h.picture && h.pad && game_focused()) {
        take_buttons(kPadOpen, 300);
        WORD pressed = 0;
        read_pad_frame(*p, pressed);
        if (pressed & kPadOpen)
            p->pad_open.fetch_add(1);
    }
    const uint64_t now = GetTickCount64();
    const bool message = now < h.message_until && !h.message.empty();
    const bool offer = h.picture;
    if (!message && !offer)
        return;
    // The controller's button when one was used last (or no key opens it).
    const bool pad_shown = h.pad && (h.key.empty() || g_pad_mode.load(std::memory_order_relaxed) == 1);
    const float W = draw->viewport_width, H = draw->viewport_height;
    if (!(W > 0.0f && H > 0.0f))
        return;

    struct Row {
        std::vector<std::string> keys;
        std::string label;
    };
    std::vector<Row> rows;
    if (message)
        rows.push_back({{}, h.message});
    else if (offer)
        rows.push_back({{pad_shown ? std::string("RS") : h.key}, p->can_edit ? "Set as wallpaper..." : "Set as wallpaper"});

    const bool px = draw->size >= offsetof(vise_draw_api_v1, measure_text_px) + sizeof(void*) &&
                    draw->draw_text_px && draw->measure_text_px;
    const float size = std::clamp(H * 0.021f, 12.0f, 40.0f);
    const auto measure = [&](const std::string& s, int32_t weight, float& w, float& tall) {
        w = 0.0f;
        tall = 0.0f;
        if (px)
            draw->measure_text_px(draw->ctx, {s.data(), s.size()}, size, weight, &w, &tall);
        else if (draw->measure_text)
            draw->measure_text(draw->ctx, {s.data(), s.size()}, 1.0f, &w, &tall);
        if (!(w > 0.0f))
            w = size * 0.55f * static_cast<float>(s.size());
        if (!(tall > 0.0f))
            tall = size * 1.2f;
    };
    const auto text = [&](float x, float y, const std::string& s, int32_t weight) {
        if (px)
            draw->draw_text_px(draw->ctx, x, y, {s.data(), s.size()}, size, weight, 1.0f, 1.0f, 1.0f, 0.96f,
                               VISE_TEXT_ALIGN_LEFT);
        else if (draw->draw_text)
            draw->draw_text(draw->ctx, x, y, {s.data(), s.size()}, 1.0f, 1.0f, 1.0f, 1.0f, 0.96f,
                            VISE_TEXT_ALIGN_LEFT);
    };

    const float pad = size * 0.8f, line = size * 1.75f, cap_h = size * 1.4f, cap_pad = size * 0.45f,
                gap = size * 0.3f, label_gap = size * 0.7f;
    float keys_w = 0.0f;
    std::vector<float> row_keys(rows.size(), 0.0f);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        for (const auto& k : rows[i].keys) {
            float w = 0.0f, t = 0.0f;
            measure(k, VISE_TEXT_WEIGHT_BOLD, w, t);
            row_keys[i] += std::max(w + 2.0f * cap_pad, cap_h) + gap;
        }
        if (row_keys[i] > 0.0f)
            row_keys[i] -= gap;
        keys_w = std::max(keys_w, row_keys[i]);
    }
    const float label_x = keys_w > 0.0f ? keys_w + label_gap : 0.0f;
    float content_w = 0.0f;
    for (const auto& row : rows) {
        float w = 0.0f, t = 0.0f;
        measure(row.label, row.keys.empty() ? VISE_TEXT_WEIGHT_SEMIBOLD : VISE_TEXT_WEIGHT_REGULAR, w, t);
        content_w = std::max(content_w, (row.keys.empty() ? 0.0f : label_x) + w);
    }
    const float card_w = content_w + 2.0f * pad;
    const float card_h = static_cast<float>(rows.size()) * line - (line - cap_h) + 2.0f * pad;
    // At the left of the screen, under where the game's tips show. Not by
    // VISE's phone rectangle: that is a fixed guess, not where the phone is
    // drawn (the Gallery raises it to the middle of the screen).
    float x = W * 0.0165f;
    float y = H * 0.40f;
    x = std::clamp(x, 8.0f, std::max(8.0f, W - card_w - 8.0f));
    y = std::clamp(y, 8.0f, std::max(8.0f, H - card_h - 8.0f));
    draw->draw_rect(draw->ctx, x, y, card_w, card_h, 0.04f, 0.04f, 0.06f, 0.84f, size * 0.55f);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const float top = y + pad + static_cast<float>(i) * line;
        float cx = x + pad;
        for (const auto& k : rows[i].keys) {
            float w = 0.0f, t = 0.0f;
            measure(k, VISE_TEXT_WEIGHT_BOLD, w, t);
            const float cw = std::max(w + 2.0f * cap_pad, cap_h);
            // A stick's click as a pill, a key as a key.
            const float rounding = pad_shown && k == "RS" ? cap_h / 2.0f : size * 0.3f;
            draw->draw_rect(draw->ctx, cx, top, cw, cap_h, 1.0f, 1.0f, 1.0f, 0.13f, rounding);
            draw->draw_rect_outline(draw->ctx, cx, top, cw, cap_h, 1.0f, 1.0f, 1.0f, 0.55f, rounding,
                                    std::max(1.0f, size * 0.07f));
            text(cx + (cw - w) / 2.0f, top + (cap_h - t) / 2.0f, k, VISE_TEXT_WEIGHT_BOLD);
            cx += cw + gap;
        }
        const int32_t weight = rows[i].keys.empty() ? VISE_TEXT_WEIGHT_SEMIBOLD : VISE_TEXT_WEIGHT_REGULAR;
        float w = 0.0f, t = 0.0f;
        measure(rows[i].label, weight, w, t);
        text(x + pad + (rows[i].keys.empty() ? 0.0f : label_x), top + (cap_h - t) / 2.0f, rows[i].label, weight);
    }
}

void VISE_CALL tick(void* user, double dt)
{
    auto& p = *static_cast<Plugin*>(user);
    p.clock += (dt > 0.0 && dt < 10.0) ? dt : 0.0;
    tick_came();

    watch_settings(p);
    // The lock screen's script (2.0.0): lock_screen now, the phone's home once
    // VISE's log gives it, both again after its hello (see "the lock screen").
    if (p.resend.exchange(false)) {
        p.settings_dirty = true;
        p.home_dirty = true;
    }
    if (p.settings_dirty)
        send_settings(p);

    if (!p.have_api) {
        if (p.api_refused || p.clock < p.next_api)
            return;
        p.next_api = p.clock + 0.5;
        if (!get_api(p))
            return;
    }

    // The notes up to here come after the log lines of their homes (see
    // watch_choice), so they are counted before the log is read.
    const uint64_t notes = g_note_head.load(std::memory_order_acquire);
    follow_log(p);
    if (p.home_dirty)
        send_home(p);
    watch_screen(p);
    learn_own(p, (dt > 0.0 && dt < 10.0) ? dt : 0.0);
    watch_choice(p, notes);

    watch_phone(p);
    // The Imported Photos album (2.1.0). FramedVI's own pictures not made yet
    // (two for the home screen, one for the lock screen) keep their room.
    const uint32_t own_slots =
        (p.slot_keys[0] ? 0u : 1u) + (p.slot_keys[1] ? 0u : 1u) + (p.lock_key ? 0u : 1u);
    imported::tick(p.api, (dt > 0.0 && dt < 10.0) ? dt : 0.0, p.phone_open, p.phone_open ? p.view.object : 0,
                   own_slots);
    editor_keys(p);

    if (auto done = p.worker.take(); done && done->serial == p.serial) {
        drop_ready(p);
        p.ready = std::move(done);
    }
    if (p.ready && p.clock >= p.next_apply)
        apply_ready(p);

    // The lock screen (1.8.0): its script's hellos answered, its photo set.
    lock_screen(p);

    // The choice from the last run, once.
    if (!p.restore_started) {
        p.restore_started = true;
        if (!p.state.current.empty()) {
            if (const auto photo = find_picture(p.settings, p.state.current))
                queue(p, *photo, kRestore);
            else
                log(VISE_LOG_INFO, "'" + utf8(p.state.current) +
                                       "' is gone; the phone keeps its own wallpaper");
        }
    }

    if (!p.releases.empty() && p.clock >= p.next_release) {
        p.next_release = p.clock + 2.0;
        release_pending(p);
    }
}

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!host || !info || host->size < offsetof(vise_host_api_v1, unregister_tick) + sizeof(host->unregister_tick) ||
        host->abi_major != VISE_ABI_MAJOR || !host->register_tick || !host->unregister_tick)
        return VISE_ERR_ABI_MISMATCH;
    static constexpr char name[] = "FramedVI";
    static constexpr char author[] = "FramedVI";
    info->size = sizeof(*info);
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = 0;   // log and ticks only: there since 1.0
    info->name = {name, sizeof name - 1};
    info->version = {kVersion, std::char_traits<char>::length(kVersion)};
    info->author = {author, sizeof author - 1};

    // (2.0.1) PhoneWallpaper.asi still beside it, as an update can leave it:
    // this one stays off (no settings touched) until it is gone.
    if (!old_plugin_beside().empty()) {
        if (host->log) {
            const std::string line = std::string("[FramedVI] ") + kOldPluginText;
            host->log(host->ctx, VISE_LOG_ERROR, {line.data(), line.size()});
        }
        return VISE_ERR_UNAVAILABLE;
    }
    if (g_plugin)
        return VISE_ERR_ALREADY_REGISTERED;
    auto* p = new (std::nothrow) Plugin();
    if (!p)
        return VISE_ERR_OUT_OF_MEMORY;
    p->host = host;
    p->folder = mod_folder();
    // (2.0.1) The settings of the mod's old folder, the first time.
    const std::string carried = carry_over(old_mod_folder(), p->folder);
    p->settings = load_settings(p->folder);
    p->keys = std::make_shared<Keys>(p->settings.keys);
    settings_written(p->folder, p->settings_written);
    // What the pause menu's Manage Mods page shows of this mod.
    write_mod_info(p->folder);
    p->state = load_state(p->folder);
    // VISE's log says where the phone's home is (ABI 1.7, "log_read").
    int32_t can_read_log = 0;
    static constexpr char log_read[] = "log_read";
    p->log_ok = host->size >= offsetof(vise_host_api_v1, read_log) + sizeof(host->read_log) &&
                host->read_log && host->query_capability &&
                host->query_capability(host->ctx, {log_read, sizeof log_read - 1}, &can_read_log) == VISE_OK &&
                can_read_log != 0;
    g_plugin = p;
    if (!carried.empty())
        log(VISE_LOG_INFO, carried);

    // Never unloaded: the reading thread may outlive shutdown by a moment.
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                       reinterpret_cast<LPCWSTR>(&tick), &self);

    const auto status = host->register_tick(host->ctx, &tick, p, &p->tick);
    if (status != VISE_OK) {
        log(VISE_LOG_ERROR, std::string("could not register a tick: ") + status_name(status));
        g_plugin = nullptr;
        delete p;
        return status;
    }
    // The Gallery app: the game's image, checked against what this plugin knows.
    std::string gallery = "setting from the Gallery is off: ";
    if (host->size >= offsetof(vise_host_api_v1, target_image) + sizeof(host->target_image) &&
        host->target_image) {
        vise_target_image_info_v1 image{};
        image.size = sizeof image;
        if (host->target_image(host->ctx, &image) == VISE_OK && image.base_address) {
            const std::string bad = check_image(image.base_address, image.coff_timestamp);
            if (bad.empty()) {
                p->base = image.base_address;
            } else {
                gallery += bad;
            }
        } else {
            gallery += "VISE did not say where the game is";
        }
    } else {
        gallery += "this VISE does not say where the game is";
    }
    // The wallpaper window: VISE's UI drawing table, for the photo in it.
    std::string no_window;
    if (HMODULE core = GetModuleHandleW(L"vise_core.dll")) {
        const auto get = reinterpret_cast<GetUiBridge>(GetProcAddress(core, "vise_core_get_ui_bridge"));
        UiBridge bridge;
        constexpr std::size_t needed = offsetof(UiBridge, destroy_canvas) + sizeof(bridge.destroy_canvas);
        if (!get) {
            no_window = "this VISE has no UI drawing table for plugins";
        } else if (get(&bridge, static_cast<uint32_t>(sizeof bridge)) != 1 || bridge.size < needed ||
                   !bridge.create_canvas || !bridge.update_canvas || !bridge.draw_canvas ||
                   !bridge.destroy_canvas) {
            no_window = "VISE's UI drawing table has no canvases";
        } else {
            if (bridge.size < offsetof(UiBridge, pop_clip_rect) + sizeof(bridge.pop_clip_rect)) {
                bridge.push_clip_rect = nullptr;
                bridge.pop_clip_rect = nullptr;
            }
            p->bridge = bridge;
            p->have_bridge = true;
        }
    } else {
        no_window = "vise_core.dll is not loaded";
    }
    // Keys (P and the window's) and the card beside the phone, or the window.
    // The keys are taken even with gallery_key off: the pause menu's Mod
    // Settings page can give it one while the game runs.
    if (host->size >= offsetof(vise_host_api_v1, unregister_key) + sizeof(host->unregister_key) &&
        host->register_key && host->unregister_key)
        p->have_key = host->register_key(host->ctx, &on_key, p, &p->key_handle) == VISE_OK;
    if (host->size >= offsetof(vise_host_api_v1, unregister_hud) + sizeof(host->unregister_hud) &&
        host->register_hud && host->unregister_hud)
        p->have_hud = host->register_hud(host->ctx, &on_hud, p, &p->hud_handle) == VISE_OK;
    if (!p->have_hud && no_window.empty())
        no_window = "VISE gave no overlay drawing";
    p->can_edit = p->have_bridge && p->have_hud;
    // The controller (see "the controller"): set up now, as the card takes
    // the right stick's click while it offers the window.
    std::string pad;
    if (p->base && p->have_hud) {
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        const std::string exe = utf8(PathFindFileNameW(path));
        const std::string why = hold_pad(GetModuleHandleW(nullptr));
        if (why.empty())
            pad = "; a controller can work it too (the plugin answers " + exe + "'s XInputGetState)";
        else
            log(VISE_LOG_WARN, "a controller can't work the wallpaper window: " + exe + " " + why);
    }
    if (p->base) {
        if (!p->have_key)
            gallery = "setting from the Gallery is off: VISE gave no keys";
        else if (!p->settings.keys.gallery)
            gallery = "setting from the Gallery is off (gallery_key)";
        else if (p->can_edit)
            gallery = p->settings.keys.gallery_name + " opens the wallpaper window on the photo open in the Gallery";
        else
            gallery = p->settings.keys.gallery_name + " sets the photo open in the Gallery (no wallpaper window: " +
                      no_window + ")";
        gallery += pad;
    }
    gallery += "; keys " + keys_text(p->settings.keys);
    log(VISE_LOG_INFO, gallery + (p->have_hud ? "" : "; no key card (VISE gave no overlay drawing)"));

    // The phone's Settings app (see "the phone's Settings app"): the game's
    // field-notify function, hooked through VISE.
    std::string settings_app = "the phone's Settings app is ";
    if (!p->base) {
        settings_app += "not followed (the game is not the build this plugin knows)";
    } else if (!p->log_ok) {
        settings_app += "not followed (this VISE does not say where the phone's home is)";
    } else if (host->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(host->unregister_hook) ||
               !host->register_hook || !host->unregister_hook) {
        settings_app += "not followed (this VISE has no hooks for plugins)";
    } else {
        module_image(GetModuleHandleW(L"vise_core.dll"), g_vise_lo, g_vise_hi);
        vise_hook_desc_v1 desc{};
        desc.size = sizeof desc;
        desc.target_rva = kNotifyRva;
        desc.detour = reinterpret_cast<void*>(&on_notify);
        desc.original = reinterpret_cast<void**>(&g_notify);
        desc.expected = kNotifyStart;
        desc.expected_len = sizeof kNotifyStart;
        // Notes from before (this module loaded again in the same run) are not this run's.
        p->notes_read = g_note_head.load(std::memory_order_acquire);
        const auto hooked = host->register_hook(host->ctx, &desc, &p->hook_handle);
        p->hooked = hooked == VISE_OK;
        settings_app += p->hooked ? "followed: a wallpaper chosen there takes the photo's place"
                                  : std::string("not followed (VISE did not hook the game's field-notify function: ") +
                                        status_name(hooked) + ")";
    }

    // The lock screen (see "the lock screen"): VISE's events (ABI 1.3).
    std::string lock_screen_text = std::string("the lock screen: ") + (p->settings.lock_screen ? "on" : "off (lock_screen)");
    p->lock_off.store(p->settings.lock_screen ? 0 : 1);
    p->lock_photo_on.store(p->settings.lock_photo);
    if (host->size >= offsetof(vise_host_api_v1, emit_event) + sizeof(host->emit_event) && host->subscribe_event &&
        host->unsubscribe_event && host->emit_event) {
        const auto hello = host->subscribe_event(host->ctx, str_view(kHelloEvent), &on_lock_hello, p, &p->hello_handle);
        if (hello == VISE_OK) {
            p->have_events = true;
            lock_screen_text += ", a photo for it offered once its script says hello";
            if (!p->settings.lock_photo)
                lock_screen_text += " (lock_screen_photo is off)";
        } else {
            p->hello_handle = {};
            lock_screen_text += std::string("; its script gets no photo, setting or reminders (VISE did not let the "
                                            "plugin listen for it: ") +
                                status_name(hello) + ")";
        }
    } else {
        lock_screen_text += "; its script gets no photo, setting or reminders (this VISE has no events for plugins)";
    }

    // The Imported Photos album (2.1.0; imported_photos.cpp).
    log(VISE_LOG_INFO, imported::start(host, p->base, &log, p->settings.imported,
                                       imported::folder_for(p->settings.imported_folder, p->folder),
                                       p->settings.imported_folder.empty()));

    log(VISE_LOG_INFO, std::string("v") + kVersion + " ready; settings in '" + utf8(p->folder) +
                           "', camera photos from '" + utf8(p->settings.gallery) + "'" +
                           (p->state.current.empty() ? "" : ", last choice '" + utf8(p->state.current) + "'") +
                           (p->state.lock.empty() ? "" : ", the lock screen's '" + utf8(p->state.lock) + "'") +
                           "; " + settings_app + "; " + lock_screen_text);
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    Plugin* p = g_plugin;
    if (!p || p->host != host)
        return;
    (void)host->unregister_tick(host->ctx, p->tick);
    // VISE also takes the hook off by itself at shutdown; the function as it
    // was stays callable, and this module is pinned.
    if (p->hooked)
        (void)host->unregister_hook(host->ctx, p->hook_handle);
    if (p->have_key)
        (void)host->unregister_key(host->ctx, p->key_handle);
    if (p->have_hud)
        (void)host->unregister_hud(host->ctx, p->hud_handle);
    if (p->have_events)
        (void)host->unsubscribe_event(host->ctx, p->hello_handle);
    imported::stop();
    // vodka.exe's GetForegroundWindow, GetAsyncKeyState and XInputGetState
    // entries as they were, and the wheel's hook off.
    unhold_foreground();
    unhold_key();
    unhold_pad();
    stop_wheel();
    p->worker.stop();
    p->preview_worker.stop();
    p->lock_worker.stop();
    // The window's photo goes back to VISE (the overlay no longer calls us;
    // VISE frees it once the GPU is done with it).
    if (p->canvas && p->have_bridge) {
        p->bridge.destroy_canvas(p->bridge.ctx, p->canvas);
        p->canvas = 0;
    }
    // Pictures go with the game (their removal answers UNAVAILABLE off the
    // game's script thread).
    g_plugin = nullptr;
    // A key, the card's or an event's callback may still be running on its
    // thread: the plugin's memory then stays (the module is pinned as well).
    if (!p->have_key && !p->have_hud && !p->have_events)
        delete p;
}

#else // FRAMEDVI_TEST: a console test of the parts that need no game.

#include <cstdlib>

namespace {

int failures = 0;

// What 1.2.0 to 1.6.0 wrote first in a new settings file (camera and
// pictures were the Wallpaper tile's).
const char kDefaultSettings160[] =
    "; PhoneWallpaper (VISE plugin PhoneWallpaper.asi): settings, read at game start.\r\n"
    ";\r\n"
    "; camera: 1 offers the photos taken with the phone's Camera app (the game keeps\r\n"
    ";   them in %LOCALAPPDATA%\\larp\\data\\7952987A\\storage), 0 does not.\r\n"
    "camera=1\r\n"
    "; pictures: a folder of your own pictures (PNG, JPEG or BMP) to offer as well.\r\n"
    ";   Empty: none.\r\n"
    "pictures=\r\n"
    "; aspect: width / height of the part of each picture shown (its middle).\r\n"
    ";   The phone's screen is about 0.64.\r\n"
    "aspect=0.64\r\n"
    "; max_height: the tallest a wallpaper is kept, in pixels (up to 2048).\r\n"
    "max_height=1280\r\n"
    "; tips: 1 shows a tip naming the picture after each tap, 0 does not.\r\n"
    "tips=1\r\n";

void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++failures;
}

void set_time(const std::wstring& path, uint64_t stamp)
{
    HANDLE f = CreateFileW(path.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return;
    FILETIME t{static_cast<DWORD>(stamp), static_cast<DWORD>(stamp >> 32)};
    SetFileTime(f, nullptr, nullptr, &t);
    CloseHandle(f);
}

void touch(const std::wstring& path, uint64_t stamp, const std::string& bytes = {})
{
    write_file(path, bytes);
    set_time(path, stamp);
}

// 100 ns ticks since 1601 of a Unix time.
uint64_t ticks(uint64_t unix_time)
{
    return (unix_time + 11644473600ull) * 10000000ull;
}

// A gallery file laid out the way the game writes one (see "gallery").
std::string gallery_file(const std::string& jpeg, uint64_t uid, uint64_t creat, uint32_t width,
                         uint32_t height, bool with_json = true)
{
    const uint32_t table = 0x170;
    const uint32_t jpeg_at = table + 16;
    const uint32_t capacity = std::max<uint32_t>(0x4000, static_cast<uint32_t>(jpeg.size()) + 64);
    const uint32_t json_at = jpeg_at + 12 + capacity;
    const uint32_t title_at = json_at + 8 + 0xC00;
    const uint32_t desc_at = title_at + 8 + 0x100;
    const uint32_t end = desc_at + 8 + 0x100 + 4;
    std::string b(end, '\0');
    const auto put = [&](uint32_t at, const void* data, std::size_t n) { std::memcpy(&b[at], data, n); };
    const auto put32 = [&](uint32_t at, uint32_t value) { put(at, &value, sizeof value); };
    put(0, "ASAV", 4);
    put32(4, 2);
    put32(8, 5);
    put32(12, 1);
    put32(0x14, table);
    put32(0x1C, end);
    put(0x28, L"PHOTO", 10);
    put32(table, end);
    put32(table + 4, json_at);
    put32(table + 8, title_at);
    put32(table + 12, desc_at);
    put(jpeg_at, "JPEG", 4);
    put32(jpeg_at + 4, capacity);
    put32(jpeg_at + 8, static_cast<uint32_t>(jpeg.size()));
    put(jpeg_at + 12, jpeg.data(), jpeg.size());
    if (with_json) {
        char text[400];
        const int n = std::snprintf(
            text, sizeof text,
            "{\"uid\":%llu,\"time\":{\"hour\":15,\"minute\":57,\"second\":46,\"day\":11,\"month\":2,"
            "\"year\":1970},\"creat\":%llu,\"width\":%u,\"height\":%u,\"size\":%u,\"filtering\":0,"
            "\"sign\":1,\"critical\":false}",
            static_cast<unsigned long long>(uid), static_cast<unsigned long long>(creat), width, height,
            static_cast<unsigned>(jpeg.size()));
        put(json_at, "JSON", 4);
        put32(json_at + 4, 0xC00);
        put(json_at + 8, text, static_cast<std::size_t>(n));
    }
    put(title_at, "TITL", 4);
    put32(title_at + 4, 0x100);
    put(desc_at, "DESC", 4);
    put32(desc_at + 4, 0x100);
    put(end - 4, "JEND", 4);
    return b;
}

// A JPEG of `width` x `height` (a gradient), made with WIC.
std::string make_jpeg(IWICImagingFactory* factory, UINT width, UINT height)
{
    ComPtr<IStream> memory;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    if (FAILED(CreateStreamOnHGlobal(nullptr, TRUE, &memory)) ||
        FAILED(factory->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(memory.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(&frame, nullptr)) || FAILED(frame->Initialize(nullptr)) ||
        FAILED(frame->SetSize(width, height)))
        return {};
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    if (FAILED(frame->SetPixelFormat(&format)) || format != GUID_WICPixelFormat24bppBGR)
        return {};
    std::vector<uint8_t> pixels(static_cast<std::size_t>(width) * height * 3u);
    for (UINT y = 0; y < height; ++y) {
        for (UINT x = 0; x < width; ++x) {
            uint8_t* px = &pixels[(static_cast<std::size_t>(y) * width + x) * 3u];
            px[0] = static_cast<uint8_t>(x * 255u / width);
            px[1] = static_cast<uint8_t>(y * 255u / height);
            px[2] = 128;
        }
    }
    if (FAILED(frame->WritePixels(height, width * 3u, static_cast<UINT>(pixels.size()), pixels.data())) ||
        FAILED(frame->Commit()) || FAILED(encoder->Commit()))
        return {};
    STATSTG stat{};
    LARGE_INTEGER zero{};
    if (FAILED(memory->Stat(&stat, STATFLAG_NONAME)) || FAILED(memory->Seek(zero, STREAM_SEEK_SET, nullptr)))
        return {};
    std::string out(static_cast<std::size_t>(stat.cbSize.QuadPart), '\0');
    ULONG got = 0;
    if (FAILED(memory->Read(out.data(), static_cast<ULONG>(out.size()), &got)))
        return {};
    out.resize(got);
    return out;
}

bool save_png(IWICImagingFactory* factory, const std::wstring& path, const Decoded& d)
{
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    if (FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) ||
        FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(&frame, nullptr)) || FAILED(frame->Initialize(nullptr)) ||
        FAILED(frame->SetSize(d.width, d.height)))
        return false;
    WICPixelFormatGUID format = GUID_WICPixelFormat32bppRGBA;
    if (FAILED(frame->SetPixelFormat(&format)))
        return false;
    std::vector<uint8_t> pixels = d.rgba;
    if (format != GUID_WICPixelFormat32bppRGBA) {
        // The encoder wants BGRA: swap.
        for (std::size_t i = 0; i + 3 < pixels.size(); i += 4)
            std::swap(pixels[i], pixels[i + 2]);
    }
    return SUCCEEDED(frame->WritePixels(d.height, d.width * 4, static_cast<UINT>(pixels.size()),
                                        pixels.data())) &&
           SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

// A picture the wallpaper window is painted into, the way VISE's overlay
// draws it (text with GDI, in a typeface near VISE's), to look at.
struct TestCanvas {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;     // opaque
    std::vector<Box> clips;
    const Decoded* photo = nullptr;

    TestCanvas(int width, int height) : w(width), h(height), rgba(static_cast<std::size_t>(width) * height * 4u)
    {
        // The game behind: a dark grey-blue.
        for (std::size_t i = 0; i < rgba.size(); i += 4) {
            rgba[i] = 38;
            rgba[i + 1] = 44;
            rgba[i + 2] = 54;
            rgba[i + 3] = 255;
        }
    }
    Box clip() const
    {
        Box c{0, 0, static_cast<double>(w), static_cast<double>(h)};
        for (const Box& b : clips) {
            const double x0 = std::max(c.x, b.x), y0 = std::max(c.y, b.y);
            const double x1 = std::min(c.x + c.w, b.x + b.w), y1 = std::min(c.y + c.h, b.y + b.h);
            c = {x0, y0, std::max(0.0, x1 - x0), std::max(0.0, y1 - y0)};
        }
        return c;
    }
    void blend(int x, int y, float r, float g, float b, float a)
    {
        if (x < 0 || y < 0 || x >= w || y >= h || a <= 0.0f)
            return;
        uint8_t* p = &rgba[(static_cast<std::size_t>(y) * w + x) * 4u];
        const float c[3] = {r, g, b};
        for (int i = 0; i < 3; ++i)
            p[i] = static_cast<uint8_t>(std::clamp(p[i] * (1.0f - a) + c[i] * 255.0f * a + 0.5f, 0.0f, 255.0f));
    }
    // Every pixel whose middle is in the box (and the clip), corners rounded.
    template <typename Fn>
    void each(const Box& b, float rounding, Fn fn)
    {
        const Box c = clip();
        const int x0 = static_cast<int>(std::ceil(std::max(b.x, c.x) - 0.5));
        const int y0 = static_cast<int>(std::ceil(std::max(b.y, c.y) - 0.5));
        const int x1 = static_cast<int>(std::floor(std::min(b.x + b.w, c.x + c.w) - 0.5));
        const int y1 = static_cast<int>(std::floor(std::min(b.y + b.h, c.y + c.h) - 0.5));
        const double r = std::min<double>({rounding, b.w / 2.0, b.h / 2.0});
        for (int y = y0; y <= y1; ++y) {
            for (int x = x0; x <= x1; ++x) {
                const double px = x + 0.5, py = y + 0.5;
                if (r > 0.0) {
                    const double cx = std::clamp(px, b.x + r, b.x + b.w - r);
                    const double cy = std::clamp(py, b.y + r, b.y + b.h - r);
                    if ((px - cx) * (px - cx) + (py - cy) * (py - cy) > r * r)
                        continue;
                }
                fn(x, y);
            }
        }
    }
    void fill(const Box& b, Rgba c, float rounding)
    {
        each(b, rounding, [&](int x, int y) { blend(x, y, c.r, c.g, c.b, c.a); });
    }
    void outline(const Box& b, Rgba c, float rounding, float t)
    {
        const double r = std::min<double>({rounding, b.w / 2.0, b.h / 2.0});
        if (r > 0.0) {
            // Every pixel whose middle is within t / 2 of the rounded box's edge.
            const Box k = clip();
            const double half = t / 2.0;
            const int x0 = static_cast<int>(std::ceil(std::max(b.x - half, k.x) - 0.5));
            const int y0 = static_cast<int>(std::ceil(std::max(b.y - half, k.y) - 0.5));
            const int x1 = static_cast<int>(std::floor(std::min(b.x + b.w + half, k.x + k.w) - 0.5));
            const int y1 = static_cast<int>(std::floor(std::min(b.y + b.h + half, k.y + k.h) - 0.5));
            for (int y = y0; y <= y1; ++y) {
                for (int x = x0; x <= x1; ++x) {
                    const double qx = std::abs(x + 0.5 - (b.x + b.w / 2.0)) - (b.w / 2.0 - r);
                    const double qy = std::abs(y + 0.5 - (b.y + b.h / 2.0)) - (b.h / 2.0 - r);
                    const double edge = std::hypot(std::max(qx, 0.0), std::max(qy, 0.0)) +
                                        std::min(std::max(qx, qy), 0.0) - r;
                    if (std::abs(edge) <= half)
                        blend(x, y, c.r, c.g, c.b, c.a);
                }
            }
            return;
        }
        // A band of `t` on the box's edge.
        const Box bands[4] = {{b.x - t / 2, b.y - t / 2, b.w + t, t},
                              {b.x - t / 2, b.y + b.h - t / 2, b.w + t, t},
                              {b.x - t / 2, b.y + t / 2, t, b.h - t},
                              {b.x + b.w - t / 2, b.y + t / 2, t, b.h - t}};
        for (const Box& band : bands)
            fill(band, c, 0.0f);
    }
    void line(double x1, double y1, double x2, double y2, Rgba c, float t)
    {
        if (x1 == x2 || y1 == y2) {
            fill({std::min(x1, x2) - (x1 == x2 ? t / 2.0 : 0.0), std::min(y1, y2) - (y1 == y2 ? t / 2.0 : 0.0),
                  std::abs(x2 - x1) + (x1 == x2 ? t : 0.0), std::abs(y2 - y1) + (y1 == y2 ? t : 0.0)},
                 c, 0.0f);
        }
    }
    void image(const Box& b)
    {
        if (!photo || photo->rgba.empty())
            return;
        each(b, 0.0f, [&](int x, int y) {
            const int sx = std::clamp(static_cast<int>((x + 0.5 - b.x) / b.w * photo->width), 0,
                                      static_cast<int>(photo->width) - 1);
            const int sy = std::clamp(static_cast<int>((y + 0.5 - b.y) / b.h * photo->height), 0,
                                      static_cast<int>(photo->height) - 1);
            const uint8_t* s = &photo->rgba[(static_cast<std::size_t>(sy) * photo->width + sx) * 4u];
            blend(x, y, s[0] / 255.0f, s[1] / 255.0f, s[2] / 255.0f, 1.0f);
        });
    }
};

// GDI text for the test canvas: a font of `size` pixels, bold or not.
struct TestText {
    HDC dc = CreateCompatibleDC(nullptr);
    ~TestText() { DeleteDC(dc); }
    HFONT font(float size, int32_t weight)
    {
        return CreateFontW(-static_cast<int>(std::lround(size)), 0, 0, 0,
                           weight == VISE_TEXT_WEIGHT_BOLD ? FW_BOLD
                           : weight == VISE_TEXT_WEIGHT_SEMIBOLD ? FW_SEMIBOLD
                                                                 : FW_NORMAL,
                           FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    }
    void measure(const std::string& s, float size, int32_t weight, float& w, float& h)
    {
        HFONT f = font(size, weight);
        HGDIOBJ old = SelectObject(dc, f);
        const std::wstring text = wide(s);
        SIZE extent{};
        GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &extent);
        SelectObject(dc, old);
        DeleteObject(f);
        w = static_cast<float>(extent.cx);
        h = static_cast<float>(extent.cy);
    }
    void draw(TestCanvas& canvas, double x, double y, const std::string& s, float size, int32_t weight, Rgba c)
    {
        float tw = 0.0f, th = 0.0f;
        measure(s, size, weight, tw, th);
        const int w = static_cast<int>(tw) + 4, h = static_cast<int>(th) + 4;
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof info.bmiHeader;
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        void* bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!bitmap)
            return;
        HGDIOBJ old_bitmap = SelectObject(dc, bitmap);
        std::memset(bits, 0, static_cast<std::size_t>(w) * h * 4u);
        HFONT f = font(size, weight);
        HGDIOBJ old_font = SelectObject(dc, f);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        const std::wstring text = wide(s);
        TextOutW(dc, 0, 0, text.c_str(), static_cast<int>(text.size()));
        GdiFlush();
        const Box clip = canvas.clip();
        const auto* px = static_cast<const uint8_t*>(bits);
        for (int j = 0; j < h; ++j) {
            for (int i = 0; i < w; ++i) {
                const int cx = static_cast<int>(std::lround(x)) + i, cy = static_cast<int>(std::lround(y)) + j;
                if (cx + 0.5 < clip.x || cx + 0.5 > clip.x + clip.w || cy + 0.5 < clip.y || cy + 0.5 > clip.y + clip.h)
                    continue;
                const float cover = px[(static_cast<std::size_t>(j) * w + i) * 4u + 1] / 255.0f;
                canvas.blend(cx, cy, c.r, c.g, c.b, c.a * cover);
            }
        }
        SelectObject(dc, old_font);
        DeleteObject(f);
        SelectObject(dc, old_bitmap);
        DeleteObject(bitmap);
    }
};

Painter test_painter(TestCanvas& canvas, TestText& text, bool with_photo)
{
    Painter paint;
    paint.fill = [&canvas](const Box& b, Rgba c, float r) { canvas.fill(b, c, r); };
    paint.outline = [&canvas](const Box& b, Rgba c, float r, float t) { canvas.outline(b, c, r, t); };
    paint.line = [&canvas](double x1, double y1, double x2, double y2, Rgba c, float t) {
        canvas.line(x1, y1, x2, y2, c, t);
    };
    paint.text = [&canvas, &text](double x, double y, const std::string& s, float size, int32_t weight, Rgba c) {
        text.draw(canvas, x, y, s, size, weight, c);
    };
    paint.measure = [&text](const std::string& s, float size, int32_t weight, float& w, float& h) {
        text.measure(s, size, weight, w, h);
    };
    paint.photo = [&canvas, with_photo](const Box& b) {
        if (!with_photo || !canvas.photo)
            return false;
        canvas.image(b);
        return true;
    };
    paint.clip = [&canvas](const Box& b) { canvas.clips.push_back(b); };
    paint.unclip = [&canvas] {
        if (!canvas.clips.empty())
            canvas.clips.pop_back();
    };
    return paint;
}

bool inside(const Box& inner, const Box& outer, double slack = 0.5)
{
    return inner.x >= outer.x - slack && inner.y >= outer.y - slack &&
           inner.x + inner.w <= outer.x + outer.w + slack && inner.y + inner.h <= outer.y + outer.h + slack;
}

bool close_to(double a, double b, double within)
{
    return std::abs(a - b) <= within;
}

// Asks GetForegroundWindow through this program's import table each time, as
// vodka.exe does.
__declspec(noinline) HWND ask_foreground()
{
    return GetForegroundWindow();
}

// (2.1.1) GetAsyncKeyState, asked through this program's entry, as vodka.exe does.
__declspec(noinline) SHORT ask_key(int vk)
{
    return GetAsyncKeyState(vk);
}

// A keyboard for the test: the keys down on it.
std::vector<int> g_fake_keys;

SHORT WINAPI fake_key_state(int vk)
{
    return std::find(g_fake_keys.begin(), g_fake_keys.end(), vk) != g_fake_keys.end() ? static_cast<SHORT>(0x8001)
                                                                                      : SHORT{0};
}

// Asks XInputGetState through this program's import table, as vodka.exe does.
__declspec(noinline) DWORD ask_pad(DWORD index, XINPUT_STATE* state)
{
    return XInputGetState(index, state);
}

// A controller of the test's, in slot 0 only: these buttons, right stick
// across, left stick across and left trigger.
WORD g_fake_buttons = 0;
SHORT g_fake_rx = 0;
SHORT g_fake_lx = 0;
BYTE g_fake_lt = 0;
DWORD g_fake_packet = 7;

DWORD WINAPI fake_xinput(DWORD index, XINPUT_STATE* state)
{
    if (index != 0 || !state)
        return ERROR_DEVICE_NOT_CONNECTED;
    *state = XINPUT_STATE{};
    state->dwPacketNumber = g_fake_packet;
    state->Gamepad.wButtons = g_fake_buttons;
    state->Gamepad.sThumbRX = g_fake_rx;
    state->Gamepad.sThumbLX = g_fake_lx;
    state->Gamepad.bLeftTrigger = g_fake_lt;
    return ERROR_SUCCESS;
}

// VISE's stand-in's vise_xinput_get_suppress_mask, for the test: the buttons
// its menu keeps.
uint32_t g_fake_mask = 0;

uint32_t __cdecl fake_mask()
{
    return g_fake_mask;
}

void remove_folder(const std::wstring& folder)
{
    WIN32_FIND_DATAW found{};
    HANDLE search = FindFirstFileW((folder + L"\\*").c_str(), &found);
    if (search != INVALID_HANDLE_VALUE) {
        do {
            const std::wstring name = found.cFileName;
            if (name == L"." || name == L"..")
                continue;
            if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                remove_folder(folder + L"\\" + name);
            else
                DeleteFileW((folder + L"\\" + name).c_str());
        } while (FindNextFileW(search, &found));
        FindClose(search);
    }
    RemoveDirectoryW(folder.c_str());
}

} // namespace

int wmain(int argc, wchar_t** argv)
{
    // --settings <folder>: reads (and brings up to date) <folder>\FramedVI.ini
    // as the plugin does at start, and prints its keys; for a copy of a real file.
    if (argc == 3 && std::wstring(argv[1]) == L"--settings") {
        const Settings read = load_settings(argv[2]);
        std::printf("keys %s\n", keys_text(read.keys).c_str());
        return 0;
    }
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring folder = std::wstring(temp) + L"framedvi-test-" + std::to_wstring(GetCurrentProcessId());
    const std::wstring gallery = folder + L"\\storage";
    make_folders(gallery);

    const uint64_t base = 133800000000000000ull;

    // 2. The camera's photos, as the game keeps them.
    check(gallery_uid(L"GA412_123456789") == 123456789ull && gallery_uid(L"ga812_1") == 1 &&
              !gallery_uid(L"GA_1") && !gallery_uid(L"GA412_") && !gallery_uid(L"GA412_12x") &&
              !gallery_uid(L"GB412_1") && !gallery_uid(L"GA412_1.part"),
          "gallery file names");
    check(json_number("{\"uid\":7,\"creat\":1797496709,\"w\":1}", "creat") == 1797496709ull &&
              !json_number("{\"creat\":\"x\"}", "creat") && !json_number("{}", "creat"),
          "numbers from a photo's JSON");
    const std::string not_decoded = "\xFF\xD8\xFF\xE0 (not decoded here)";
    const uint64_t t0 = 1797496709ull;   // 17 Dec 2026
    touch(gallery + L"\\GA412_100", base, gallery_file(not_decoded, 100, t0 + 100, 960, 536));
    touch(gallery + L"\\GA812_100", base, gallery_file(not_decoded, 100, t0 + 100, 536, 536));
    // Written long ago: when it was taken ("creat") counts, not the file's time.
    touch(gallery + L"\\GA412_200", base, gallery_file(not_decoded, 200, t0 + 200, 960, 536));
    // No JSON: the file's time.
    touch(gallery + L"\\GA412_300", ticks(t0 + 150), gallery_file(not_decoded, 300, 0, 960, 536, false));
    // A tall size keeps more of the phone's screen.
    touch(gallery + L"\\GA412_600", base, gallery_file(not_decoded, 600, t0 + 50, 960, 536));
    touch(gallery + L"\\GA212_600", base, gallery_file(not_decoded, 600, t0 + 50, 536, 960));
    // Not photos.
    touch(gallery + L"\\GA412_400", base, "not a photo");
    touch(gallery + L"\\GA412_500.part", base, gallery_file(not_decoded, 500, t0 + 500, 960, 536));
    touch(gallery + L"\\GAX_700", base, gallery_file(not_decoded, 700, t0 + 700, 960, 536));
    std::string cut = gallery_file(not_decoded, 800, t0 + 800, 960, 536);
    cut.resize(0x400);   // cut short: the JPEG's room is not all there
    touch(gallery + L"\\GA412_800", base, cut);
    Settings only_camera;
    only_camera.gallery = gallery;
    const auto camera = camera_photos(only_camera);
    std::string names;
    for (const auto& c : camera)
        names += utf8(c.name) + " ";
    check(names == "camera:200 camera:300 camera:100 camera:600 ",
          "camera photos: one per uid, newest first by when taken");
    check(camera.size() == 4 && camera[0].camera && camera[0].stamp == ticks(t0 + 200) &&
              camera[1].stamp == ticks(t0 + 150),
          "stamps: the JSON's creat, else the file's time");
    check(camera.size() == 4 && camera[2].path == gallery + L"\\GA812_100" && camera[2].width == 536,
          "of 960x536 and 536x536 the square one is used (the wide one is it with blurred sides)");
    check(camera.size() == 4 && camera[3].path == gallery + L"\\GA212_600",
          "a tall size is used when there is one");
    check(camera.size() == 4 && tip_name(camera[0]).rfind("camera photo, ", 0) == 0,
          "a tip names a camera photo by when it was taken");

    // 3. State and settings.
    State saved;
    saved.current = L"photo-\u00e9.png";
    saved.current_stamp = base + 7;
    saved.own_key = 0xC58E8A5D46542B25ull;
    check(save_state(folder, saved), "state saves");
    const State loaded = load_state(folder);
    check(loaded.current == saved.current && loaded.current_stamp == saved.current_stamp &&
              loaded.own_key == saved.own_key,
          "state reads back (non-ASCII name too)");
    const auto state_text = read_file(folder + L"\\state.ini", 64 * 1024);
    check(state_text && state_text->find("newest_stamp") == std::string::npos &&
              state_text->find("tile") == std::string::npos,
          "state.ini has no newest_stamp (the tile's) since 1.7.0");
    State part = saved;
    part.zoom = 2.5;
    part.x = -0.3;
    part.y = 1.0;
    check(save_state(folder, part), "state with a part saves");
    const State part_loaded = load_state(folder);
    check(std::abs(part_loaded.zoom - 2.5) < 1e-6 && std::abs(part_loaded.x + 0.3) < 1e-6 &&
              std::abs(part_loaded.y - 1.0) < 1e-6 && part_loaded.current == saved.current,
          "the part shown reads back");
    write_file(folder + L"\\state.ini", "current=x\r\nzoom=99\r\nx=nan\r\ny=-7\r\n");
    const State odd = load_state(folder);
    check(odd.zoom == kMaxZoom && odd.x == 0.0 && odd.y == -1.0, "a part out of range is brought back in");
    check(save_state(folder, saved), "state saves again");
    // The lock screen's photo and the screen chosen (1.8.0) read back.
    {
        State lock_state = saved;
        lock_state.lock = L"camera:987654321";
        lock_state.lock_stamp = 1234;
        lock_state.lock_zoom = 1.75;
        lock_state.lock_x = -0.5;
        lock_state.lock_y = 0.25;
        lock_state.target = kBothScreens;
        check(save_state(folder, lock_state), "state with the lock screen's photo saves");
        const State back = load_state(folder);
        check(back.lock == lock_state.lock && back.lock_stamp == 1234 && close_to(back.lock_zoom, 1.75, 1e-6) &&
                  close_to(back.lock_x, -0.5, 1e-6) && close_to(back.lock_y, 0.25, 1e-6) &&
                  back.target == kBothScreens && back.current == lock_state.current &&
                  close_to(back.zoom, lock_state.zoom, 1e-6),
              "the lock screen's photo, its part and the screen chosen read back");
        write_file(folder + L"\\state.ini", "current=x\r\ntarget=LOCK\r\n");
        const State lock_only = load_state(folder);
        check(lock_only.target == kLockScreen && lock_only.lock.empty() && lock_only.lock_zoom == 1.0,
              "target is read in any case");
        write_file(folder + L"\\state.ini", "current=x\r\ntarget=everywhere\r\nlock_zoom=50\r\nlock_x=nan\r\n");
        const State odd_target = load_state(folder);
        check(odd_target.target == kHomeScreen && odd_target.lock_zoom == kMaxZoom && odd_target.lock_x == 0.0,
              "an unknown screen is the home screen; the lock screen's part out of range is brought back in");
        check(save_state(folder, saved), "state saves again");
        const auto plain = read_file(folder + L"\\state.ini", 64 * 1024);
        check(plain && plain->find("lock") == std::string::npos && plain->find("target") == std::string::npos &&
                  plain->find("dim") == std::string::npos,
              "with no lock screen photo, the home screen chosen and no darkness, state.ini is as 1.7.0 wrote it");
        const State plain_back = load_state(folder);
        check(plain_back.dim == 0.0 && close_to(plain_back.lock_dim, kLockDim, 1e-6),
              "without darkness lines: the home screen's photo as it is, the lock screen's 30 %");
        // The darkness (1.8.0) reads back, each screen's.
        State dark = saved;
        dark.dim = 0.45;
        dark.lock = L"camera:5001";
        dark.lock_dim = 0.6;
        check(save_state(folder, dark), "state with the darkness saves");
        const auto dark_text = read_file(folder + L"\\state.ini", 64 * 1024);
        const State dark_back = load_state(folder);
        check(dark_text && dark_text->find("dim=0.45\r\n") != std::string::npos &&
                  dark_text->find("lock_dim=0.60\r\n") != std::string::npos && close_to(dark_back.dim, 0.45, 1e-6) &&
                  close_to(dark_back.lock_dim, 0.6, 1e-6),
              "the darkness of both screens reads back (dim=0.45, lock_dim=0.60)");
        dark.lock_dim = 0.0;
        check(save_state(folder, dark) && load_state(folder).lock_dim == 0.0,
              "a lock screen with no darkness at all reads back as none (not 30 %)");
        write_file(folder + L"\\state.ini", "current=x\r\ndim=3\r\nlock_dim=-1\r\n");
        const State odd_dim = load_state(folder);
        check(odd_dim.dim == kMaxDim && odd_dim.lock_dim == 0.0, "darkness out of range is brought back in (0 to 80 %)");
        check(save_state(folder, saved), "state saves again");
    }
    // The darkness (1.8.0): a photo darkened as black that strong over it.
    {
        std::vector<uint8_t> px = {200, 100, 0, 255, 255, 255, 255, 77};
        darken(px, 0.3);
        check(px == std::vector<uint8_t>{140, 70, 0, 255, 179, 179, 179, 77}, "darken: colours times 0.7, alpha kept");
        std::vector<uint8_t> same = {200, 100, 0, 255};
        darken(same, 0.0);
        check(same == std::vector<uint8_t>{200, 100, 0, 255}, "darken by 0 changes nothing");
        check(dim_text(0.3) == "30%" && dim_text(0.0) == "0%" && dim_text(kMaxDim) == "80%" && dim_text(0.296) == "30%",
              "the bar says the darkness in whole percent");
        check(close_to(dim_by_wheel(0.3, 1.0), 0.35, 1e-9) && close_to(dim_by_wheel(0.3, -2.0), 0.2, 1e-9) &&
                  dim_by_wheel(0.78, 1.0) == kMaxDim && dim_by_wheel(0.02, -1.0) == 0.0,
              "the wheel on a bar: 5 % a notch, kept within 0 to 80 %");
        check(trigger_past(0) == 0.0 && trigger_past(XINPUT_GAMEPAD_TRIGGER_THRESHOLD) == 0.0 &&
                  trigger_past(255) == 1.0 && trigger_past(143) > 0.49 && trigger_past(143) < 0.51,
              "a trigger past its dead zone, 0 to 1");
    }
    // The lock screen's part (1.8.0): part_of_box undoes crop_part; with both
    // screens the lock screen shows the middle of the home screen's part.
    {
        bool round_trip = true;
        for (const PartState s : {PartState{1.0, 0.0, 0.0}, PartState{1.4, 0.35, -0.2}, PartState{2.5, -1.0, 1.0},
                                  PartState{1.0, 1.0, 0.0}, PartState{4.0, 0.7, 0.9}}) {
            for (const double aspect : {0.64, kLockAspect}) {
                for (const double w : {960.0, 1920.0}) {
                    const double h = w == 960.0 ? 536.0 : 1080.0;
                    const Box b = crop_part(w, h, aspect, s.zoom, s.x, s.y);
                    const PartState back = part_of_box(w, h, aspect, b);
                    const Box again = crop_part(w, h, aspect, back.zoom, back.x, back.y);
                    round_trip = round_trip && again.x == b.x && again.y == b.y && again.w == b.w && again.h == b.h;
                }
            }
        }
        check(round_trip, "part_of_box gives back the part crop_part cut");
        bool middles = true;
        for (const PartState home : {PartState{1.0, 0.0, 0.0}, PartState{1.4, 0.35, -0.2}, PartState{3.0, -1.0, 1.0},
                                     PartState{1.0, -1.0, 0.0}, PartState{2.0, 1.0, -1.0}}) {
            const Box h = crop_part(960, 536, 0.64, home.zoom, home.x, home.y);
            const PartState lock = lock_part_from_home(960, 536, 0.64, home);
            const Box l = crop_part(960, 536, kLockAspect, lock.zoom, lock.x, lock.y);
            middles = middles && l.h == h.h && close_to(l.w / l.h, kLockAspect, 0.005) &&
                      close_to(l.x + l.w / 2.0, h.x + h.w / 2.0, 1.0) && l.y == h.y && l.x >= h.x &&
                      l.x + l.w <= h.x + h.w;
        }
        check(middles, "both screens: the lock screen shows the middle of the home screen's part, as tall");
        const PartState fitted = lock_part_from_home(960, 536, 0.64, PartState{});
        check(fitted.zoom == 1.0 && close_to(fitted.x, 0.0, 0.01) && fitted.y == 0.0,
              "both screens, the photo fitted: the lock screen's fitted too");
        check(target_aspect(kLockScreen, 0.64) == kLockAspect && target_aspect(kHomeScreen, 0.64) == 0.64 &&
                  target_aspect(kBothScreens, 0.64) == 0.64 && close_to(kLockAspect, 0.5721, 0.0001),
              "the outline's shape: the lock screen's own (690 x 1206), else the home screen's");
    }
    // What the lock screen's script says (1.8.0).
    {
        const std::string hello = "{\"version\":\"1.2.0\",\"wallpaper\":1}";
        const std::string spaced = "{ \"wallpaper\" : 1 , \"version\" : \"1.2.0\" }";
        const std::string old_hello = "{\"version\":\"1.1.0\"}";
        check(json_double(hello, "wallpaper") == 1.0 && json_string(hello, "version") == std::string("1.2.0") &&
                  json_double(spaced, "wallpaper") == 1.0 && json_string(spaced, "version") == std::string("1.2.0") &&
                  !json_double(old_hello, "wallpaper") && json_string(old_hello, "version") == std::string("1.1.0") &&
                  !json_double("", "wallpaper") && !json_double("{\"wallpaper\":\"yes\"}", "wallpaper") &&
                  !json_string("{\"version\":\"1.\\u0032\"}", "version"),
              "a hello: its version, and whether it can show a photo");
        check(json_bool("{\"lock_screen\":true}", "lock_screen") == true &&
                  json_bool("{\"lock_screen\": false}", "lock_screen") == false &&
                  !json_bool("{\"lock_screen\":1}", "lock_screen") && !json_bool("{}", "lock_screen") &&
                  !json_bool("{\"x\":\"lock_screen\"}", "lock_screen"),
              "its settings: the lock screen on or off");
    }
    // The settings 1.2.0 to 1.6.0 had for the Wallpaper tile, or their notes.
    const auto has_tile = [](const std::string& text) {
        for (const char* part : {"camera=", "pictures=", "; camera:", "; pictures:"}) {
            if (text.rfind(part, 0) == 0 || text.find(std::string("\n") + part) != std::string::npos)
                return true;
        }
        return false;
    };
    const Settings settings = load_settings(folder);
    const auto ini = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
    check(ini && *ini == new_settings() &&
              !has_tile(*ini) &&
              ini->find(kTipsLine) != std::string::npos,
          "default settings file written (no camera or pictures since 1.7.0)");
    check(settings.gallery == gallery_folder() && std::abs(settings.aspect - 0.64) < 1e-9 &&
              settings.max_height == 1280 && settings.tips,
          "default settings");
    write_file(folder + L"\\FramedVI.ini",
               "camera=0\r\npictures=D:\\pics\\\r\naspect=0.5625\nmax_height=9999\ntips=0\n");
    const Settings custom = load_settings(folder);
    check(std::abs(custom.aspect - 0.5625) < 1e-9 && custom.max_height == 2048 && !custom.tips,
          "custom settings");
    const auto default_keys = [](const Settings& s) {
        const uint32_t want[kEditorKeys] = {VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN, 0, 0, 'F', VK_SPACE, 'R'};
        const char* const label[kEditorKeys] = {"Left", "Right", "Up", "Down", "", "", "F", "Space", "R"};
        for (int k = 0; k < kEditorKeys; ++k) {
            if (s.keys.editor[k] != want[k] || s.keys.labels[k] != label[k])
                return false;
        }
        return true;
    };
    check(custom.keys.gallery == 'P' && custom.keys.gallery_name == "P" && default_keys(custom),
          "gallery_key P and the window's keys Left Right Up Down U O F Space R unless set");
    const auto upgraded = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
    check(upgraded && upgraded->rfind("aspect=0.5625\n", 0) == 0 && upgraded->find("tips=0") != std::string::npos &&
              !has_tile(*upgraded) &&
              upgraded->find("\r\ngallery_key=P\r\n") != std::string::npos &&
              upgraded->find("\r\nmove_left_key=Left\r\n") != std::string::npos &&
              upgraded->find("\r\nset_key=Space\r\ncancel_key=R\r\n") != std::string::npos &&
              upgraded->find("adjust") == std::string::npos,
          "a settings file of 1.2.0 gets the new settings added, its own kept, camera and pictures gone");
    // gallery_key's block as 1.6.0 to 2.0.3 wrote it (the camera's photos
    // alone), and as 1.4.0 to 1.5.2 did (P set the photo in the window too).
    const std::string gallery203 = std::string("\r\n") + kGalleryComment203 + "gallery_key=P\r\n";
    std::string gallery140 = gallery203;
    gallery140.replace(gallery140.find(kGalleryLine), std::strlen(kGalleryLine), kGalleryLine140);
    // What 1.3.0 wrote: its gallery_key comment and adjust go, the window's keys come in their place.
    for (const char* adjust : {"adjust=1\r\n", "adjust=0\r\n"}) {
        const std::string v130 = std::string(kDefaultSettings160) + "\r\n" + kGallerySettings130 + "gallery_key=P\r\n" +
                                 kAdjustSettings130 + adjust;
        write_file(folder + L"\\FramedVI.ini", v130);
        const Settings from130 = load_settings(folder);
        const auto text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        check(text && *text == new_settings() &&
                  default_keys(from130),
              "a settings file of 1.3.0 is brought up to date (as a new one would be written)");
        const Settings again = load_settings(folder);
        const auto text2 = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        check(text2 && *text2 == *text && default_keys(again), "and stays so");
    }
    // What 1.4.0 wrote: its keys (4 6 8 2 7 9 5) become the ones of now.
    {
        const std::string v140 = std::string(kDefaultSettings160) + gallery140 + kEditorSettings140;
        write_file(folder + L"\\FramedVI.ini", v140);
        const Settings from140 = load_settings(folder);
        const auto text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        check(text && *text == new_settings() &&
                  default_keys(from140),
              "a settings file of 1.4.0 gets this version's keys");
        // One whose keys were changed keeps them, and its comment; it gets
        // gallery_key's comment of now and set_key.
        std::string mine = v140;
        mine.replace(mine.find("move_left_key=4"), std::strlen("move_left_key=4"), "move_left_key=Q");
        write_file(folder + L"\\FramedVI.ini", mine);
        const Settings kept = load_settings(folder);
        const auto kept_text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        std::string want = mine;
        want.replace(0, std::strlen(kDefaultSettings160), kDefaultSettings);
        want.replace(want.find(gallery140), gallery140.size(), kGallerySettings);
        want.insert(want.find("\r\ncancel_key=") + 2, "set_key=Space\r\n");
        want += std::string(kLockSettings) + kImportedSettings;
        check(kept_text && *kept_text == want && kept.keys.editor[kLeft] == 'Q' && kept.keys.editor[kRight] == '6' &&
                  kept.keys.editor[kSet] == VK_SPACE,
              "a 1.4.0 file with a key changed keeps its keys, and gets set_key (Space) above cancel_key");
    }
    // What 1.4.1 to 1.5.2 wrote (J L I K, Ö, N): the keys and comments of now.
    {
        const std::string v141 = std::string(kDefaultSettings160) + gallery140 + kEditorSettings141;
        write_file(folder + L"\\FramedVI.ini", v141);
        const Settings from141 = load_settings(folder);
        const auto text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        check(text && *text == new_settings() &&
                  default_keys(from141),
              "a settings file of 1.4.1 to 1.5.2 gets the arrows, F, Space and R, and no zoom keys, as a new one "
              "has");
        std::string again = *text;
        check(!upgrade_settings(again), "and needs no upgrade after that");
        // Another key changed (here by the pause menu's page): kept, the arrows come.
        const std::string fit_changed = modsettings::set_lines(v141, {{"fit_key", "M"}});
        std::string upgraded_fit = fit_changed;
        check(upgrade_settings(upgraded_fit) && upgraded_fit.find(keys_comment(kEditorSettings)) != std::string::npos &&
                  upgraded_fit.find(keys_comment(kEditorSettings141)) == std::string::npos &&
                  lookup(parse_pairs(upgraded_fit), L"fit_key") == L"M" &&
                  lookup(parse_pairs(upgraded_fit), L"move_up_key") == L"Up" &&
                  lookup(parse_pairs(upgraded_fit), L"move_left_key") == L"Left" &&
                  lookup(parse_pairs(upgraded_fit), L"cancel_key") == L"R" &&
                  lookup(parse_pairs(upgraded_fit), L"set_key") == L"Space",
              "a 1.4.1 file with fit_key changed keeps it and gets the arrows, Space and R");
        // A move key changed: all four stay as they are; only the comment changes.
        const std::string move_changed = modsettings::set_lines(v141, {{"move_left_key", "H"}});
        std::string upgraded_move = move_changed;
        check(upgrade_settings(upgraded_move) && upgraded_move.find(keys_comment(kEditorSettings)) != std::string::npos &&
                  lookup(parse_pairs(upgraded_move), L"move_left_key") == L"H" &&
                  lookup(parse_pairs(upgraded_move), L"move_right_key") == L"L" &&
                  lookup(parse_pairs(upgraded_move), L"move_down_key") == L"K" &&
                  lookup(parse_pairs(upgraded_move), L"fit_key") == L"F",
              "a 1.4.1 file with a move key changed keeps all four (and gets F to fit)");
        // A zoom key changed: kept; the other, still U or O, goes.
        std::string zoom_changed = modsettings::set_lines(v141, {{"zoom_out_key", "Z"}});
        check(upgrade_settings(zoom_changed) && lookup(parse_pairs(zoom_changed), L"zoom_out_key") == L"Z" &&
                  zoom_changed.find("\r\nzoom_in_key=\r\n") != std::string::npos &&
                  lookup(parse_pairs(zoom_changed), L"move_left_key") == L"Left",
              "a 1.4.1 file with zoom_out_key changed keeps it; zoom_in_key (O) is emptied");
        // A key of now named by another setting: the old one stays.
        std::string taken = modsettings::set_lines(v141, {{"gallery_key", "F"}, {"zoom_in_key", "R"}});
        check(upgrade_settings(taken) && lookup(parse_pairs(taken), L"fit_key") == L"\u00D6" &&
                  lookup(parse_pairs(taken), L"cancel_key") == L"N" &&
                  lookup(parse_pairs(taken), L"move_left_key") == L"Left" &&
                  lookup(parse_pairs(taken), L"set_key") == L"Space",
              "a 1.4.1 file naming F or R for another key keeps O-umlaut or N");
        // Saved with LF line ends (not as the plugin writes it: its comments
        // are not found, so its keys stay): set_key comes, with LF too.
        std::string lf = v141;
        for (auto at = lf.find("\r\n"); at != std::string::npos; at = lf.find("\r\n", at))
            lf.erase(at, 1);
        check(upgrade_settings(lf) && lf.find('\r') == std::string::npos &&
                  lf.find("\nset_key=Space\ncancel_key=N\n") != std::string::npos &&
                  lookup(parse_pairs(lf), L"set_key") == L"Space",
              "a file with LF line ends: set_key with LF too");
        // From 1.6.0 on J L I K are a choice like any other.
        std::string chosen = modsettings::set_lines(new_settings(),
                                                    {{"move_left_key", "J"},
                                                     {"move_right_key", "L"},
                                                     {"move_up_key", "I"},
                                                     {"move_down_key", "K"}});
        check(!upgrade_settings(chosen) && lookup(parse_pairs(chosen), L"move_left_key") == L"J",
              "J L I K chosen in a file of now stay");
    }
    // What 1.6.0 wrote (as a player's file is): camera and pictures go, with
    // their comments, and tips gets its comment of now; the rest stays.
    {
        const std::string v160 = std::string(kDefaultSettings160) + gallery203 + kEditorSettings;
        write_file(folder + L"\\FramedVI.ini", v160);
        const Settings from160 = load_settings(folder);
        const auto text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        check(text && *text == new_settings() &&
                  default_keys(from160) && from160.tips,
              "a settings file of 1.6.0 loses camera and pictures and gets the tips comment of now");
        std::string again = *text;
        check(!upgrade_settings(again), "and needs no upgrade after that");
        std::string mine = modsettings::set_lines(
            v160, {{"camera", "0"}, {"pictures", "D:\\pics"}, {"tips", "0"}, {"fit_key", "M"}});
        check(has_tile(mine) && upgrade_settings(mine) && !has_tile(mine) &&
                  mine.find(kTipsLine) != std::string::npos &&
                  lookup(parse_pairs(mine), L"tips") == L"0" && lookup(parse_pairs(mine), L"fit_key") == L"M",
              "camera and pictures go whatever they said; tips and the keys keep their own");
    }
    // The lock screen's settings (lock_screen 2.0.0, lock_screen_photo
    // 1.8.0): at the end of a file of 1.7.0, on unless they say 0.
    {
        const std::string v170 = std::string(kDefaultSettings) + gallery203 + kEditorSettings;
        const std::string now = new_settings();
        write_file(folder + L"\\FramedVI.ini", v170);
        const Settings from170 = load_settings(folder);
        const auto text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        check(text && *text == now && from170.lock_photo && from170.lock_screen && default_keys(from170),
              "a settings file of 1.7.0 gets lock_screen and lock_screen_photo at the end, as a new one has");
        check(now.find("cancel_key=R\r\n\r\n; lock_screen:") != std::string::npos &&
                  now.find("\r\nlock_screen=1\r\n\r\n; lock_screen_photo:") != std::string::npos &&
                  now.find("\r\nlock_screen_photo=1\r\n\r\n; imported_photos:") != std::string::npos &&
                  now.find("\r\nimported_photos=1\r\n\r\n; imported_folder:") != std::string::npos &&
                  now.rfind("\r\nimported_folder=\r\n") == now.size() - std::strlen("\r\nimported_folder=\r\n"),
              "lock_screen, lock_screen_photo, imported_photos, imported_folder, a blank line before each");
        // 1.8.0's file: lock_screen before lock_screen_photo, whose comment
        // is now's (no "with Phone Lock Screen"); a photo turned off stays off.
        for (const char* photo : {"lock_screen_photo=1\r\n", "lock_screen_photo=0\r\n"}) {
            const std::string v180 = v170 + "\r\n" + kLockPhotoComment180 + photo;
            std::string up = v180;
            const std::string want = modsettings::set_lines(now, {{"lock_screen_photo", photo[18] == '0' ? "0" : "1"}});
            check(upgrade_settings(up) && up == want && up.find("Phone Lock Screen") == std::string::npos,
                  "a settings file of 1.8.0 gets lock_screen before lock_screen_photo and now's comment");
            std::string again = up;
            check(!upgrade_settings(again), "and 2.0.0's needs no upgrade");
        }
        {
            // 1.8.0's with lock_screen_photo's comment changed: lock_screen
            // still goes before its line.
            std::string mine = v170 + "\r\n; my note\r\nlock_screen_photo=0\r\n";
            check(upgrade_settings(mine) &&
                      mine.find("; my note\r\n; lock_screen:") != std::string::npos &&
                      mine.find("lock_screen=1\r\n\r\nlock_screen_photo=0\r\n") != std::string::npos,
                  "lock_screen before a lock_screen_photo line whose comment is the player's");
            std::string lone = "tips=1\r\nlock_screen=0\r\n";
            check(upgrade_settings(lone) && lookup(parse_pairs(lone), L"lock_screen") == L"0" &&
                      lookup(parse_pairs(lone), L"lock_screen_photo") == L"1",
                  "a file with lock_screen alone keeps it and gets the rest");
        }
        {
            const std::string off = modsettings::set_lines(now, {{"lock_screen", "0"}});
            write_file(folder + L"\\FramedVI.ini", off);
            const Settings screen_off = load_settings(folder);
            const auto off_text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
            check(!screen_off.lock_screen && screen_off.lock_photo && off_text && *off_text == off,
                  "lock_screen=0: the lock screen off, and the file stays");
        }
        std::string again = *text;
        check(!upgrade_settings(again), "and needs no upgrade after that");
        const std::string off = modsettings::set_lines(now, {{"lock_screen_photo", "0"}});
        write_file(folder + L"\\FramedVI.ini", off);
        const Settings lock_off = load_settings(folder);
        const auto off_text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
        check(!lock_off.lock_photo && off_text && *off_text == off, "lock_screen_photo=0: off, and the file stays");
        std::string lf = v170;
        for (auto at = lf.find("\r\n"); at != std::string::npos; at = lf.find("\r\n", at))
            lf.erase(at, 1);
        check(upgrade_settings(lf) && lf.find('\r') == std::string::npos &&
                  lf.find("cancel_key=R\n\n; lock_screen:") != std::string::npos &&
                  lf.find("\nlock_screen=1\n\n; lock_screen_photo:") != std::string::npos &&
                  lf.find("\nlock_screen_photo=1\n") != std::string::npos,
              "a file with LF line ends: lock_screen and lock_screen_photo with LF too");
        std::string lf180 = v170 + "\r\n" + kLockPhotoComment180 + "lock_screen_photo=1\r\n";
        for (auto at = lf180.find("\r\n"); at != std::string::npos; at = lf180.find("\r\n", at))
            lf180.erase(at, 1);
        check(upgrade_settings(lf180) && lf180.find('\r') == std::string::npos &&
                  lf180.find("cancel_key=R\n\n; lock_screen:") != std::string::npos &&
                  lf180.find("\nlock_screen=1\n\n; lock_screen_photo: the wallpaper window") != std::string::npos,
              "1.8.0's file with LF line ends: lock_screen and the new comment with LF too");
        // (2.1.0) What 2.0.0 to 2.0.3 wrote: gallery_key's comment of now, and
        // the Imported Photos album's settings at the end.
        {
            const std::string v203 = v170 + kLockSettings;
            write_file(folder + L"\\FramedVI.ini", v203);
            const Settings from203 = load_settings(folder);
            const auto text203 = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
            check(text203 && *text203 == now && from203.imported && from203.imported_folder.empty() &&
                      default_keys(from203),
                  "a settings file of 2.0.3 becomes as a new one is: imported_photos on, imported_folder empty");
            const std::string mine = modsettings::set_lines(v203, {{"gallery_key", "O"}, {"tips", "0"}, {"lock_screen", "0"}});
            std::string mine_up = mine;
            check(upgrade_settings(mine_up) &&
                      mine_up == modsettings::set_lines(now, {{"gallery_key", "O"}, {"tips", "0"}, {"lock_screen", "0"}}),
                  "one with settings changed keeps them");
            std::string lf203 = v203;
            for (auto at = lf203.find("\r\n"); at != std::string::npos; at = lf203.find("\r\n", at))
                lf203.erase(at, 1);
            std::string want_lf = now;
            for (auto at = want_lf.find("\r\n"); at != std::string::npos; at = want_lf.find("\r\n", at))
                want_lf.erase(at, 1);
            check(upgrade_settings(lf203) && lf203 == want_lf, "with LF line ends: all of it with LF");
            const std::string own = modsettings::set_lines(now, {{"imported_photos", "0"}, {"imported_folder", "D:\\My = pics"}});
            write_file(folder + L"\\FramedVI.ini", own);
            const Settings own_folder = load_settings(folder);
            const auto own_text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
            check(!own_folder.imported && own_folder.imported_folder == L"D:\\My = pics" && own_text && *own_text == own,
                  "imported_photos=0 and a folder of the player's: read, and the file stays");
            std::string alone = v203 + "imported_photos=0\r\n";
            check(upgrade_settings(alone) && lookup(parse_pairs(alone), L"imported_photos") == L"0" &&
                      alone.find("\r\n; imported_folder:") != std::string::npos,
                  "a file with imported_photos alone keeps it and gets imported_folder");
            std::string folder_alone = v203 + "imported_folder=E:\\p\r\n";
            check(upgrade_settings(folder_alone) && lookup(parse_pairs(folder_alone), L"imported_folder") == L"E:\\p" &&
                      lookup(parse_pairs(folder_alone), L"imported_photos") == L"1",
                  "and one with imported_folder alone gets imported_photos");
        }
        std::string short_file = "tips=0";
        check(upgrade_settings(short_file) && short_file.rfind("tips=0\r\n", 0) == 0 &&
                  lookup(parse_pairs(short_file), L"lock_screen_photo") == L"1" &&
                  lookup(parse_pairs(short_file), L"lock_screen") == L"1" &&
                  lookup(parse_pairs(short_file), L"gallery_key") == L"P",
              "a file without gallery_key gets lock_screen and lock_screen_photo with the rest");
        std::string no_end = v170.substr(0, v170.size() - 2);   // cancel_key=R without its line end
        check(upgrade_settings(no_end) && no_end.find("cancel_key=R\r\n\r\n; lock_screen:") != std::string::npos,
              "a file ending without a line end: lock_screen after one");
        // As Manage Mods reads them: On/Off switches (their notes name no
        // numbers), and their notes say nothing of when the file is read.
        for (const char* comment : {kLockScreenComment, kLockPhotoComment, kImportedComment}) {
            std::string notes = comment;
            for (auto& c : notes)
                c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
            bool plain_notes = notes.find_first_of("0123456789") == std::string::npos;
            for (const char* word : {"no restart", "read again", "reload", "at once", "without restart",
                                     "while playing", "while you play", "restart", "at game start", "at start",
                                     "when the game starts", "next start", "game starts again"})
                plain_notes = plain_notes && notes.find(word) == std::string::npos;
            check(plain_notes, "the switches' notes (lock_screen, lock_screen_photo, imported_photos): no numbers, no "
                               "word of when the file is read");
        }
    }
    // 1.3.0's file with its comment changed: the window's keys are added at the end.
    write_file(folder + L"\\FramedVI.ini", "gallery_key=O\r\n; mine\r\nadjust=1\r\n");
    const Settings edited = load_settings(folder);
    const auto edited_text = read_file(folder + L"\\FramedVI.ini", 64 * 1024);
    check(edited.keys.gallery == 'O' && edited_text &&
              edited_text->rfind(std::string("gallery_key=O\r\n; mine\r\nadjust=1\r\n") + kEditorSettings, 0) == 0,
          "an edited file keeps its lines and gets the window's keys at the end");
    write_file(folder + L"\\FramedVI.ini",
               "gallery_key=f11\r\nmove_left_key=Num4\r\nmove_right_key=pgdn\r\nfit_key=\r\nzoom_in_key=4\r\n"
               "cancel_key=f11\r\nzoom_out_key=Insert\r\n");
    const Settings keys = load_settings(folder);
    check(keys.keys.gallery == VK_F11 && keys.keys.gallery_name == "F11" && keys.keys.editor[kLeft] == VK_NUMPAD4 &&
              keys.keys.labels[kLeft] == "Num 4" && keys.keys.editor[kRight] == VK_NEXT &&
              keys.keys.labels[kRight] == "PgDn" && keys.keys.editor[kFit] == 0 && keys.keys.labels[kFit].empty(),
          "the window's keys: Num4, PageDown, empty is none");
    check(keys.keys.editor[kZoomIn] == 0 && keys.keys.editor[kCancel] == 0 && keys.keys.editor[kZoomOut] == 0 &&
              keys.keys.editor[kUp] == VK_UP && keys.keys.editor[kSet] == VK_SPACE && keys.keys.labels[kSet] == "Space",
          "a key named twice (4 and Num4 too) is taken once; Insert not at all; set_key added (Space)");
    write_file(folder + L"\\FramedVI.ini", "gallery_key=\r\n");
    check(load_settings(folder).keys.gallery == 0, "an empty gallery_key is off");
    write_file(folder + L"\\FramedVI.ini",
               "gallery_key=Left\r\nmove_left_key=a\r\nmove_down_key=s\r\nzoom_in_key=down\r\nzoom_out_key=up\r\n");
    const Settings arrows = load_settings(folder);
    check(arrows.keys.gallery == 0 && arrows.keys.gallery_name.empty() && arrows.keys.editor[kLeft] == 'A' &&
              arrows.keys.editor[kDown] == 'S' && arrows.keys.editor[kZoomIn] == VK_DOWN &&
              arrows.keys.labels[kZoomIn] == "Down" && arrows.keys.editor[kUp] == VK_UP &&
              arrows.keys.editor[kZoomOut] == 0,
          "an arrow is no gallery_key (the Gallery's own); the window's keys can be any arrow, once");
    write_file(folder + L"\\FramedVI.ini", "gallery_key=space\r\nset_key=P\r\nfit_key=Space\r\n");
    const Settings space = load_settings(folder);
    check(space.keys.gallery == 0 && space.keys.editor[kSet] == 'P' && space.keys.editor[kFit] == VK_SPACE &&
              space.keys.labels[kFit] == "Space",
          "Space is no gallery_key (the Gallery's A) but can be a window key");
    write_file(folder + L"\\FramedVI.ini", "gallery_key=t\r\n");
    check(load_settings(folder).keys.gallery_name == "T", "a letter key is shown in capitals");
    check(key_code(L"p") == 'P' && key_code(L" 5 ") == '5' && key_code(L"End") == VK_END &&
              key_code(L"home") == VK_HOME && key_code(L"F24") == VK_F24 && key_code(L"F4") == VK_F4 &&
              key_code(L"num0") == VK_NUMPAD0 && key_code(L"Num9") == VK_NUMPAD9 && key_code(L"PageUp") == VK_PRIOR &&
              key_code(L"PgDn") == VK_NEXT && key_code(L"F25") == 0 && key_code(L"F01") == 0 &&
              key_code(L"num10") == 0 && key_code(L"") == 0 && key_code(L"[") == 0 && key_code(L"ab") == 0 &&
              key_code(L"Space") == VK_SPACE && key_code(L" space ") == VK_SPACE && key_code(L" ") == 0 &&
              modsettings::key_text(VK_SPACE, keyboard_layouts()) == L"Space" && key_label(VK_SPACE) == "Space",
          "key names");
    // Keys by the character they type, on a Finnish keyboard layout when there is one.
    std::vector<HKL> finnish;
    for (HKL layout : keyboard_layouts()) {
        if (HIWORD(reinterpret_cast<uintptr_t>(layout)) == 0x040B) {
            finnish.push_back(layout);
            break;
        }
    }
    if (finnish.empty()) {
        std::printf("skip keys by character: no Finnish keyboard layout\n");
    } else {
        check(key_code(L"\u00F6", finnish) == VK_OEM_3 && key_code(L"\u00D6", finnish) == VK_OEM_3 &&
                  key_code(L"\u00E4", finnish) == VK_OEM_7 && key_code(L"+", finnish) == VK_OEM_PLUS &&
                  key_code(L"-", finnish) == VK_OEM_MINUS && key_code(L",", finnish) == VK_OEM_COMMA &&
                  key_code(L"<", finnish) == VK_OEM_102 && key_code(L"\u00A7", finnish) == VK_OEM_5,
              "Finnish layout: o-umlaut, a-umlaut, + - , < and the section sign name their keys");
        check(key_code(L"\u00E5", finnish) == 0 && key_code(L"\u00B4", finnish) == 0 && key_code(L"=", finnish) == 0 &&
                  key_code(L"@", finnish) == 0 && key_code(L"!", finnish) == 0 && key_code(L"[", finnish) == 0,
              "refused: VODKA's [ ] keys (a-ring, acute), and what needs Shift or AltGr (= @ ! [)");
        check(key_name(L"\u00F6", VK_OEM_3) == "\xC3\x96" && key_name(L" \u00E4 ", VK_OEM_7) == "\xC3\x84" &&
                  key_name(L"j", 'J') == "J" && key_name(L"\u00F6", 0).empty(),
              "a key named by its character is shown in capitals");
        // A settings file saved as ANSI (Notepad): its line is read in that code page.
        write_file(folder + L"\\FramedVI.ini", "gallery_key=P\r\nzoom_in_key=\xE4\r\ncancel_key=N\r\n");
        const Settings ansi = load_settings(folder);
        check(ansi.keys.editor[kZoomIn] == key_code(L"\u00E4") && ansi.keys.labels[kZoomIn] == "\xC3\x84",
              "an ANSI settings file: a-umlaut read as such");
        write_file(folder + L"\\FramedVI.ini", "gallery_key=P\r\nzoom_in_key=\xC3\xA4\r\ncancel_key=N\r\n");
        const Settings utf = load_settings(folder);
        check(utf.keys.editor[kZoomIn] == key_code(L"\u00E4") && utf.keys.labels[kZoomIn] == "\xC3\x84",
              "a UTF-8 settings file: the same");
    }
    check(key_code(L"F5") == 0 && key_code(L"f10") == 0 && key_code(L"Insert") == 0,
          "VODKA's keys and VISE's menu key are refused");

    // --- Manage Mods (since 1.5.0) ---
    {
        // modsettings.ini, as the page reads it: the mod, its 10 keys in the
        // settings' order, with defaults that are keys and one each, but the
        // zoom keys' (none: the mouse wheel zooms).
        const modsettings::ModInfo info = modsettings::read_mod_info(mod_info_text());
        bool keys_ok = info.keys.size() == 1u + kEditorKeys && info.keys[0].id == "gallery_key" &&
                       info.keys[0].default_text == L"P";
        std::vector<uint32_t> defaults{key_code(L"P")};
        for (int k = 0; keys_ok && k < kEditorKeys; ++k) {
            const auto& key = info.keys[static_cast<std::size_t>(k) + 1];
            keys_ok = key.id == utf8(kEditorKeyNames[k]) && key.default_text == kEditorKeyDefaults[k] &&
                      !key.name.empty() && !key.about.empty();
            defaults.push_back(key_code(key.default_text));
        }
        for (std::size_t i = 0; keys_ok && i < defaults.size(); ++i) {
            const bool zoom = i == 1u + kZoomOut || i == 1u + kZoomIn;
            if (zoom) {
                keys_ok = defaults[i] == 0 && info.keys[i].default_text.empty();
                continue;
            }
            for (std::size_t j = 0; j < i; ++j)
                keys_ok = keys_ok && (defaults[j] == 0 || !same_key(defaults[i], defaults[j]));
            keys_ok = keys_ok && defaults[i] != 0;
        }
        check(info.name == "FramedVI" && info.version == kVersion && info.file == L"FramedVI.ini" &&
                  info.link == "https://github.com/jazzuui/FramedVI" && info.live && keys_ok,
              "modsettings.ini: FramedVI, its page, live, its 10 keys in order with distinct defaults "
              "(none to zoom)");
        bool alone = !info.keys.empty() && !info.keys[0].alone;
        for (std::size_t i = 1; alone && i < info.keys.size(); ++i)
            alone = info.keys[i].alone && info.keys[i].refuse.empty();
        check(info.keys.size() == 1u + kEditorKeys &&
                  info.keys[0].refuse == std::vector<std::wstring>{L"Left", L"Right", L"Up", L"Down", L"Space"} &&
                  alone,
              "modsettings.ini: the Gallery key refuses the arrows and Space; the window's keys are alone (the game "
              "gets none)");
        // Written once, then left as it is while it says the same.
        DeleteFileW((folder + L"\\modsettings.ini").c_str());
        write_mod_info(folder);
        const auto first = read_file(folder + L"\\modsettings.ini", 64 * 1024);
        write_file(folder + L"\\modsettings.ini", "[mod]\r\nname=old\r\n");
        write_mod_info(folder);
        const auto second = read_file(folder + L"\\modsettings.ini", 64 * 1024);
        check(first && *first == mod_info_text() && second && *second == mod_info_text(),
              "modsettings.ini is written when missing or not this version's");
        // A key the page added at the end of an old file stays the one that counts.
        std::string old = std::string(kDefaultSettings160) + "move_left_key=H\r\n";
        check(upgrade_settings(old) && lookup(parse_pairs(old), L"move_left_key") == L"H" &&
                  lookup(parse_pairs(old), L"move_right_key") == L"Right" &&
                  lookup(parse_pairs(old), L"gallery_key") == L"P",
              "an upgrade keeps a key added at the end (no gallery_key yet)");
        std::string no_window = std::string(kDefaultSettings160) + kGallerySettings + "zoom_in_key=Y\r\n";
        check(upgrade_settings(no_window) && lookup(parse_pairs(no_window), L"zoom_in_key") == L"Y" &&
                  lookup(parse_pairs(no_window), L"cancel_key") == L"R",
              "an upgrade keeps a key added at the end (no window keys yet)");
        // The page's write: one line changed, read as the new key.
        const std::string page_wrote = modsettings::set_lines(new_settings(),
                                                              {{"move_left_key", "H"}, {"zoom_in_key", "J"}});
        const Keys changed = read_keys(parse_pairs(page_wrote));
        std::string unchanged = page_wrote;
        check(changed.editor[kLeft] == 'H' && changed.editor[kZoomIn] == 'J' && changed.labels[kLeft] == "H" &&
                  !upgrade_settings(unchanged),
              "the page's change is read as the new key, and the file needs no upgrade");
        Keys none;
        none.gallery = 0;
        none.editor[kFit] = 0;
        check(keys_text(Keys{}) == "P; Left Right Up Down - - F Space R" &&
                  keys_text(none) == "-; Left Right Up Down - - - Space R",
              "the keys for the log");
        // The settings file's time: looked at, and changed by a write.
        FILETIME before{}, after{};
        write_file(folder + L"\\FramedVI.ini", page_wrote);
        const bool got_before = settings_written(folder, before);
        Sleep(30);
        write_file(folder + L"\\FramedVI.ini", page_wrote + "tips=0\r\n");
        check(got_before && settings_written(folder, after) && CompareFileTime(&before, &after) != 0,
              "a write changes the settings file's time");
    }
    check(is_key('4', '4') && is_key(VK_NUMPAD4, '4') && is_key(VK_NUMPAD4, VK_NUMPAD4) && !is_key('4', VK_NUMPAD4) &&
              !is_key(VK_NUMPAD5, '4') && !is_key('P', 0) && is_key('P', 'P') && !is_key(VK_NUMPAD0 + 'P' - '0', 'P'),
          "a digit is its number pad key too");
    check(key_label('N') == "N" && key_label(VK_NUMPAD3) == "Num 3" && key_label(VK_PRIOR) == "PgUp" &&
              key_label(VK_F12) == "F12" && key_label(VK_DELETE) == "Del" && key_label(0).empty(),
          "key labels");
    {
        const auto layouts = keyboard_layouts();
        check(key_code(L"Left") == VK_LEFT && key_code(L" right ") == VK_RIGHT && key_code(L"UP") == VK_UP &&
                  key_code(L"down") == VK_DOWN && key_code(L"arrow") == 0 && key_label(VK_LEFT) == "Left" &&
                  key_label(VK_DOWN) == "Down" && modsettings::key_text(VK_UP, layouts) == L"Up" &&
                  modsettings::key_text(VK_RIGHT, layouts) == L"Right" &&
                  modsettings::key_cap(VK_LEFT, layouts) == "Left",
              "the arrows: named Left, Right, Up, Down, and read back so");
    }
    const auto data_dir = env(L"LARP_DATA_DIR");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", L"D:\\larp data\\");
    check(gallery_folder() == L"D:\\larp data\\7952987A\\storage", "LARP_DATA_DIR moves the gallery");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", data_dir.empty() ? nullptr : data_dir.c_str());

    // 4a. (2.0.1) The mod's folder and its old one; settings taken from that,
    // once; the plugin under the old name beside this one.
    {
        const auto mods_dir = env(L"LARP_MODS_DIR");
        SetEnvironmentVariableW(L"LARP_MODS_DIR", (folder + L"\\mods\\").c_str());
        const std::wstring now_dir = mod_folder(), old_dir = old_mod_folder();
        check(now_dir == folder + L"\\mods\\FramedVI" && old_dir == folder + L"\\mods\\PhoneWallpaper",
              "LARP_MODS_DIR: <mods>\\FramedVI now, <mods>\\PhoneWallpaper up to 2.0.0");
        check(carry_over(old_dir, now_dir).empty() && GetFileAttributesW(now_dir.c_str()) == INVALID_FILE_ATTRIBUTES,
              "no old folder: nothing taken, no folder made");
        make_folders(old_dir);
        const std::string old_ini = std::string(kDefaultSettings160) + kGallerySettings + kEditorSettings +
                                    kLockSettings;
        const std::string old_state = "; PhoneWallpaper: the photo set last\r\ncurrent=GA812_1\r\n";
        write_file(old_dir + L"\\PhoneWallpaper.ini",
                   modsettings::set_lines(old_ini, {{"aspect", "0.5"}, {"gallery_key", "O"}, {"lock_screen", "0"}}));
        write_file(old_dir + L"\\state.ini", old_state);
        write_file(old_dir + L"\\modsettings.ini", "[mod]\r\nname=Phone Wallpaper\r\nfile=PhoneWallpaper.ini\r\n");
        write_file(old_dir + L"\\README.txt", "readme");
        const auto old_written = read_file(old_dir + L"\\PhoneWallpaper.ini", 64 * 1024);
        const std::string said = carry_over(old_dir, now_dir);
        check(read_file(now_dir + L"\\FramedVI.ini", 64 * 1024) == old_written &&
                  read_file(now_dir + L"\\state.ini", 64 * 1024) == old_state &&
                  !read_file(old_dir + L"\\modsettings.ini", 64 * 1024) &&
                  read_file(old_dir + L"\\PhoneWallpaper.ini", 64 * 1024) == old_written &&
                  read_file(old_dir + L"\\README.txt", 64) &&
                  said.find("PhoneWallpaper.ini and state.ini; its modsettings.ini removed") != std::string::npos,
              "the old folder's settings and state.ini copied, its modsettings.ini gone, the rest left");
        const Settings taken = load_settings(now_dir);
        const auto up = read_file(now_dir + L"\\FramedVI.ini", 64 * 1024);
        check(std::abs(taken.aspect - 0.5) < 1e-9 && taken.keys.gallery == 'O' && !taken.lock_screen && up &&
                  up->rfind(kHeaderLine, 0) == 0 && up->find("PhoneWallpaper") == std::string::npos &&
                  up->find("\r\naspect=0.5\r\n") != std::string::npos,
              "the settings taken are read, with the first line of now");
        write_file(old_dir + L"\\PhoneWallpaper.ini", "aspect=0.7\r\n");
        check(carry_over(old_dir, now_dir).empty() && read_file(now_dir + L"\\FramedVI.ini", 64 * 1024) == up,
              "only once: with FramedVI.ini there, nothing is taken again");
        SetEnvironmentVariableW(L"LARP_MODS_DIR", L"D:\\mods/");
        check(mod_folder() == L"D:\\mods\\FramedVI" && old_mod_folder() == L"D:\\mods\\PhoneWallpaper",
              "LARP_MODS_DIR's own slashes at the end dropped");
        SetEnvironmentVariableW(L"LARP_MODS_DIR", mods_dir.empty() ? nullptr : mods_dir.c_str());

        const std::wstring plugins = folder + L"\\plugins";
        make_folders(plugins + L"\\.disabled");
        write_file(plugins + L"\\.disabled\\PhoneWallpaper.asi", "off");
        check(old_plugin_in(plugins, L"FramedVI.asi").empty(), "no PhoneWallpaper.asi beside it (one turned off is no matter)");
        write_file(plugins + L"\\PhoneWallpaper.asi", "old");
        check(old_plugin_in(plugins, L"FramedVI.asi") == plugins + L"\\PhoneWallpaper.asi" &&
                  old_plugin_in(plugins, L"phonewallpaper.ASI").empty(),
              "PhoneWallpaper.asi beside it: found (unless the plugin is that file)");
        wchar_t exe[2048];
        const DWORD n = GetModuleFileNameW(nullptr, exe, static_cast<DWORD>(std::size(exe)));
        const std::wstring exe_path(exe, n < std::size(exe) ? n : 0);
        const auto exe_slash = exe_path.find_last_of(L"\\/");
        check(exe_slash != std::wstring::npos &&
                  old_plugin_beside() == old_plugin_in(exe_path.substr(0, exe_slash), exe_path.substr(exe_slash + 1)),
              "beside this code: the folder and name of the file it was loaded from");
        check(std::strncmp(kDefaultSettings, kHeaderLine, std::strlen(kHeaderLine)) == 0 &&
                  std::strncmp(kDefaultSettings160, kHeaderLine200, std::strlen(kHeaderLine200)) == 0,
              "the settings' first line, now and up to 2.0.0");
    }

    // 4c. (2.1.0) Imported Photos: its folder, its files' names, and state.ini's.
    {
        const std::wstring photos = folder + L"\\mods\\FramedVI\\My photos";
        SetEnvironmentVariableW(L"FRAMEDVI_TEST_DIR", folder.c_str());
        check(imported::folder_for(L"D:\\pics\\", L"M:\\mod") == L"D:\\pics" &&
                  imported::folder_for(L"D:\\", L"M:\\mod") == L"D:\\" &&
                  imported::folder_for(L"My photos", folder + L"\\mods\\FramedVI") == photos &&
                  imported::folder_for(L"%FRAMEDVI_TEST_DIR%\\x", L"M:\\mod") == folder + L"\\x" &&
                  imported::folder_for(L"\"D:\\my pics\"", L"M:\\mod") == L"D:\\my pics",
              "imported_folder: a full path, one in the mod's folder, one with %NAMES%, one in quotes");
        SetEnvironmentVariableW(L"FRAMEDVI_TEST_DIR", nullptr);
        const std::wstring own = imported::folder_for({}, L"M:\\mod");
        check(own.size() > 16 && own.compare(own.size() - 16, 16, L"\\Imported Photos") == 0,
              "empty: Imported Photos in the Pictures folder");
        check(imported::picture_name(L"a.jpg") && imported::picture_name(L"b.c.WebP") && imported::picture_name(L"x.GIF") &&
                  !imported::picture_name(L"jpg") && !imported::picture_name(L"a.mp4") && !imported::picture_name(L"a.") &&
                  !imported::picture_name(L"a.jpg.txt"),
              "picture files by their names");
        const std::wstring odd_name = L"kes\u00E4 = 1; [x] #2 (1).jpg";
        make_folders(photos);
        write_file(photos + L"\\" + odd_name, "not looked into here");
        // Off, as a test has no game: the folder is still where a set picture is looked for.
        imported::start(nullptr, 0, nullptr, false, photos, false);
        State with;
        with.current = kImportedPrefix + odd_name;
        with.current_stamp = 5;
        with.lock = L"imported:gone.png";
        with.zoom = 1.5;
        check(save_state(folder, with) && load_state(folder).current == with.current &&
                  load_state(folder).lock == L"imported:gone.png",
              "state.ini keeps a picture file's name whatever it holds (= ; # [ and \xC3\xA4)");
        const auto there = find_picture(settings, load_state(folder).current);
        check(there && !there->camera && there->path == photos + L"\\" + odd_name && there->name == with.current &&
                  there->stamp > ticks(1700000000ull) && !find_picture(settings, L"imported:gone.png") &&
                  !find_picture(settings, L"imported:..\\..\\x.jpg") && !find_picture(settings, L"imported:") &&
                  !find_picture(settings, L"camera:77777"),
              "it is found in the folder by it; one that is gone, or a path, is not");
        check(tip_name(*there) == "kes\xC3\xA4 = 1; [x] #2 (1).jpg", "a tip calls it by its file's name");
        imported::stop();
        check(short_name(L"a~b.jpg") == "a-b.jpg" && short_name(std::wstring(44, L'x')) == std::string(44, 'x') &&
                  short_name(std::wstring(80, L'a') + L"zzzzzzzzzz.jpg") == std::string(27, 'a') + "...zzzzzzzzzz.jpg",
              "a long name loses its middle, and ~ (the game's text codes)");
        const std::wstring faces = L"\xD83D\xDE00";   // one character of two halves
        std::wstring many;
        for (int i = 0; i < 40; ++i)
            many += faces;
        const std::string faces1 = short_name(L"x" + many + L".jpg"), faces2 = short_name(many + L".jpg");
        check(faces1.find("\xEF\xBF\xBD") == std::string::npos && faces2.find("\xEF\xBF\xBD") == std::string::npos &&
                  faces1.find("...") != std::string::npos,
              "never cut inside a character");
    }

    // 4b. The part shown: where the wallpaper window's keys move it.
    {
        const Box mid = crop_part(1920, 1080, 0.64, 1.0, 0.0, 0.0);
        check(mid.w == 691 && mid.h == 1080 && mid.x == 615 && mid.y == 0, "1920x1080 at 0.64: 691x1080 in the middle");
        const Box l = crop_part(1920, 1080, 0.64, 1.0, -1.0, 0.0), r = crop_part(1920, 1080, 0.64, 1.0, 1.0, 0.0);
        check(l.x == 0 && r.x == 1920 - 691, "x -1 and 1: the left and right edges");
        const Box z = crop_part(1920, 1080, 0.64, 2.0, 0.0, 0.0);
        check(z.w == 346 && z.h == 540 && z.x == 787 && z.y == 270, "zoomed in 2x: half as big, in the middle");
        const Box wild = crop_part(1920, 1080, 0.64, std::nan(""), std::nan(""), 7.0);
        check(wild.w == 691 && wild.x == 615 && wild.y == 0, "a part out of range is brought back in");
        const Box tall = crop_part(536, 960, 0.64, 1.0, 0.0, 1.0);
        check(tall.w == 536 && tall.h == 838 && tall.y == 122, "a tall photo: all its width, at the bottom");

        PartState s;
        move_part(1920, 1080, 0.64, s, 0.06, 0.0);
        check(close_to(s.x, 2.0 * 0.06 * 691 / 1229, 1e-9) && s.y == 0.0,
              "a step right: 6 % of the part's width; no room up or down, so y stays");
        for (int i = 0; i < 100; ++i)
            move_part(1920, 1080, 0.64, s, 0.06, 0.06);
        check(s.x == 1.0 && s.y == 0.0, "moved on to the right edge, and no further");
        s = PartState{1.0, 0.5, 0.0};
        const Box before = crop_part(1920, 1080, 0.64, s.zoom, s.x, s.y);
        zoom_part(1920, 1080, 0.64, s, 2.0);
        const Box after = crop_part(1920, 1080, 0.64, s.zoom, s.x, s.y);
        check(s.zoom == 2.0 && close_to(after.x + after.w / 2, before.x + before.w / 2, 1.0) &&
                  close_to(after.y + after.h / 2, before.y + before.h / 2, 1.0),
              "zoomed in about the part's middle");
        move_part(1920, 1080, 0.64, s, 0.0, -0.5);
        check(s.y < 0.0, "zoomed in, the part moves up too");
        zoom_part(1920, 1080, 0.64, s, 100.0);
        check(s.zoom == kMaxZoom, "zoom stops at 4x");
        zoom_part(1920, 1080, 0.64, s, 0.001);
        check(s.zoom == 1.0 && s.y == 0.0, "zoomed out all the way: no room up or down again");

        // 1.6.0: the wheel zooms about the pixel under the cursor.
        s = PartState{};
        const Box wide = crop_part(1920, 1080, 0.64, s.zoom, s.x, s.y);   // 691x1080 at 615
        const double at_x = 700.0, at_y = 300.0;
        const double fx = (at_x - wide.x) / wide.w, fy = (at_y - wide.y) / wide.h;
        zoom_part_at(1920, 1080, 0.64, s, 2.0, at_x, at_y);
        const Box closer = crop_part(1920, 1080, 0.64, s.zoom, s.x, s.y);
        check(s.zoom == 2.0 && close_to((at_x - closer.x) / closer.w, fx, 0.01) &&
                  close_to((at_y - closer.y) / closer.h, fy, 0.01),
              "zoomed in about a pixel: it stays where it was in the part");
        zoom_part_at(1920, 1080, 0.64, s, 1.0 / 2.0, at_x, at_y);
        const Box back = crop_part(1920, 1080, 0.64, s.zoom, s.x, s.y);
        check(s.zoom == 1.0 && close_to(back.x, wide.x, 1.0) && back.y == 0.0,
              "and out again: where it was");
        PartState keyed{1.5, 0.3, -0.4}, about{1.5, 0.3, -0.4};
        const Box m = crop_part(1920, 1080, 0.64, keyed.zoom, keyed.x, keyed.y);
        zoom_part(1920, 1080, 0.64, keyed, 1.3);
        zoom_part_at(1920, 1080, 0.64, about, 1.3, m.x + m.w / 2.0, m.y + m.h / 2.0);
        check(keyed.zoom == about.zoom && keyed.x == about.x && keyed.y == about.y,
              "about the middle: as the keys zoom");
        PartState edge{2.0, 0.0, 0.0};
        const Box e0 = crop_part(1920, 1080, 0.64, edge.zoom, edge.x, edge.y);
        zoom_part_at(1920, 1080, 0.64, edge, 1.2, 0.0, e0.y + e0.h / 2.0);
        const Box e1 = crop_part(1920, 1080, 0.64, edge.zoom, edge.x, edge.y);
        check(close_to(e1.x, e0.x, 1.0), "a pixel left of the part: its left edge stays");

        // 1.6.0: the mouse's drags, in a window drawn with the photo at half size.
        EditorLayout L;
        L.photo = {100.0, 100.0, 960.0, 540.0};   // 1920x1080 at 0.5
        L.screen = {1200.0, 100.0, 320.0, 500.0};
        // Where the part's left edge is, before it is cut to whole pixels (at 1x: 691 wide).
        const auto left_of = [](const PartState& q) { return (1920.0 - 691.0) * (0.5 + 0.5 * q.x); };
        PartState d;
        drag_part(L, 1920, 1080, 0.64, d, false, 10.0, 0.0);
        check(close_to(left_of(d), 614.5 + 20.0, 1e-6) && d.y == 0.0,
              "a drag of 10 on the photo shown at half size moves the outline 20 pixels with it");
        drag_part(L, 1920, 1080, 0.64, d, true, 10.0, 0.0);
        check(close_to(left_of(d), 614.5 + 20.0 - 10.0 * 691.0 / 320.0, 1e-6),
              "a drag on the phone moves the picture with it: the part the other way");
        drag_part(L, 1920, 1080, 0.64, d, false, 5000.0, 5000.0);
        check(d.x == 1.0 && d.y == 0.0, "dragged far: the part stops at the photo's edge");
        double px = 0.0, py = 0.0;
        const PartState zoomed{2.0, 0.0, 0.0};
        const Box zp = crop_part(1920, 1080, 0.64, zoomed.zoom, zoomed.x, zoomed.y);
        check(photo_point(L, 1920, 1080, 0.64, zoomed, 150.0, 120.0, px, py) && close_to(px, 100.0, 1e-9) &&
                  close_to(py, 40.0, 1e-9),
              "the pixel under the cursor on the photo");
        check(photo_point(L, 1920, 1080, 0.64, zoomed, 1200.0 + 160.0, 100.0 + 250.0, px, py) &&
                  close_to(px, zp.x + zp.w / 2.0, 1e-6) && close_to(py, zp.y + zp.h / 2.0, 1e-6),
              "the pixel under the cursor on the phone: the part's middle at the screen's");
        check(!photo_point(L, 1920, 1080, 0.64, zoomed, 50.0, 50.0, px, py) &&
                  !photo_point(L, 0, 0, 0.64, zoomed, 150.0, 120.0, px, py),
              "elsewhere, or before the photo's size is known: none");

        UINT pw = 0, ph = 0;
        preview_size(1920, 1080, pw, ph);
        check(pw == 1024 && ph == 576, "the window's copy of 1920x1080: 1024x576");
        preview_size(960, 536, pw, ph);
        check(pw == 960 && ph == 536, "a small photo is not made bigger");
        preview_size(4000, 4000, pw, ph);
        check(pw <= 1024 && ph <= 1024 && static_cast<double>(pw) * ph <= kPreviewPixels, "at most 1024 a side");
        preview_size(3000, 400, pw, ph);
        check(pw == 1024 && ph == 137, "a wide one keeps its shape");
    }

    // 5. Decoding: argv[1] is a picture, argv[2] where to write the result.
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    {
        ComPtr<IWICImagingFactory> factory;
        check(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                         IID_PPV_ARGS(&factory))),
              "WIC factory");
        Job job;
        job.serial = 1;
        job.picture.path = folder + L"\\missing.png";
        check(!decode(factory.Get(), job).ok, "a missing file fails cleanly");
        touch(folder + L"\\empty.png", base);
        job.picture.path = folder + L"\\empty.png";   // an empty file
        check(!decode(factory.Get(), job).ok, "an empty file fails cleanly");
        // A camera photo: the JPEG inside the game's container.
        const std::string jpeg = make_jpeg(factory.Get(), 960, 536);
        check(jpeg.size() > 1000, "a test JPEG made");
        write_file(gallery + L"\\GA412_900", gallery_file(jpeg, 900, t0 + 900, 960, 536));
        job.picture = {L"camera:900", ticks(t0 + 900), gallery + L"\\GA412_900", true};
        const Decoded c = decode(factory.Get(), job);
        std::printf("camera photo %ux%u -> %ux%u ok=%d %s\n", c.source_width, c.source_height, c.width,
                    c.height, c.ok ? 1 : 0, c.error.c_str());
        check(c.ok && c.source_width == 960 && c.source_height == 536 && c.width == 343 && c.height == 536,
              "a camera photo is read from its gallery file (960x536 cut to 343x536)");
        check(c.ok && c.rgba.size() == 343u * 536u * 4u && c.rgba[3] == 0xFF &&
                  c.rgba[(268u * 343u + 171u) * 4u + 2] > 100,
              "and its pixels look right (opaque; blue about 128)");
        // Moved and zoomed: the same size, other parts.
        job.x = -1.0;
        const Decoded left = decode(factory.Get(), job);
        job.x = 1.0;
        const Decoded right = decode(factory.Get(), job);
        check(left.ok && right.ok && left.width == c.width && right.height == c.height && left.rgba[2] < 30 &&
                  right.rgba[2] > 140,
              "moved to the left and right edges");
        job.zoom = 2.0;
        job.x = -1.0;
        job.y = 1.0;
        const Decoded zoomed = decode(factory.Get(), job);
        check(zoomed.ok && zoomed.width == c.width && zoomed.height == c.height && zoomed.rgba[2] < 30 &&
                  zoomed.rgba[1] > 110,
              "zoomed in 2x at the bottom left: the same size, scaled up");
        job.zoom = 1.0;
        job.x = 0.0;
        job.y = 0.0;
        // (1.8.0) Darker: the same part, each colour times 1 - dim.
        {
            Job darker = job;
            darker.dim = 0.5;
            const Decoded dark = decode(factory.Get(), darker);
            bool halved = dark.ok && c.ok && dark.rgba.size() == c.rgba.size() && close_to(dark.dim, 0.5, 1e-9);
            for (std::size_t i = 0; halved && i < c.rgba.size(); ++i)
                halved = dark.rgba[i] == (i % 4 == 3 ? 0xFF : static_cast<uint8_t>(std::lround(c.rgba[i] * 0.5)));
            check(halved, "darkness 50 %: the photo's part with each colour halved, still opaque");
            darker.dim = 5.0;
            check(decode(factory.Get(), darker).dim == kMaxDim, "darkness past 80 % is 80 %");
        }
        // (2.1.0) The lock screen's photo: as linear light, on average exactly.
        {
            const auto average = [](int v, uint32_t w, uint32_t h, int& low, int& high) {
                std::vector<uint8_t> flat(static_cast<std::size_t>(w) * h * 4u);
                for (std::size_t i = 0; i < flat.size(); ++i)
                    flat[i] = i % 4 == 3 ? 77 : static_cast<uint8_t>(v);
                to_linear(flat, w, h);
                double sum = 0.0;
                low = 255, high = 0;
                for (std::size_t i = 0; i < flat.size(); ++i) {
                    if (i % 4 == 3) {
                        if (flat[i] != 77)
                            return -1.0;
                        continue;
                    }
                    sum += flat[i];
                    low = std::min<int>(low, flat[i]);
                    high = std::max<int>(high, flat[i]);
                }
                return sum / (3.0 * w * h);
            };
            bool exact = true;
            for (const int v : {5, 20, 32, 64, 96, 128, 190, 250}) {
                const double s = v / 255.0, want = 255.0 * (s <= 0.04045 ? s / 12.92 : std::pow((s + 0.055) / 1.055, 2.4));
                int low = 0, high = 0;
                const double got = average(v, 120, 200, low, high);
                exact = exact && close_to(got, want, 0.05) && low >= std::floor(want) && high <= std::ceil(want);
            }
            check(exact, "the lock screen's photo as linear light: each value exactly, on average, in the two steps around it");
            int low = 0, high = 0;
            check(average(0, 33, 7, low, high) == 0.0 && average(255, 33, 7, low, high) == 255.0 &&
                      average(128, 1, 1, low, high) == 55.0,
                  "black stays black and white white; one pixel alone too");
            Job lock_job = job;
            lock_job.linear = true;
            const Decoded lit = decode(factory.Get(), lock_job);
            bool darker_middles = lit.ok && c.ok && lit.rgba.size() == c.rgba.size() && lit.rgba != c.rgba;
            for (std::size_t i = 0; darker_middles && i < c.rgba.size(); ++i)
                darker_middles = i % 4 == 3 ? lit.rgba[i] == 255 : lit.rgba[i] <= c.rgba[i] + 1;
            check(darker_middles, "a job for the lock screen gives its part so, still solid");
        }
        // The window's copy: all of the photo.
        Job preview = job;
        preview.preview = true;
        const Decoded small_copy = decode(factory.Get(), preview);
        check(small_copy.ok && small_copy.width == 960 && small_copy.height == 536 && small_copy.source_width == 960 &&
                  small_copy.rgba.size() == 960u * 536u * 4u && small_copy.rgba[3] == 0xFF,
              "the window's copy of a photo: all of it, opaque");
        {
            Job dark_preview = preview;
            dark_preview.dim = 0.5;
            const Decoded copy = decode(factory.Get(), dark_preview);
            check(copy.ok && copy.rgba == small_copy.rgba, "the window's copy is never darkened (its phones show it)");
        }

        // 5b. (2.1.0) Picture files: which way up, and what is see-through.
        {
            // The upright picture: 3 x 2 pixels, each its own number; and how a
            // file of each orientation stores it (EXIF: where its first row
            // and column are).
            constexpr int W = 3, H = 2;
            const auto pixel = [](int x, int y) { return static_cast<uint8_t>(10 + y * W + x); };
            bool turned = true, areas = true;
            for (uint16_t o = 1; o <= 8; ++o) {
                const bool side = picture_file::on_its_side(o);
                const int fw = side ? H : W, fh = side ? W : H;
                std::vector<uint8_t> file(static_cast<std::size_t>(fw) * fh * 4u);
                for (int fy = 0; fy < fh; ++fy) {
                    for (int fx = 0; fx < fw; ++fx) {
                        // The upright pixel the file's row fy and column fx hold.
                        int x = 0, y = 0;
                        switch (o) {
                        case 1: x = fx; y = fy; break;                       // row 0 on top, column 0 left
                        case 2: x = W - 1 - fx; y = fy; break;               // top, right
                        case 3: x = W - 1 - fx; y = H - 1 - fy; break;       // bottom, right
                        case 4: x = fx; y = H - 1 - fy; break;               // bottom, left
                        case 5: x = fy; y = fx; break;                       // left, top
                        case 6: x = W - 1 - fy; y = fx; break;               // right, top
                        case 7: x = W - 1 - fy; y = H - 1 - fx; break;       // right, bottom
                        default: x = fy; y = H - 1 - fx; break;              // left, bottom
                        }
                        std::fill_n(&file[static_cast<std::size_t>(fy * fw + fx) * 4u], 4, pixel(x, y));
                    }
                }
                std::vector<uint8_t> up = file;
                picture_file::turn_upright(up, W, H, o);
                for (int y = 0; y < H; ++y) {
                    for (int x = 0; x < W; ++x)
                        turned = turned && up[static_cast<std::size_t>(y * W + x) * 4u] == pixel(x, y);
                }
                // The part from 1, 0, two wide and one tall: cut out of the file, then turned.
                const auto a = picture_file::area_in_file({1, 0, 2, 1}, W, H, o);
                areas = areas && a.w * a.h == 2 && a.x >= 0 && a.y >= 0 && a.x + a.w <= fw && a.y + a.h <= fh;
                std::vector<uint8_t> piece;
                for (int fy = a.y; areas && fy < a.y + a.h; ++fy) {
                    for (int fx = a.x; fx < a.x + a.w; ++fx)
                        piece.insert(piece.end(), 4u, file[static_cast<std::size_t>(fy * fw + fx) * 4u]);
                }
                picture_file::turn_upright(piece, 2, 1, o);
                areas = areas && piece.size() == 8 && piece[0] == pixel(1, 0) && piece[4] == pixel(2, 0);
            }
            check(turned, "a picture of each of the eight EXIF orientations is turned upright");
            check(areas, "and a part of it is cut from the right place of its file");
            // A PNG with a see-through half and a half-clear corner.
            Decoded clear;
            clear.width = 64;
            clear.height = 100;
            clear.rgba.resize(64u * 100u * 4u);
            for (std::size_t i = 0; i < 64u * 100u; ++i) {
                const std::size_t x = i % 64, y = i / 64;
                uint8_t* const px = &clear.rgba[i * 4];
                px[0] = 200, px[1] = 100, px[2] = 50, px[3] = 255;
                if (x < 32)
                    px[0] = 255, px[1] = 255, px[2] = 255, px[3] = 0;   // white, seen through
                else if (y < 50)
                    px[3] = 128;
            }
            Job see;
            see.serial = 1;
            see.picture = {L"imported:clear.png", 0, folder + L"\\clear.png", false};
            check(save_png(factory.Get(), see.picture.path, clear), "a PNG with see-through parts made");
            const Decoded flat = decode(factory.Get(), see);
            const auto at = [&flat](std::size_t x, std::size_t y) { return &flat.rgba[(y * flat.width + x) * 4]; };
            check(flat.ok && flat.width == 64 && flat.height == 100 && at(5, 50)[0] == 0 && at(5, 50)[1] == 0 &&
                      at(5, 50)[3] == 255 && std::abs(at(50, 20)[0] - 100) <= 1 && std::abs(at(50, 20)[1] - 50) <= 1 &&
                      at(50, 80)[0] == 200 && at(50, 80)[1] == 100 && at(50, 80)[2] == 50,
                  "see-through parts are black in a wallpaper, half-clear ones half as light");
            see.zoom = 2.0;
            const Decoded edge = decode(factory.Get(), see);
            bool no_white = edge.ok;
            for (std::size_t i = 0; no_white && i + 3 < edge.rgba.size(); i += 4)
                no_white = edge.rgba[i + 2] <= 75;   // blue: 50 in the picture, 255 in that white
            check(no_white, "scaled up: none of the white that was seen through comes in at the edge");
            see.picture.path = folder + L"\\page.jpg";
            write_file(see.picture.path, "<!DOCTYPE html><html><body>not a picture</body></html>");
            check(decode(factory.Get(), see).error == "a web page, not a picture", "why a file can't be read, said plainly");
            see.picture.path = folder + L"\\gone.jpg";
            check(decode(factory.Get(), see).error.rfind("the file is not there, 0x", 0) == 0, "a file that is gone too");
        }

        // 6. The wallpaper window, painted as VISE's overlay would.
        Settings shown_settings;
        EditorScreen screen;
        screen.name = "Camera photo, 17.12.2026 15:57";
        screen.width = 960;
        screen.height = 536;
        screen.part = {1.4, 0.35, -0.2};
        screen.keys = editor_hints(shown_settings.keys, screen.width, screen.height, screen.aspect, screen.part);
        check(screen.keys.size() == 5 && screen.keys[0].keys == std::vector<std::string>{kArrowKeys} &&
                  screen.keys[0].label == "Move" && screen.keys[0].active && screen.keys[0].room_x &&
                  screen.keys[0].room_y && !screen.keys[0].pad &&
                  screen.keys[1].keys == std::vector<std::string>{"Num -", "Num +"} &&
                  screen.keys[1].label == "Zoom 1.4x" &&
                  screen.keys[2].keys == std::vector<std::string>{"F"} &&
                  screen.keys[3].keys == std::vector<std::string>{"Space"} &&
                  screen.keys[3].label == "Set as wallpaper" &&
                  screen.keys[4].keys == std::vector<std::string>{"Esc", "R"} && screen.keys[4].label == "Cancel",
              "the window's key list: the arrow keys in one entry; without the mouse or zoom keys, Num - and Num +");
        const auto pad_keys = editor_hints(shown_settings.keys, 960, 536, 0.64, PartState{}, true, true);
        bool all_pad = true;
        for (const auto& hint : pad_keys)
            all_pad = all_pad && hint.pad;
        check(pad_keys.size() == 6 && all_pad && pad_keys[0].keys == std::vector<std::string>{"RS", "D-pad"} &&
                  pad_keys[0].active && pad_keys[1].keys == std::vector<std::string>{"LB", "RB"} &&
                  pad_keys[2].keys == std::vector<std::string>{"LT", "RT"} && pad_keys[2].label == "Darkness" &&
                  pad_keys[3].keys == std::vector<std::string>{"X"} && pad_keys[3].label == "Fit" &&
                  pad_keys[4].keys == std::vector<std::string>{"A"} && pad_keys[4].label == "Set as wallpaper" &&
                  pad_keys[5].keys == std::vector<std::string>{"B"} && pad_keys[5].label == "Cancel",
              "a controller used last: its buttons in the list (RS and D-pad move, LB RB, LT RT darkness, X, A, B)");
        const auto fit_keys = editor_hints(shown_settings.keys, 960, 536, 0.64, PartState{});
        check(fit_keys[0].active && fit_keys[0].room_x && !fit_keys[0].room_y,
              "nothing to move up or down at 1x: Up and Down are faint");
        const auto with_mouse = editor_hints(shown_settings.keys, 960, 536, 0.64, PartState{}, true);
        check(with_mouse.size() == 5 &&
                  with_mouse[0].keys == std::vector<std::string>{kArrowKeys, kMouseDrag} &&
                  with_mouse[0].label == "Move" && with_mouse[1].keys == std::vector<std::string>{kMouseWheel} &&
                  with_mouse[1].label == "Zoom 1.0x" && with_mouse[2].keys == std::vector<std::string>{"F"},
              "with the game's input held: the mouse moves beside the arrow keys, and its wheel zooms");
        Keys other_keys = shown_settings.keys;
        const char* const jlikzx = "JLIKZX";
        for (int d = 0; d < 6; ++d) {
            other_keys.editor[kLeft + d] = static_cast<uint32_t>(jlikzx[d]);
            other_keys.labels[kLeft + d] = std::string(1, jlikzx[d]);
        }
        const auto remapped = editor_hints(other_keys, 960, 536, 0.64, PartState{}, true);
        const auto remapped_keys = editor_hints(other_keys, 960, 536, 0.64, PartState{}, false);
        check(remapped[0].keys == std::vector<std::string>{"J", "L", "I", "K", kMouseDrag} &&
                  remapped[0].label == "Move" &&
                  remapped[1].keys == std::vector<std::string>{"Z", "X", kMouseWheel} &&
                  remapped_keys[1].keys == std::vector<std::string>{"Z", "X"},
              "other keys to move: their names, in the one entry; zoom keys named: before the wheel");
        double arrow_gap = 0.0;
        const double arrow_key = arrow_key_size(30.0, arrow_gap);
        check(close_to(arrow_keys_width(30.0), 3.0 * arrow_key + 2.0 * arrow_gap, 1e-9) &&
                  close_to(2.0 * arrow_key + arrow_gap, 30.0, 1e-9) &&
                  close_to(cap_width(kArrowKeys, false, 999.0f, 30.0f, 5.0f), arrow_keys_width(30.0 * kArrowKeysTall),
                           1e-9) &&
                  close_to(cap_width(kMouseWheel, false, 999.0f, 30.0f, 5.0f), 30.0 * kMouseTall * kMouseWide, 1e-6),
              "the glyphs' widths: the arrow keys three keys wide, two tall; the mouse narrower than a cap");
        // Painted as the game shows it: the mouse in the list.
        screen.keys = editor_hints(shown_settings.keys, screen.width, screen.height, screen.aspect, screen.part, true);
        TestText gdi;
        struct Size {
            int w, h;
            const wchar_t* name;
        } sizes[] = {{1920, 1080, L"1080p"}, {2560, 1440, L"1440p"}, {1280, 720, L"720p"}, {2560, 1080, L"ultrawide"}};
        for (const auto& size : sizes) {
            TestCanvas canvas(size.w, size.h);
            canvas.photo = &small_copy;
            const Painter paint = test_painter(canvas, gdi, true);
            const EditorLayout L = draw_editor(paint, static_cast<float>(size.w), static_cast<float>(size.h), screen);
            const Box whole{0, 0, static_cast<double>(size.w), static_cast<double>(size.h)};
            const Box kept = crop_part(960, 536, 0.64, 1.4, 0.35, -0.2);
            const double k = L.photo.w / 960.0;
            check(inside(L.window, whole) && inside(L.photo, L.window) && inside(L.phone, L.window) &&
                      inside(L.frame, L.photo) && inside(L.screen, L.phone) && L.photo.x + L.photo.w < L.phone.x,
                  "the window fits the screen, its parts the window");
            check(close_to(L.frame.w / L.frame.h, 0.64, 0.01) && close_to(L.frame.x, L.photo.x + kept.x * k, 0.01) &&
                      close_to(L.screen.w / L.screen.h, 0.64, 0.001) &&
                      close_to(L.shown.x + kept.x * L.shown.w / 960.0, L.screen.x, 0.01) &&
                      close_to(L.shown.y + kept.y * L.shown.h / 536.0, L.screen.y, 0.01) &&
                      close_to(kept.w * L.shown.w / 960.0, L.screen.w, 0.5),
                  "the outline is the kept kept, and the phone shows that kept");
            check(L.dims[kHomeScreen].w > 0.0 && L.dims[kLockScreen].w == 0.0 &&
                      L.dims[kHomeScreen].y > L.phone.y + L.phone.h && inside(L.dim_hits[kHomeScreen], L.window),
                  "without the lock screen's script: the home screen's darkness bar under the phone (1.8.0)");
            if (argc >= 3) {
                Decoded picture;
                picture.width = static_cast<uint32_t>(size.w);
                picture.height = static_cast<uint32_t>(size.h);
                picture.rgba = canvas.rgba;
                std::wstring path = argv[2];
                path += L".window-" + std::wstring(size.name) + L".png";
                check(save_png(factory.Get(), path, picture), "the window painted");
            }
        }
        // With a controller used last: its buttons in the list.
        {
            EditorScreen pad_screen = screen;
            pad_screen.keys = editor_hints(shown_settings.keys, screen.width, screen.height, screen.aspect, screen.part,
                                           true, true);
            for (const auto& size : sizes) {
                TestCanvas canvas(size.w, size.h);
                canvas.photo = &small_copy;
                const EditorLayout L = draw_editor(test_painter(canvas, gdi, true), static_cast<float>(size.w),
                                                   static_cast<float>(size.h), pad_screen);
                check(inside(L.window, Box{0, 0, static_cast<double>(size.w), static_cast<double>(size.h)}),
                      "the window with the controller's buttons fits the screen");
                if (argc >= 3) {
                    Decoded picture;
                    picture.width = static_cast<uint32_t>(size.w);
                    picture.height = static_cast<uint32_t>(size.h);
                    picture.rgba = canvas.rgba;
                    std::wstring path = argv[2];
                    path += L".window-pad-" + std::wstring(size.name) + L".png";
                    check(save_png(factory.Get(), path, picture), "the window painted with the controller's buttons");
                }
            }
        }
        // The lock screen (1.8.0): the screens' choice, and the outline and
        // the phones for the screen chosen.
        for (int target = 0; target < kTargets; ++target) {
            EditorScreen chosen = screen;
            chosen.screens = true;
            chosen.target = target;
            const double aspect = target_aspect(target, screen.aspect);
            chosen.keys = editor_hints(shown_settings.keys, screen.width, screen.height, aspect, screen.part, true);
            for (const auto& size : sizes) {
                TestCanvas canvas(size.w, size.h);
                canvas.photo = &small_copy;
                const EditorLayout L = draw_editor(test_painter(canvas, gdi, true), static_cast<float>(size.w),
                                                   static_cast<float>(size.h), chosen);
                const Box whole{0, 0, static_cast<double>(size.w), static_cast<double>(size.h)};
                const Box kept = crop_part(960, 536, aspect, screen.part.zoom, screen.part.x, screen.part.y);
                const double k = L.photo.w / 960.0;
                bool pills = true;
                for (int t = 0; t < kTargets; ++t)
                    pills = pills && L.screens[t].w > 0.0 && inside(L.screens[t], L.window) &&
                            (t == 0 || L.screens[t - 1].x + L.screens[t - 1].w < L.screens[t].x) &&
                            L.screens[t].y + L.screens[t].h < L.photo.y && L.screens[t].y + L.screens[t].h < L.phone.y;
                const bool both = target == kBothScreens;
                bool second = !both ? L.screen2.w == 0.0 && L.phone2.w == 0.0
                                    : inside(L.phone2, L.window) && inside(L.screen2, L.phone2) &&
                                          close_to(L.screen2.w / L.screen2.h, kLockAspect, 0.001) &&
                                          close_to(L.screen2.h, L.screen.h, 0.001) &&
                                          L.phone.x + L.phone.w < L.phone2.x;
                check(inside(L.window, whole) && inside(L.photo, L.window) && inside(L.phone, L.window) &&
                          inside(L.frame, L.photo) && inside(L.screen, L.phone) && L.photo.x + L.photo.w < L.phone.x &&
                          pills && second && close_to(L.frame.w / L.frame.h, aspect, 0.01) &&
                          close_to(L.frame.x, L.photo.x + kept.x * k, 0.01) &&
                          close_to(L.screen.w / L.screen.h, aspect, 0.001) &&
                          close_to(L.shown.x + kept.x * L.shown.w / 960.0, L.screen.x, 0.01) &&
                          close_to(kept.w * L.shown.w / 960.0, L.screen.w, 0.5),
                      "the screens' choice: the window fits the screen; the outline and the phone have the shape "
                      "of the screen chosen (with both, a second phone, the lock screen's)");
                if (both) {
                    // The lock screen's phone shows the middle of the part.
                    const PartState lp = lock_part_from_home(960, 536, screen.aspect, screen.part);
                    const Box lk = crop_part(960, 536, kLockAspect, lp.zoom, lp.x, lp.y);
                    double px = 0.0, py = 0.0;
                    check(close_to(L.shown2.x + lk.x * L.shown2.w / 960.0, L.screen2.x, 0.01) &&
                              close_to(lk.w * L.shown2.w / 960.0, L.screen2.w, 0.5) &&
                              photo_point(L, 960, 536, screen.aspect, screen.part, L.screen2.x + L.screen2.w / 2.0,
                                          L.screen2.y + L.screen2.h / 2.0, px, py) &&
                              close_to(px, kept.x + kept.w / 2.0, 1.0) && close_to(py, kept.y + kept.h / 2.0, 1.0),
                          "both screens: the lock screen's phone shows the middle of the part, and points into it");
                }
                // (1.8.0) A darkness bar under each phone shown, in the
                // window, its middle 40 %, its ends 0 and 80 %.
                bool bars = true;
                for (const int s : {kHomeScreen, kLockScreen}) {
                    const Box& t = L.dims[s];
                    if (!dim_shown(target, s)) {
                        bars = bars && t.w == 0.0 && L.dim_hits[s].w == 0.0;
                        continue;
                    }
                    const Box& body = both && s == kLockScreen ? L.phone2 : L.phone;
                    double mid = -1.0, low = -1.0, high = -1.0;
                    bars = bars && t.w > 0.0 && inside(L.dim_hits[s], L.window) && inside(t, L.dim_hits[s]) &&
                           t.y > body.y + body.h && t.x >= body.x && t.x + t.w <= body.x + body.w + 0.5 &&
                           dim_at(L, s, t.x + t.w / 2.0, mid) && close_to(mid, 0.4, 1e-9) &&
                           dim_at(L, s, t.x - 50.0, low) && low == 0.0 && dim_at(L, s, t.x + t.w + 50.0, high) &&
                           high == kMaxDim && dim_bar_at(L, t.x + t.w / 2.0, t.y + t.h / 2.0) == s &&
                           dim_bar_at(L, body.x + body.w / 2.0, body.y + body.h / 2.0) == -1;
                }
                check(bars, "the darkness bars: one under each phone shown, in the window; across it 0 to 80 %");
                if (argc >= 3) {
                    Decoded picture;
                    picture.width = static_cast<uint32_t>(size.w);
                    picture.height = static_cast<uint32_t>(size.h);
                    picture.rgba = canvas.rgba;
                    std::wstring path = argv[2];
                    path += L".window-" + std::wstring(target == kHomeScreen  ? L"home"
                                                       : target == kLockScreen ? L"lock"
                                                                               : L"both") +
                            L"-" + std::wstring(size.name) + L".png";
                    check(save_png(factory.Get(), path, picture), "the window painted with the screens' choice");
                }
            }
        }
        // (1.8.0) Each phone as dark as its bar says: the middle of its
        // screen (no shades of the lock screen there), lit as much times 1 - dim.
        {
            const auto light = [&](const EditorScreen& es, bool second) {
                TestCanvas canvas(1920, 1080);
                canvas.photo = &small_copy;
                const EditorLayout L = draw_editor(test_painter(canvas, gdi, true), 1920.0f, 1080.0f, es);
                const Box& sc = second ? L.screen2 : L.screen;
                double sum = 0.0;
                int n = 0;
                for (int y = static_cast<int>(sc.y + sc.h * 0.45); y < static_cast<int>(sc.y + sc.h * 0.55); ++y) {
                    for (int x = static_cast<int>(sc.x + sc.w * 0.3); x < static_cast<int>(sc.x + sc.w * 0.7); ++x) {
                        const uint8_t* q = &canvas.rgba[(static_cast<std::size_t>(y) * 1920u + x) * 4u];
                        sum += q[0] + q[1] + q[2];
                        ++n;
                    }
                }
                return n ? sum / n : 0.0;
            };
            EditorScreen lit = screen;
            lit.screens = true;
            lit.target = kBothScreens;
            lit.dim[kHomeScreen] = 0.0;
            lit.dim[kLockScreen] = 0.0;
            EditorScreen dark = lit;
            dark.dim[kHomeScreen] = 0.5;
            dark.dim[kLockScreen] = 0.25;
            const double home_lit = light(lit, false), home_dark = light(dark, false);
            const double lock_lit = light(lit, true), lock_dark = light(dark, true);
            check(home_lit > 30.0 && lock_lit > 30.0 && close_to(home_dark / home_lit, 0.5, 0.03) &&
                      close_to(lock_dark / lock_lit, 0.75, 0.03),
                  "each phone as dark as its own bar says (home 50 %, lock 25 %)");
            EditorScreen home_only = lit;
            home_only.target = kHomeScreen;
            home_only.dim[kHomeScreen] = 0.0;
            home_only.dim[kLockScreen] = 0.8;
            check(close_to(light(home_only, false), home_lit, 0.5), "the lock screen's darkness leaves the home screen's phone");
        }
        // With a controller used last (Y switches), and the lock screen off in
        // the settings.
        {
            EditorScreen pad_lock = screen;
            pad_lock.screens = true;
            pad_lock.target = kBothScreens;
            pad_lock.pad = true;
            pad_lock.lock_off = true;
            pad_lock.keys = editor_hints(shown_settings.keys, screen.width, screen.height, screen.aspect, screen.part,
                                         true, true);
            for (const auto& size : sizes) {
                TestCanvas canvas(size.w, size.h);
                canvas.photo = &small_copy;
                const EditorLayout L = draw_editor(test_painter(canvas, gdi, true), static_cast<float>(size.w),
                                                   static_cast<float>(size.h), pad_lock);
                check(inside(L.window, Box{0, 0, static_cast<double>(size.w), static_cast<double>(size.h)}) &&
                          L.screens[0].w > 0.0,
                      "the screens' choice with the controller's buttons fits the screen");
                if (argc >= 3) {
                    Decoded picture;
                    picture.width = static_cast<uint32_t>(size.w);
                    picture.height = static_cast<uint32_t>(size.h);
                    picture.rgba = canvas.rgba;
                    std::wstring path = argv[2];
                    path += L".window-both-pad-off-" + std::wstring(size.name) + L".png";
                    save_png(factory.Get(), path, picture);
                }
            }
        }
        // Zoomed out (nothing to move up or down) and without the mouse (U O zoom);
        // and with other keys to move.
        if (argc >= 3) {
            const struct {
                std::vector<KeyHint> keys;
                PartState part;
                const wchar_t* name;
            } more[] = {
                {editor_hints(shown_settings.keys, 960, 536, 0.64, PartState{}, true), PartState{}, L"fit"},
                {editor_hints(shown_settings.keys, 960, 536, 0.64, screen.part, false), screen.part, L"keys"},
                {editor_hints(other_keys, 960, 536, 0.64, screen.part, true), screen.part, L"other-keys"},
            };
            for (const auto& m : more) {
                EditorScreen shown = screen;
                shown.keys = m.keys;
                shown.part = m.part;
                TestCanvas canvas(1920, 1080);
                canvas.photo = &small_copy;
                const EditorLayout L = draw_editor(test_painter(canvas, gdi, true), 1920.0f, 1080.0f, shown);
                check(inside(L.window, Box{0, 0, 1920, 1080}), "the window fits the screen");
                Decoded picture;
                picture.width = 1920;
                picture.height = 1080;
                picture.rgba = canvas.rgba;
                std::wstring path = argv[2];
                path += L".window-" + std::wstring(m.name) + L"-1080p.png";
                save_png(factory.Get(), path, picture);
            }
        }
        // (2.1.0) Picture files of any shape, with long names.
        {
            struct Shape {
                uint32_t w, h;
                const wchar_t* name;
            } shapes[] = {{4000, 500, L"wide"}, {500, 4000, L"tall"}, {24, 24, L"tiny"}, {1080, 2340, L"phone"}};
            for (const auto& shape : shapes) {
                Decoded photo;
                UINT pw = 0, ph = 0;
                preview_size(shape.w, shape.h, pw, ph);
                photo.width = pw;
                photo.height = ph;
                photo.rgba.resize(static_cast<std::size_t>(pw) * ph * 4u);
                for (std::size_t i = 0; i < static_cast<std::size_t>(pw) * ph; ++i) {
                    uint8_t* const px = &photo.rgba[i * 4];
                    px[0] = static_cast<uint8_t>((i % pw) * 255u / pw);
                    px[1] = static_cast<uint8_t>((i / pw) * 255u / ph);
                    px[2] = 160;
                    px[3] = 255;
                }
                for (int target = 0; target < kTargets; ++target) {
                    EditorScreen own = screen;
                    own.name = short_name(L"a picture from the internet with a really long name (1920x1080) copy 2.jpeg");
                    own.width = shape.w;
                    own.height = shape.h;
                    own.part = PartState{};
                    own.screens = true;
                    own.target = target;
                    own.keys = editor_hints(shown_settings.keys, own.width, own.height,
                                            target_aspect(target, own.aspect), own.part, true);
                    TestCanvas canvas(1920, 1080);
                    canvas.photo = &photo;
                    const EditorLayout L = draw_editor(test_painter(canvas, gdi, true), 1920.0f, 1080.0f, own);
                    check(inside(L.window, Box{0, 0, 1920, 1080}) && inside(L.photo, L.window) &&
                              inside(L.frame, L.photo, 1.0) && inside(L.phone, L.window) && L.frame.w > 0.0 &&
                              L.photo.x + L.photo.w < L.phone.x,
                          "the window fits a picture of any shape");
                    if (argc >= 3 && target != kLockScreen) {
                        Decoded picture;
                        picture.width = 1920;
                        picture.height = 1080;
                        picture.rgba = canvas.rgba;
                        std::wstring path = argv[2];
                        path += L".window-file-" + std::wstring(shape.name) + (target == kBothScreens ? L"-both" : L"") +
                                L".png";
                        save_png(factory.Get(), path, picture);
                    }
                }
            }
        }
        // Before the photo is read: its place says so.
        {
            TestCanvas canvas(1920, 1080);
            EditorScreen reading = screen;
            reading.part = PartState{};
            const EditorLayout L = draw_editor(test_painter(canvas, gdi, false), 1920.0f, 1080.0f, reading);
            check(L.frame.w > 0.0 && inside(L.window, Box{0, 0, 1920, 1080}), "reading: the outline is drawn already");
            if (argc >= 3) {
                Decoded picture;
                picture.width = 1920;
                picture.height = 1080;
                picture.rgba = canvas.rgba;
                std::wstring path = argv[2];
                path += L".window-reading.png";
                save_png(factory.Get(), path, picture);
            }
        }
        // A photo of the game's, when one is given (argv[3], a gallery file).
        if (argc >= 4) {
            Job given;
            given.picture = {L"given", 0, argv[3], true};
            given.preview = true;
            const Decoded real = decode(factory.Get(), given);
            check(real.ok, "the given gallery file is read");
            if (real.ok) {
                // As 1.7.0 shows it, then with the screens' choice (1.8.0).
                for (int target = -1; target < kTargets; ++target) {
                    EditorScreen own = screen;
                    own.width = real.source_width;
                    own.height = real.source_height;
                    own.part = PartState{};
                    own.screens = target >= 0;
                    own.target = std::max(target, 0);
                    // With the screens' choice, the home screen 25 % darker (1.8.0).
                    own.dim[kHomeScreen] = target >= 0 ? 0.25 : 0.0;
                    own.keys = editor_hints(shown_settings.keys, own.width, own.height,
                                            target_aspect(own.target, own.aspect), own.part, true);
                    TestCanvas canvas(1920, 1080);
                    canvas.photo = &real;
                    draw_editor(test_painter(canvas, gdi, true), 1920.0f, 1080.0f, own);
                    Decoded picture;
                    picture.width = 1920;
                    picture.height = 1080;
                    picture.rgba = canvas.rgba;
                    std::wstring path = argv[2];
                    path += target < 0                ? L".window-photo.png"
                            : target == kHomeScreen  ? L".window-photo-home.png"
                            : target == kLockScreen  ? L".window-photo-lock.png"
                                                     : L".window-photo-both.png";
                    check(save_png(factory.Get(), path, picture), "the window painted with the given photo");
                }
            }
        }

        job.picture.path = gallery + L"\\GA412_400";
        const Decoded bad = decode(factory.Get(), job);
        check(!bad.ok && bad.error.find("no photo inside") != std::string::npos,
              "a gallery file without a photo fails cleanly");
        job.picture.path = gallery + L"\\GA412_800";
        check(!decode(factory.Get(), job).ok, "a gallery file cut short fails cleanly");
        if (argc >= 3) {
            job.picture = {L"given", 0, argv[1], false};
            const Decoded d = decode(factory.Get(), job);
            std::printf("decoded %ux%u -> %ux%u ok=%d %s\n", d.source_width, d.source_height,
                        d.width, d.height, d.ok ? 1 : 0, d.error.c_str());
            check(d.ok && d.width <= 2048 && d.height <= 1280 &&
                      std::abs(static_cast<double>(d.width) / d.height - 0.64) < 0.01,
                  "decoded picture has the phone's shape");
            check(save_png(factory.Get(), argv[2], d), "decoded picture written");
            // The camera photo too, to look at.
            std::wstring camera_path = argv[2];
            camera_path += L".camera.png";
            check(save_png(factory.Get(), camera_path, c), "camera photo written");
        }
    }
    CoUninitialize();

    // 7. Holding the game's input (1.6.0): this test's own GetForegroundWindow
    // entry stands in for vodka.exe's.
    {
        const HWND real = ask_foreground();
        std::printf("the window in front now: %s\n", real ? "one" : "none");
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        void* const user32_fn = user32 ? reinterpret_cast<void*>(GetProcAddress(user32, "GetForegroundWindow")) : nullptr;
        HMODULE self = GetModuleHandleW(nullptr);
        const auto slots = import_slots(self, "user32.dll", "GetForegroundWindow", user32_fn);
        check(slots.size() == 1 && *slots.front() == user32_fn, "the test's GetForegroundWindow entry is found");
        check(import_slots(self, "user32.dll", "NoSuchFunction", nullptr).empty() &&
                  import_slots(nullptr, "user32.dll", "GetForegroundWindow", user32_fn).empty(),
              "a function not imported, or no module: no entry");
        check(hold_foreground(self).empty() && !slots.empty() &&
                  *slots.front() == reinterpret_cast<void*>(&held_foreground) && hold_foreground(self).empty() &&
                  g_hold_slots.size() == 1,
              "the entry points at the hold, once");
        check(ask_foreground() == real, "not held: the real answer");
        hold_input(60000);
        check(ask_foreground() == nullptr, "held: no window in front");
        let_go();
        check(ask_foreground() == real, "let go: the real answer again");
        hold_input(1);
        Sleep(50);
        check(ask_foreground() == real, "a hold not asked for again ends by itself");
        hold_input(60000);
        unhold_foreground();
        check(!slots.empty() && *slots.front() == user32_fn && g_hold_slots.empty() && ask_foreground() == real,
              "put back: the entry as it was, and nothing held");
    }
    // (2.1.1) The key that opens the window: this program's GetAsyncKeyState
    // entry stands in for vodka.exe's, and a keyboard of the test's for the real one.
    {
        HMODULE user32 = GetModuleHandleW(L"user32.dll");
        void* const user32_fn = user32 ? reinterpret_cast<void*>(GetProcAddress(user32, "GetAsyncKeyState")) : nullptr;
        HMODULE self = GetModuleHandleW(nullptr);
        const auto slots = import_slots(self, "user32.dll", "GetAsyncKeyState", user32_fn);
        check(slots.size() == 1 && *slots.front() == user32_fn, "the test's GetAsyncKeyState entry is found");
        check(hold_key(self).empty() && !slots.empty() && *slots.front() == reinterpret_cast<void*>(&held_key_state) &&
                  hold_key(self).empty() && g_key_slots.size() == 1 &&
                  g_key_state.load() == reinterpret_cast<KeyStateFn>(user32_fn),
              "the key's entry points at its hold, once");
        g_key_state.store(&fake_key_state);
        const auto down = [](int vk) { return ask_key(vk) < 0; };
        g_fake_keys = {'P', 'W'};
        check(down('P') && down('W') && !down('Q'), "no photo open: every key as it is");
        take_key('P', 60000);
        check(!down('P') && ask_key('P') == 0 && down('W') && !down('Q'), "a photo open: P is kept, the others are not");
        g_take_key_until.store(1);
        check(!down('P') && down('W'), "the photo gone while P is down: still kept");
        g_fake_keys = {'W'};
        check(!down('P'), "P let go");
        g_fake_keys = {'P', 'W'};
        check(down('P'), "P pressed again with no photo open: the game's");
        take_key('P', 1);
        Sleep(50);
        check(down('P'), "a hold not asked for again ends by itself");
        // A digit of the row, which the number pad's stands for too.
        g_fake_keys = {'4', 'P'};
        take_key('4', 60000);
        check(!down('4') && !down(VK_NUMPAD4) && down('P'), "another key named: that one is kept, P no more");
        g_take_key_until.store(1);
        check(!down(VK_NUMPAD4) && !down('4'), "its twin up doesn't let go of it");
        g_fake_keys = {VK_NUMPAD4};
        check(down(VK_NUMPAD4) && !down('4'), "the twin pressed then: the game's");
        take_key('4', 60000);
        check(!down(VK_NUMPAD4), "a photo open: the twin is kept too");
        take_key(0, 60000);
        g_fake_keys = {'P', VK_NUMPAD4};
        check(down('P') && down(VK_NUMPAD4), "no key named: none kept");
        take_key('P', 60000);
        unhold_key();
        check(!slots.empty() && *slots.front() == user32_fn && g_key_slots.empty(), "put back: the key's entry as it was");
        g_key_state.store(&held_key_state);
        g_user32_key_state.store(&held_key_state);
        check(held_key_state('P') == 0, "an entry that held the hold itself: no call into itself");
        g_key_state.store(nullptr);
        g_user32_key_state.store(nullptr);
    }
    // (2.1.1) The cursor: a clip of a few pixels is a pin.
    check(is_pin({1280, 720, 1281, 721}) && is_pin({0, 0, 2560, 4}) && !is_pin({1, 1, 2559, 1439}) &&
              !is_pin({-2560, 0, 2560, 1440}),
          "the cursor: pinned to a spot, and not (the window, the whole desktop)");
    // (2.1.1) The game paused: no tick for a while, and frames meanwhile.
    {
        g_tick_at.store(0);
        g_tick_frames.store(1000);
        const bool none_yet = !game_paused();
        tick_came();
        const bool just_came = !game_paused();
        g_tick_frames.store(1000);
        const bool many_frames = !game_paused();
        g_tick_at.store(GetTickCount64() - kPausedMs);
        const bool paused = game_paused();
        g_tick_frames.store(kPausedFrames - 1);
        const bool stutter = !game_paused();
        tick_came();
        check(none_yet && just_came && many_frames && paused && stutter && !game_paused(),
              "the game is paused: no tick for a while with frames drawn meanwhile (not before the first tick, nor when "
              "the game stutters), until the next tick");
        g_tick_at.store(0);
        g_tick_frames.store(0);
    }
    // The wheel: a hook on a thread's messages counts its turns while wanted.
    {
        MSG msg;
        PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);   // this thread's message queue
        const DWORD thread = GetCurrentThreadId();
        check(follow_wheel(thread) && g_wheel_hook && g_wheel_thread == thread, "the wheel's hook is set on a thread");
        const auto turn = [thread](int delta) {
            PostThreadMessageW(thread, WM_MOUSEWHEEL, MAKEWPARAM(0, static_cast<WORD>(static_cast<short>(delta))), 0);
        };
        const auto take = [&msg] {
            int got = 0;
            while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
                if (msg.message == WM_MOUSEWHEEL)
                    ++got;
            }
            return got;
        };
        g_wheel.store(0);
        g_wheel_wanted.store(true);
        turn(2 * WHEEL_DELTA);
        turn(-WHEEL_DELTA);
        check(take() == 0 && g_wheel.load() == WHEEL_DELTA,
              "turns counted once each, with their sign, and kept from the game's window (2.1.1)");
        g_wheel_wanted.store(false);
        turn(WHEEL_DELTA);
        check(take() == 1 && g_wheel.load() == WHEEL_DELTA,
              "not counted while the window does not want them, and the game's window gets them");
        stop_wheel();
        g_wheel_wanted.store(true);
        turn(WHEEL_DELTA);
        check(take() == 1 && g_wheel.load() == WHEEL_DELTA && !g_wheel_hook, "nothing counted once the hook is off");
        g_wheel_wanted.store(false);
    }
    // The controller (1.6.0): this program's XInputGetState entry stands in
    // for vodka.exe's, and a controller of the test's for the real ones.
    {
        double x = 0.0, y = 0.0;
        stick_past(32767, 0, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE, x, y);
        const bool full = close_to(x, 1.0, 1e-9) && y == 0.0;
        stick_past(XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE - 1, 0, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE, x, y);
        const bool rest = x == 0.0 && y == 0.0;
        stick_past(32767, 32767, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE, x, y);
        const bool corner = close_to(std::hypot(x, y), 1.0, 1e-9) && close_to(x, y, 1e-9);
        stick_past(0, -20000, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE, x, y);
        check(full && rest && corner && x == 0.0 && y < -0.4 && y > -0.6,
              "the stick: nothing inside its dead zone, 0 to 1 past it, a corner no faster");
        XINPUT_GAMEPAD g{};
        const bool idle = !pad_used(pad_bits(g), 0);
        g.wButtons = XINPUT_GAMEPAD_A;
        const uint32_t a = pad_bits(g);
        const bool press = pad_used(a, 0) && !pad_used(a, a);
        g.sThumbLX = 20000;
        const bool stick = pad_used(pad_bits(g), a);
        g = XINPUT_GAMEPAD{};
        g.sThumbRY = 3000;
        g.bLeftTrigger = 20;
        const bool resting = !pad_used(pad_bits(g), 0);
        g.bRightTrigger = 255;   // a pedal resting pressed
        const uint32_t pedal = pad_bits(g);
        check(idle && press && stick && resting && pad_used(pedal, 0) && !pad_used(pedal, pedal),
              "a controller is used: a new press, or a stick or trigger gone past rest (one resting there: once)");

        // Frames of the card and the window (pad_frame).
        {
            PadFrames f;
            WORD pressed = 0;
            bool used = false;
            PadRead in;
            in.buttons = XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_DPAD_RIGHT;
            PadRead out = pad_frame(f, in, false, false, pressed, used);
            const bool from_before = pressed == 0 && out.buttons == 0 && !used;
            out = pad_frame(f, in, true, false, pressed, used);
            const bool still = pressed == 0 && out.buttons == 0;
            in.buttons = 0;
            (void)pad_frame(f, in, true, false, pressed, used);
            in.buttons = XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_DPAD_RIGHT;
            out = pad_frame(f, in, true, false, pressed, used);
            check(from_before && still && pressed == in.buttons && out.buttons == in.buttons && used,
                  "the controller: down from before is no press and moves nothing, until let go");
            // VISE's menu opens (it keeps the D-pad, A, B and X), and B closes it.
            in.buttons = XINPUT_GAMEPAD_LEFT_SHOULDER;
            in.x = 0.8;
            out = pad_frame(f, in, true, true, pressed, used);
            const bool menu = pressed == 0 && out.buttons == 0 && out.x == 0.0 && !out.any && !used;
            in.buttons = XINPUT_GAMEPAD_B;
            in.x = 0.0;
            out = pad_frame(f, in, true, false, pressed, used);
            const bool closed = pressed == 0 && out.buttons == 0;
            out = pad_frame(f, in, true, false, pressed, used);
            const bool held_on = pressed == 0 && out.buttons == 0;
            in.buttons = 0;
            (void)pad_frame(f, in, true, false, pressed, used);
            in.buttons = XINPUT_GAMEPAD_B;
            (void)pad_frame(f, in, true, false, pressed, used);
            check(menu && closed && held_on && pressed == XINPUT_GAMEPAD_B,
                  "VISE's menu open: nothing; the B that closed it is no press until let go");
            // The right stick pushed when the window opens, then let back.
            PadFrames g2;
            in = PadRead{};
            in.y = 0.9;
            out = pad_frame(g2, in, false, false, pressed, used);
            const bool stick_held = out.y == 0.0 && !used;
            out = pad_frame(g2, in, true, false, pressed, used);
            const bool stick_still = out.y == 0.0 && !used;
            in.y = 0.0;
            (void)pad_frame(g2, in, true, false, pressed, used);
            in.y = 0.9;
            out = pad_frame(g2, in, true, false, pressed, used);
            const bool stick_new = out.y == 0.9 && used;
            out = pad_frame(g2, in, true, false, pressed, used);
            check(stick_held && stick_still && stick_new && out.y == 0.9 && !used,
                  "the right stick pushed from before moves nothing until back; a new push moves (and is used once)");
            // (1.8.0) A trigger pressed when the window opens (a pedal resting
            // pressed), then let go; the other pressed anew.
            PadFrames t2;
            in = PadRead{};
            in.rt = 1.0;
            out = pad_frame(t2, in, false, false, pressed, used);
            const bool trigger_held = out.rt == 0.0 && !used;
            out = pad_frame(t2, in, true, false, pressed, used);
            const bool trigger_still = out.rt == 0.0 && !used;
            in.lt = 0.7;
            out = pad_frame(t2, in, true, false, pressed, used);
            const bool other_new = out.lt == 0.7 && out.rt == 0.0 && used;
            in.rt = 0.0;
            (void)pad_frame(t2, in, true, false, pressed, used);
            in.rt = 0.6;
            out = pad_frame(t2, in, true, false, pressed, used);
            const bool trigger_new = out.rt == 0.6 && used;
            out = pad_frame(t2, in, true, true, pressed, used);
            check(trigger_held && trigger_still && other_new && trigger_new && out.lt == 0.0 && out.rt == 0.0 && !used,
                  "a trigger pressed from before does nothing until let go; one pressed anew works (and is used once); "
                  "nothing while VISE's menu has the controller");
        }

        XINPUT_STATE probe{};
        (void)ask_pad(0, &probe);
        HMODULE self = GetModuleHandleW(nullptr);
        HMODULE xinput = GetModuleHandleW(L"xinput1_4.dll");
        void* const xinput_fn = xinput ? reinterpret_cast<void*>(GetProcAddress(xinput, "XInputGetState")) : nullptr;
        const auto slots = import_slots(self, "xinput1_4.dll", "XInputGetState", xinput_fn);
        check(slots.size() == 1 && *slots.front() == xinput_fn, "the test's XInputGetState entry is found");
        check(!g_pad_ok.load() && read_pads().buttons == 0 && !read_pads().any && !pad_live(),
              "before: no controller read");
        check(hold_pad(self).empty() && g_pad_ok.load() && !slots.empty() &&
                  *slots.front() == reinterpret_cast<void*>(&held_xinput) && hold_pad(self).empty() &&
                  g_pad_slots.size() == 1 && g_xinput.load() == reinterpret_cast<XInputFn>(xinput_fn),
              "the controller's entry points at the hold, once");
        const XInputFn real = g_xinput.load();
        g_xinput.store(&fake_xinput);
        constexpr WORD kDown = XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_RIGHT_THUMB;
        g_fake_buttons = kDown;
        g_fake_rx = 20000;
        g_pad_mode.store(0);
        XINPUT_STATE pad_state{};
        DWORD got = ask_pad(0, &pad_state);
        check(got == ERROR_SUCCESS && pad_state.Gamepad.wButtons == kDown && pad_state.Gamepad.sThumbRX == 20000 &&
                  g_pad_seen[0].load() && g_pad_mode.load() == 1 && pad_live(),
              "not held: the controller as it is; its slot seen, it counts as used, and VODKA asks through the plugin");
        const uint64_t asked = g_pad_asked.load();
        g_pad_asked.store(GetTickCount64() - kPadAskedMs - 1);
        const bool stale = !pad_live();
        g_pad_asked.store(asked);
        check(stale && pad_live(), "VODKA not asking lately (SDL3.dll reads them): no controller for the window");
        const DWORD packet = pad_state.dwPacketNumber;
        XINPUT_STATE none{};
        check(ask_pad(1, &none) == ERROR_DEVICE_NOT_CONNECTED && !g_pad_seen[1].load(),
              "a slot without one: as Windows says");
        kbm_used();
        g_fake_rx = 0;
        (void)ask_pad(0, &pad_state);
        check(g_pad_mode.load() == 0, "the same buttons held, nothing new: still the keyboard's");
        g_fake_rx = 20000;
        hold_input(60000);
        got = ask_pad(0, &pad_state);
        check(got == ERROR_SUCCESS && pad_state.Gamepad.wButtons == 0 && pad_state.Gamepad.sThumbRX == 0 &&
                  pad_state.dwPacketNumber != packet,
              "held: nothing down, under a packet number of its own");
        const DWORD held_packet = pad_state.dwPacketNumber;
        const PadRead window = read_pads();
        check(window.any && window.buttons == kDown && window.x > 0.4 && window.y == 0.0 && window.held,
              "held: the window reads the controller itself");
        let_go();
        take_buttons(kPadOpen, 60000);
        got = ask_pad(0, &pad_state);
        check(got == ERROR_SUCCESS && pad_state.Gamepad.wButtons == XINPUT_GAMEPAD_A && pad_state.Gamepad.sThumbRX == 20000 &&
                  pad_state.dwPacketNumber != held_packet,
              "the card: only the right stick's click kept");
        g_take_until.store(0);
        got = ask_pad(0, &pad_state);
        check(got == ERROR_SUCCESS && pad_state.Gamepad.wButtons == XINPUT_GAMEPAD_A,
              "the card gone: the click it took stays kept while held");
        g_fake_buttons = XINPUT_GAMEPAD_A;
        (void)ask_pad(0, &pad_state);
        g_fake_buttons = kDown;
        got = ask_pad(0, &pad_state);
        check(got == ERROR_SUCCESS && pad_state.Gamepad.wButtons == kDown, "let go and clicked again: all of it");
        g_fake_buttons = XINPUT_GAMEPAD_Y;
        g_fake_rx = 0;
        const bool y_held = read_pads().held;
        g_fake_buttons = XINPUT_GAMEPAD_START;
        g_fake_lx = 30000;
        g_fake_lt = 255;
        const bool other = !read_pads().held;
        g_fake_buttons = XINPUT_GAMEPAD_B;
        const bool b = read_pads().held;
        g_fake_buttons = 0;
        g_fake_rx = -20000;
        const bool rs = read_pads().held;
        g_fake_rx = 0;
        g_fake_lx = 0;
        g_fake_lt = 0;
        check(other && b && y_held && rs && !read_pads().held,
              "held once it closes: the window's buttons (Y too, since 1.8.0) and the right stick, not Start, the "
              "left stick or a trigger");
        // VISE's menu keeps the controller's buttons (its stand-in says which).
        const bool vise_none = !pad_taken_by_vise();
        g_pad_mask.store(&fake_mask);
        g_fake_mask = 0;
        const bool vise_closed = !pad_taken_by_vise();
        g_fake_mask = XINPUT_GAMEPAD_A | XINPUT_GAMEPAD_B;
        const bool vise_open = pad_taken_by_vise();
        g_fake_mask = 0;
        check(vise_none && vise_closed && vise_open, "VISE's menu open: it has the controller");
        g_xinput.store(real);
        unhold_pad();
        check(!slots.empty() && *slots.front() == xinput_fn && g_pad_slots.empty() && !g_pad_ok.load() &&
                  !read_pads().any,
              "put back: the entry as it was, and the controller no longer read");
    }

    remove_folder(folder);
    check(GetFileAttributesW(folder.c_str()) == INVALID_FILE_ATTRIBUTES, "test folder removed");
    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}

#endif
