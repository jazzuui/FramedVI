// PhoneWallpaper.asi: phone wallpapers from your photos. A VISE native plugin
// for GTA VI (1.0.2.1) running under VODKA.
//
// Adds a "Wallpaper" tile to the phone's home grid. Each tap sets the next
// photo as the phone's wallpaper: the newest first (a photo taken since the
// last tap goes straight to it), then older ones, then the phone's own
// wallpaper, then round again.
//
// Photos: the ones taken with the phone's Camera app. The game keeps its
// gallery in the title's storage folder,
//   %LOCALAPPDATA%\larp\data\7952987A\storage (LARP_DATA_DIR moves it),
// one file per photo and size (see "gallery" below); of a photo's sizes the
// one that keeps the most of the phone screen's shape is used. A folder of
// your own pictures (PNG, JPEG or BMP) can be offered as well (settings). A
// picture is read, cut to the phone screen's shape (its middle) and scaled
// on a thread of ours, then handed to VISE as pixels (picture_rgba): nothing
// is written into the game's or VISE's folders.
//
// Settings: <mods>\PhoneWallpaper\PhoneWallpaper.ini (written with its
// defaults when missing); the picture chosen is kept in state.ini beside it
// and set again at the next start. <mods> is LARP_MODS_DIR, or
// %LOCALAPPDATA%\larp\mods.
//
// From the Gallery (1.3.0): with one of your photos open in the phone's
// Gallery app (My Photos), P (gallery_key) opens the wallpaper window (1.4.0):
// the photo with the part the phone will show outlined (the rest dimmed), and
// a phone showing that part. J L I K move the part, U O zoom, Ö fits it again
// (1.4.1; 1.4.0 had 4 6 8 2, 7 9 and 5), P sets it as the wallpaper and N
// closes the window; state.ini keeps the part. The photo is read from its
// gallery file (see "gallery"). The pictures the game comes with (Personal
// and the other albums) are not offered: under VODKA they live on the graphics
// card only, out of a plugin's reach.
//
// Keys: VODKA reads the keyboard for the game itself, so the game sees every
// key the window uses; nothing can hold them back without changing VODKA.
// VODKA turns the arrows, WASD, IJKL, Enter, Space, Esc, Backspace, Tab and
// more into the controller and takes [ ] and F5-F10; VISE's menu is Insert.
// In the Gallery's photo view, where the window opens, I J K L (the right
// stick) and U O do nothing in the game (the player tried them), so the
// window uses them. A key can also be named by the character it types without
// Shift: Ö is the key that types it on the keyboard's layout (VK_OEM_3 on a
// Finnish one). A card at the left of the screen offers P while a photo is
// open. The window and the card are drawn on VISE's overlay; the photo in it
// is a canvas of VISE's (vise_core_get_ui_bridge).
//
// Mod Settings (1.5.0): the pause menu's Mod Settings page (ModSettings.asi)
// lists this mod and changes its keys. modsettings.ini beside the settings
// tells it which keys there are (written at start when it is missing or not
// this version's); the page writes a changed key into PhoneWallpaper.ini, and
// the keys are read again within half a second of the file changing (the
// other settings still at the next start). The keys a setting can name are
// the page's too (modsettings.hpp).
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
// Build: build.cmd (MSVC, x64), with VISE's sdk/include and core/include and
// modsettings.hpp (all in include\).

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <intrin.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <vise.h>
#include <vise/game_ui.hpp>
#include <modsettings.hpp>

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

constexpr const char* kVersion = "1.5.2";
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
constexpr const char* kAppName = "phone_wallpaper";
constexpr const char* kAppLabel = "Wallpaper";
constexpr const char* kIconName = "phone_wallpaper_icon";
constexpr int32_t kNoticeTip = 0;
// VISE refuses wallpaper pictures over 2048 px a side.
constexpr uint32_t kMaxSide = 2048;
// The most a wallpaper is zoomed into its picture (the wallpaper window).
constexpr double kMaxZoom = 4.0;
// The window's copy of a photo: at most this big (VISE's canvases: 1024 a
// side, a million pixels).
constexpr uint32_t kPreviewSide = 1024;
constexpr double kPreviewPixels = 1024.0 * 1024.0;

// Why a picture is being read.
enum Why : uint8_t { kRestore = 0, kTap = 1, kGallery = 2 };

// The wallpaper window's keys, in the settings' order.
enum EditorKey : int { kLeft = 0, kRight, kUp, kDown, kZoomOut, kZoomIn, kFit, kCancel, kEditorKeys };
const wchar_t* const kEditorKeyNames[kEditorKeys] = {L"move_left_key", L"move_right_key", L"move_up_key",
                                                     L"move_down_key", L"zoom_out_key",   L"zoom_in_key",
                                                     L"fit_key",       L"cancel_key"};
const wchar_t* const kEditorKeyDefaults[kEditorKeys] = {L"J", L"L", L"I", L"K", L"U", L"O", L"\u00D6", L"N"};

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
// whenever PhoneWallpaper.ini changes (the pause menu's Mod Settings page
// writes it): each read makes a new Keys, handed to the threads whole.
struct Keys {
    uint32_t gallery = 'P';       // opens the wallpaper window, and sets the photo there (0: off)
    std::string gallery_name = "P";
    // The wallpaper window's keys (EditorKey order; 0: none) and their labels.
    // (Ö: the key that types it on a Nordic layout.)
    uint32_t editor[kEditorKeys] = {'J', 'L', 'I', 'K', 'U', 'O', VK_OEM_3, 'N'};
    std::string labels[kEditorKeys] = {"J", "L", "I", "K", "U", "O", "\xC3\x96", "N"};
};

struct Settings {
    bool camera = true;           // the photos of the phone's Camera app
    std::wstring gallery;         // where the game keeps them
    std::wstring pictures;        // a folder of the player's own pictures (empty: none)
    double aspect = 0.64;         // width / height of the part shown
    uint32_t max_height = 1280;   // the tallest a wallpaper is kept
    bool tips = true;             // a tip naming the picture after each tap
    Keys keys;
};

const char kDefaultSettings[] =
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

// Added in 1.3.0 (appended to a file an older version wrote).
const char kGallerySettings[] =
    "\r\n"
    "; gallery_key: with a photo of yours open in the phone's Gallery app (My Photos),\r\n"
    ";   opens the wallpaper window; in the window it sets the photo as the wallpaper.\r\n"
    ";   A letter, a digit, Num0-Num9, F1-F24 (not F5-F10, VODKA's), Delete, Home,\r\n"
    ";   End, PageUp or PageDown. Empty: off.\r\n"
    "gallery_key=P\r\n";

// Added in 1.4.0 (its keys as 1.4.1 has them).
const char kEditorSettings[] =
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

// `block` (settings a version adds to a file) without the lines of keys `text`
// has already: a key the pause menu's Mod Settings page added at the end of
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

// Brings a settings file an older version wrote up to this one; false: as it was.
bool upgrade_settings(std::string& text)
{
    const std::string before = text;
    if (text.find("gallery_key") == std::string::npos) {
        if (!text.empty() && text.back() != '\n')
            text += "\r\n";
        text += missing_lines(std::string(kGallerySettings) + kEditorSettings, text);
        return true;
    }
    if (const auto at = text.find(kGallerySettings130); at != std::string::npos) {
        // The comment only: the first four lines of kGallerySettings after its "\r\n".
        const std::string fresh(kGallerySettings + 2, std::strlen(kGallerySettings) - 2 -
                                                          std::strlen("gallery_key=P\r\n"));
        text.replace(at, std::strlen(kGallerySettings130), fresh);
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
    // 1.4.0's keys, as it wrote them: the ones of now.
    if (const auto at = text.find(kEditorSettings140); at != std::string::npos)
        text.replace(at, std::strlen(kEditorSettings140), kEditorSettings);
    return text != before;
}

// The keys a setting can name, and how the screen names them: shared with the
// pause menu's Mod Settings page (ModSettings.asi), so the two agree on every
// key (modsettings.hpp). A letter, a digit, Num0-Num9, F1-F24 (not F5-F10,
// VODKA's), Delete, Home, End, PageUp, PageDown, or the key that types a
// character without Shift on the keyboard's layout (not VODKA's [ and ]).
using modsettings::is_key;
using modsettings::key_code;
using modsettings::key_label;
using modsettings::key_name;
using modsettings::keyboard_layouts;
using modsettings::layout_key;
using modsettings::same_key;

std::wstring mod_folder()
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
    return mods + L"\\PhoneWallpaper";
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
        const auto path = folder + L"\\PhoneWallpaper.ini";
        if (auto bytes = read_file(path, 64 * 1024)) {
            // Upgraded first, so this run has the settings it writes.
            if (upgrade_settings(*bytes))
                write_file(path, *bytes);
            pairs = parse_pairs(*bytes);
        } else if (make_folders(folder)) {
            write_file(path, std::string(kDefaultSettings) + kGallerySettings + kEditorSettings);
        }
    }
    settings.camera = !is_off(lookup(pairs, L"camera", L"1"));
    settings.gallery = gallery_folder();
    settings.pictures = lookup(pairs, L"pictures");
    while (!settings.pictures.empty() &&
           (settings.pictures.back() == L'\\' || settings.pictures.back() == L'/'))
        settings.pictures.pop_back();
    const double aspect = _wtof(lookup(pairs, L"aspect", L"0.64").c_str());
    if (aspect >= 0.2 && aspect <= 5.0)
        settings.aspect = aspect;
    const long height = _wtol(lookup(pairs, L"max_height", L"1280").c_str());
    if (height >= 64)
        settings.max_height = static_cast<uint32_t>(std::min<long>(height, kMaxSide));
    settings.tips = !is_off(lookup(pairs, L"tips", L"1"));
    settings.keys = read_keys(pairs);
    return settings;
}

// What the pause menu's Mod Settings page (ModSettings.asi) shows of this mod:
// modsettings.ini beside the settings (its form: modsettings.hpp). The keys
// in the settings' order, with what each does.
std::string mod_info_text()
{
    static const char* const editor_names[kEditorKeys] = {"Move left", "Move right", "Move up",       "Move down",
                                                          "Zoom out",  "Zoom in",    "Fit the photo", "Cancel"};
    static const char* const editor_about[kEditorKeys] = {
        "In the wallpaper window: moves the part the phone shows to the left.",
        "In the wallpaper window: moves the part the phone shows to the right.",
        "In the wallpaper window: moves the part the phone shows up.",
        "In the wallpaper window: moves the part the phone shows down.",
        "In the wallpaper window: shows more of the photo.",
        "In the wallpaper window: shows less of the photo, bigger.",
        "In the wallpaper window: back to the most of the photo, in the middle.",
        "In the wallpaper window: closes it and keeps the wallpaper as it was."};
    std::string text = std::string(
                           "; What the pause menu's Mod Settings page (ModSettings.asi) shows of PhoneWallpaper.\r\n"
                           "; PhoneWallpaper writes this file at start: a change here is not kept. The keys\r\n"
                           "; themselves are in PhoneWallpaper.ini.\r\n"
                           "[mod]\r\n"
                           "name=Phone Wallpaper\r\n"
                           "version=") +
                       kVersion +
                       "\r\n"
                       "about=Your camera photos as the phone's wallpaper: the Wallpaper app on the phone's home "
                       "screen, or the wallpaper window from the Gallery.\r\n"
                       "file=PhoneWallpaper.ini\r\n"
                       "live=1\r\n"
                       "\r\n"
                       "[key]\r\n"
                       "id=gallery_key\r\n"
                       "name=Wallpaper window\r\n"
                       "about=With a photo of yours open in the phone's Gallery: opens the wallpaper window. In the "
                       "window: sets the photo as the wallpaper.\r\n"
                       "default=P\r\n";
    for (int k = 0; k < kEditorKeys; ++k) {
        text += "\r\n[key]\r\nid=" + utf8(kEditorKeyNames[k]) + "\r\nname=" + editor_names[k] +
                "\r\nabout=" + editor_about[k] + "\r\ndefault=" + utf8(kEditorKeyDefaults[k]) + "\r\n";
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

// PhoneWallpaper.ini's last write (false: it can't be looked at now).
bool settings_written(const std::wstring& folder, FILETIME& written)
{
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (folder.empty() ||
        !GetFileAttributesExW((folder + L"\\PhoneWallpaper.ini").c_str(), GetFileExInfoStandard, &data))
        return false;
    written = data.ftLastWriteTime;
    return true;
}

// The keys for the log: "P; J L I K U O Ö N" (a key that is off: -).
std::string keys_text(const Keys& keys)
{
    std::string text = keys.gallery ? keys.gallery_name : "-";
    for (int k = 0; k < kEditorKeys; ++k)
        text += (k == 0 ? "; " : " ") + (keys.editor[k] ? keys.labels[k] : std::string("-"));
    return text;
}

// -------------------------------------------------------------- state ----

// What a tap chose last. `current` empty: the phone's own wallpaper.
struct State {
    std::wstring current;
    uint64_t current_stamp = 0;
    uint64_t newest_stamp = 0;   // the newest picture's stamp at the last tap
    uint64_t own_key = 0;        // the phone's own wallpaper, as last read (0: never)
    // The part of `current` shown: zoom 1..kMaxZoom of the largest part with
    // the screen's shape; x and y -1..1 across the room left (0: the middle).
    double zoom = 1.0;
    double x = 0.0;
    double y = 0.0;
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
        state.newest_stamp = _wcstoui64(lookup(pairs, L"newest_stamp", L"0").c_str(), nullptr, 10);
        state.own_key = _wcstoui64(lookup(pairs, L"own", L"0").c_str(), nullptr, 16);
        state.zoom = number(lookup(pairs, L"zoom", L"1"), 1.0, kMaxZoom, 1.0);
        state.x = number(lookup(pairs, L"x", L"0"), -1.0, 1.0, 0.0);
        state.y = number(lookup(pairs, L"y", L"0"), -1.0, 1.0, 0.0);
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
    std::string text = "; PhoneWallpaper: the picture the Wallpaper tile chose last (empty: the\r\n"
                       "; phone's own) and the phone's own wallpaper. Kept by the plugin.\r\n";
    text += "current=" + utf8(state.current) + "\r\n";
    text += "current_stamp=" + std::to_string(state.current_stamp) + "\r\n";
    text += "newest_stamp=" + std::to_string(state.newest_stamp) + "\r\n";
    if (state.own_key)
        text += "own=" + hex(state.own_key) + "\r\n";
    char part[96];
    std::snprintf(part, sizeof part, "zoom=%.3f\r\nx=%.3f\r\ny=%.3f\r\n", state.zoom, state.x, state.y);
    text += part;
    return write_file(folder + L"\\state.ini", text);
}

// ----------------------------------------------------------- pictures ----

struct Picture {
    std::wstring name;    // a camera photo: "camera:<uid>"; else the file's name
    uint64_t stamp = 0;   // when taken (camera) or last written: 100 ns ticks since 1601
    std::wstring path;    // the file read
    bool camera = false;  // a photo of the game's gallery (a JPEG inside its container)
    uint32_t width = 0;   // a camera photo's size, as its file says (0: not said)
    uint32_t height = 0;
};

// Whether `a` sorts as newer than `b`: later stamp, then the later name.
bool newer(const Picture& a, const Picture& b)
{
    if (a.stamp != b.stamp)
        return a.stamp > b.stamp;
    return StrCmpLogicalW(a.name.c_str(), b.name.c_str()) > 0;
}

bool is_picture_name(const std::wstring& name)
{
    const auto dot = name.find_last_of(L'.');
    if (dot == std::wstring::npos)
        return false;
    const auto ext = lower(name.substr(dot));
    return ext == L".png" || ext == L".jpg" || ext == L".jpeg" || ext == L".bmp";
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

// The pictures (PNG, JPEG, BMP) in `folder`.
void list_folder(const std::wstring& folder, std::vector<Picture>& list)
{
    each_file(folder, L"*", [&](const WIN32_FIND_DATAW& found) {
        std::wstring name = found.cFileName;
        if (is_picture_name(name))
            list.push_back({name, write_stamp(found), folder + L"\\" + name, false});
    });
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

// Everything a tap can show, newest first.
std::vector<Picture> list_pictures(const Settings& settings)
{
    std::vector<Picture> list;
    if (settings.camera)
        list_camera(settings.gallery, settings.aspect, list);
    list_folder(settings.pictures, list);
    std::sort(list.begin(), list.end(), newer);
    return list;
}

// How a tip calls a picture: a camera photo by when it was taken.
std::string tip_name(const Picture& picture)
{
    if (!picture.camera)
        return utf8(picture.name);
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

// What a tap shows next: a picture, or nothing for the phone's own
// wallpaper. Newest first; a picture newer than any seen at the last tap
// goes first; past the oldest comes the phone's own, then round again.
std::optional<Picture> next_picture(const std::vector<Picture>& list, const State& state)
{
    if (list.empty())
        return std::nullopt;
    const auto& newest = list.front();
    if (state.current.empty() || newest.stamp > state.newest_stamp)
        return newest;
    const Picture current{state.current, state.current_stamp};
    for (const auto& picture : list) {
        if (newer(current, picture))
            return picture;
    }
    return std::nullopt;
}

// The position of `name` in `list` (1-based), 0 when not there.
std::size_t position(const std::vector<Picture>& list, const std::wstring& name)
{
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].name == name)
            return i + 1;
    }
    return 0;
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

// Zooms the part `factor` times (above 1: in), about its middle.
void zoom_part(double width, double height, double aspect, PartState& s, double factor)
{
    const Box before = crop_part(width, height, aspect, s.zoom, s.x, s.y);
    if (before.w <= 0.0 || !(factor > 0.0))
        return;
    const double cx = before.x + before.w / 2.0, cy = before.y + before.h / 2.0;
    s.zoom = std::clamp(s.zoom * factor, 1.0, kMaxZoom);
    if (s.zoom < 1.0005)
        s.zoom = 1.0;
    const Box after = crop_part(width, height, aspect, s.zoom, 0.0, 0.0);
    const double room_x = width - after.w, room_y = height - after.h;
    s.x = room_x >= 1.0 ? std::clamp(2.0 * (cx - after.w / 2.0) / room_x - 1.0, -1.0, 1.0) : 0.0;
    s.y = room_y >= 1.0 ? std::clamp(2.0 * (cy - after.h / 2.0) / room_y - 1.0, -1.0, 1.0) : 0.0;
}

// ------------------------------------------------------------ decoding ----

struct Job {
    uint64_t serial = 0;
    Picture picture;
    double aspect = 0.64;
    uint32_t max_height = 1280;
    bool tapped = false;
    uint8_t why = kRestore;
    std::string tip;              // said once it is set (empty: the usual)
    double zoom = 1.0;            // the part shown (State)
    double x = 0.0;
    double y = 0.0;
    bool preview = false;         // the whole picture, small, for the wallpaper window
};

struct Decoded {
    uint64_t serial = 0;
    Picture picture;
    bool tapped = false;
    uint8_t why = kRestore;
    std::string tip;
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
    UINT width = 0;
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
        error = hresult_text("opening the picture", hr);
        return false;
    }
    hr = o.decoder->GetFrame(0, &o.frame);
    if (SUCCEEDED(hr))
        hr = o.frame->GetSize(&o.width, &o.height);
    if (FAILED(hr) || o.width == 0 || o.height == 0) {
        error = FAILED(hr) ? hresult_text("reading the picture", hr) : "the picture is empty";
        return false;
    }
    return true;
}

// Scales `source` (w x h) to out_w x out_h into `out`: tight RGBA8, opaque.
bool to_rgba(IWICImagingFactory* factory, IWICBitmapSource* source, UINT w, UINT h, UINT out_w, UINT out_h,
             Decoded& out)
{
    HRESULT hr = S_OK;
    ComPtr<IWICBitmapSource> scaled = source;
    if (out_w != w || out_h != h) {
        ComPtr<IWICBitmapScaler> scaler;
        hr = factory->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(hr)) {
            hr = scaler->Initialize(source, out_w, out_h, WICBitmapInterpolationModeHighQualityCubic);
            if (FAILED(hr))
                hr = scaler->Initialize(source, out_w, out_h, WICBitmapInterpolationModeFant);
        }
        if (FAILED(hr)) {
            out.error = hresult_text("scaling", hr);
            return false;
        }
        scaled = scaler;
    }
    ComPtr<IWICFormatConverter> converter;
    hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr))
        hr = converter->Initialize(scaled.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr,
                                   0.0, WICBitmapPaletteTypeMedianCut);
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
    hr = converter->CopyPixels(nullptr, out_w * 4u, static_cast<UINT>(out.rgba.size()), out.rgba.data());
    if (FAILED(hr)) {
        out.rgba.clear();
        out.error = hresult_text("reading the pixels", hr);
        return false;
    }
    // A wallpaper has nothing to see through.
    for (std::size_t i = 3; i < out.rgba.size(); i += 4)
        out.rgba[i] = 0xFF;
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

// Reads a picture and cuts the part shown out of it (crop_part), scaled to at
// most `max_height` tall (and kMaxSide wide): tight RGBA8, opaque. A preview
// job gets the whole picture instead, small (preview_size).
Decoded decode(IWICImagingFactory* factory, const Job& job)
{
    Decoded out;
    out.serial = job.serial;
    out.picture = job.picture;
    out.tapped = job.tapped;
    out.why = job.why;
    out.tip = job.tip;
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
    if (job.preview) {
        UINT out_w = 0, out_h = 0;
        preview_size(width, height, out_w, out_h);
        to_rgba(factory, o.frame.Get(), width, height, out_w, out_h, out);
        return out;
    }

    const Box part = crop_part(width, height, job.aspect, job.zoom, job.x, job.y);
    const WICRect rect{static_cast<INT>(part.x), static_cast<INT>(part.y), static_cast<INT>(part.w),
                       static_cast<INT>(part.h)};
    ComPtr<IWICBitmapClipper> clipper;
    HRESULT hr = factory->CreateBitmapClipper(&clipper);
    if (SUCCEEDED(hr))
        hr = clipper->Initialize(o.frame.Get(), &rect);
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
    to_rgba(factory, clipper.Get(), static_cast<UINT>(part.w), static_cast<UINT>(part.h), out_w, out_h, out);
    return out;
}

// The tile icon: a round sunset-coloured badge with a white "photo" glyph
// (frame, sun, two hills); 128x128 RGBA, 4x4 supersampled.
std::vector<uint8_t> make_icon(uint32_t size)
{
    const double s = static_cast<double>(size) / 128.0;
    auto inside_round_rect = [](double x, double y, double x0, double y0, double x1, double y1,
                                double r) {
        const double cx = std::min(std::max(x, x0 + r), x1 - r);
        const double cy = std::min(std::max(y, y0 + r), y1 - r);
        return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r;
    };
    // Colour and coverage at a point, in 128-unit space.
    auto sample = [&](double x, double y, double rgba[4]) {
        const double c = 64.0, radius = 62.0;
        const double d = std::hypot(x - c, y - c);
        if (d > radius) {
            rgba[0] = rgba[1] = rgba[2] = rgba[3] = 0.0;
            return;
        }
        static constexpr double top[3] = {255, 154, 72};
        static constexpr double mid[3] = {236, 72, 120};
        static constexpr double bot[3] = {110, 60, 190};
        const double t = y / 128.0;
        for (int i = 0; i < 3; ++i) {
            rgba[i] = t < 0.5 ? top[i] + (mid[i] - top[i]) * (t / 0.5)
                              : mid[i] + (bot[i] - mid[i]) * ((t - 0.5) / 0.5);
            if (d > radius - 3.0)
                rgba[i] += (255.0 - rgba[i]) * 0.35;
        }
        rgba[3] = 255.0;
        auto white = [&] { rgba[0] = rgba[1] = rgba[2] = 255.0; };
        const double x0 = 34, y0 = 40, x1 = 94, y1 = 88;
        const bool outer = inside_round_rect(x, y, x0, y0, x1, y1, 9);
        const bool inner = inside_round_rect(x, y, x0 + 6, y0 + 6, x1 - 6, y1 - 6, 4);
        if (outer && !inner) {
            white();
            return;
        }
        if (inner) {
            if (std::hypot(x - 77, y - 57) <= 6.5) {
                white();
                return;
            }
            const double floor = y1 - 6;
            if (y <= floor) {
                const double h1 = floor - 26 + std::abs(x - 52) * 1.05;
                const double h2 = floor - 17 + std::abs(x - 74) * 1.0;
                if (y >= h1 || y >= h2)
                    white();
            }
        }
    };
    constexpr int ss = 4;
    std::vector<uint8_t> pixels(static_cast<std::size_t>(size) * size * 4u);
    for (uint32_t py = 0; py < size; ++py) {
        for (uint32_t px = 0; px < size; ++px) {
            double acc[4] = {0, 0, 0, 0};
            for (int sy = 0; sy < ss; ++sy) {
                for (int sx = 0; sx < ss; ++sx) {
                    double rgba[4];
                    sample((px + (sx + 0.5) / ss) / s, (py + (sy + 0.5) / ss) / s, rgba);
                    for (int i = 0; i < 3; ++i)
                        acc[i] += rgba[i] * rgba[3];
                    acc[3] += rgba[3];
                }
            }
            uint8_t* out = &pixels[(static_cast<std::size_t>(py) * size + px) * 4u];
            for (int i = 0; i < 3; ++i)
                out[i] = acc[3] > 0 ? static_cast<uint8_t>(acc[i] / acc[3] + 0.5) : 0;
            out[3] = static_cast<uint8_t>(acc[3] / (ss * ss) + 0.5);
        }
    }
    return pixels;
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
};

// What the window shows.
struct EditorScreen {
    std::string name;                 // the photo's
    uint32_t width = 0;               // the photo's size; 0: not known yet
    uint32_t height = 0;
    double aspect = 0.64;             // the phone screen's (width / height)
    PartState part;
    std::string note;                 // where the photo is not shown: why
    std::vector<KeyHint> keys;
};

// Where the window's parts went.
struct EditorLayout {
    float font = 0.0f;
    Box window, photo, frame, phone, screen, shown;
};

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
    const double aspect = s.aspect > 0.0 ? s.aspect : 0.64;

    // The photo: at most about half the screen each way.
    const double pad = f * 1.3, gap = f * 2.0;
    const double title_h = f * 1.6, sub_h = f * 1.35, row_gap = f * 0.9, keys_gap = f * 1.2;
    const double box_w = W * 0.52, box_h = H * 0.5;
    const double scale = std::min(box_w / pic_w, box_h / pic_h);
    const double pw = pic_w * scale, ph = pic_h * scale;
    // The phone beside it, its screen almost as tall as the photo's room.
    const double bezel = f * 0.55, bezel_v = f * 1.3;
    const double sh = box_h * 0.94, sw = sh * aspect;
    const double phone_w = sw + 2.0 * bezel, phone_h = sh + 2.0 * bezel_v;
    const double row_h = std::max(ph, phone_h);
    const double row_w = pw + gap + phone_w;

    // The key list's entries, each as wide as its key caps and its label.
    const float cap_h = f * 1.45f, cap_pad = f * 0.45f, cap_gap = f * 0.3f, label_gap = f * 0.55f,
                entry_gap = f * 1.7f, line_h = f * 2.0f;
    std::vector<double> entry_w(s.keys.size(), 0.0);
    double one_line = 0.0;
    for (std::size_t i = 0; i < s.keys.size(); ++i) {
        double w = 0.0;
        for (const auto& k : s.keys[i].keys) {
            float tw = 0.0f, th = 0.0f;
            paint.measure(k, f, VISE_TEXT_WEIGHT_BOLD, tw, th);
            w += std::max<double>(tw + 2.0f * cap_pad, cap_h) + cap_gap;
        }
        float tw = 0.0f, th = 0.0f;
        paint.measure(s.keys[i].label, f, VISE_TEXT_WEIGHT_REGULAR, tw, th);
        w += (s.keys[i].keys.empty() ? 0.0 : label_gap - cap_gap) + tw;
        entry_w[i] = w;
        one_line += (i ? entry_gap : 0.0) + w;
    }

    // The window: as wide as the photo and the phone, or as the key list on
    // one line and the title row, when the screen has room.
    const float title_size = f * 1.25f, text_size = f * 0.9f;
    const char* const subtitle = "The part inside the outline becomes the phone's wallpaper.";
    float title_w = 0.0f, name_w = 0.0f, sub_w = 0.0f, ignored_h = 0.0f;
    paint.measure("Wallpaper", title_size, VISE_TEXT_WEIGHT_BOLD, title_w, ignored_h);
    if (!s.name.empty())
        paint.measure(s.name, text_size, VISE_TEXT_WEIGHT_REGULAR, name_w, ignored_h);
    paint.measure(subtitle, text_size, VISE_TEXT_WEIGHT_REGULAR, sub_w, ignored_h);
    const double wanted = std::max<double>({one_line, sub_w, title_w + gap + name_w});
    const double content_w = std::max(row_w, std::min(wanted, W * 0.92 - 2.0 * pad));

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
    const double win_h = pad + title_h + sub_h + row_gap + row_h + (lines ? keys_gap + keys_h : 0.0) + pad;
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

    // The photo and the phone, side by side in the middle.
    const double row_top = top + title_h + sub_h + row_gap;
    const double row_left = left + (content_w - row_w) / 2.0;
    L.photo = {row_left, row_top + (row_h - ph) / 2.0, pw, ph};
    L.phone = {row_left + pw + gap, row_top + (row_h - phone_h) / 2.0, phone_w, phone_h};
    L.screen = {L.phone.x + bezel, L.phone.y + bezel_v, sw, sh};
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
    }

    // The phone, showing the part.
    const float round_phone = static_cast<float>(phone_w * 0.13);
    paint.fill(L.phone, {0.02f, 0.02f, 0.025f, 1.0f}, round_phone);
    paint.outline(L.phone, {1.0f, 1.0f, 1.0f, 0.25f}, round_phone, std::max(1.0f, f * 0.08f));
    paint.fill({L.phone.x + phone_w * 0.39, L.phone.y + bezel_v * 0.38, phone_w * 0.22, f * 0.24},
               {1.0f, 1.0f, 1.0f, 0.14f}, f * 0.12f);
    bool on_phone = false;
    if (has_photo && paint.clip && paint.unclip) {
        paint.clip(L.screen);
        on_phone = paint.photo(L.shown);
        paint.unclip();
    }
    if (!on_phone)
        paint.fill(L.screen, {0.13f, 0.13f, 0.16f, 1.0f}, 0.0f);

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
            const double cw = std::max<double>(tw + 2.0f * cap_pad, cap_h);
            paint.fill({cx, cy, cw, cap_h}, {1.0f, 1.0f, 1.0f, 0.13f * a}, f * 0.3f);
            paint.outline({cx, cy, cw, cap_h}, {1.0f, 1.0f, 1.0f, 0.55f * a}, f * 0.3f, std::max(1.0f, f * 0.07f));
            paint.text(cx + (cw - tw) / 2.0, cy + (cap_h - th) / 2.0, k, f, VISE_TEXT_WEIGHT_BOLD,
                       {1.0f, 1.0f, 1.0f, 0.96f * a});
            cx += cw + cap_gap;
        }
        float tw = 0.0f, th = 0.0f;
        paint.measure(e.label, f, VISE_TEXT_WEIGHT_REGULAR, tw, th);
        const double lx0 = e.keys.empty() ? cx : cx - cap_gap + label_gap;
        paint.text(lx0, cy + (cap_h - th) / 2.0, e.label, f, VISE_TEXT_WEIGHT_REGULAR, {1.0f, 1.0f, 1.0f, 0.9f * a});
    }
    return L;
}

// The window's key list for these keys and part.
std::vector<KeyHint> editor_hints(const Keys& keys_now, uint32_t width, uint32_t height, double aspect,
                                  const PartState& part)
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
    add(pair(k[kLeft], k[kRight]), "Left / right", room_x);
    add(pair(k[kUp], k[kDown]), "Up / down", room_y);
    add(pair(k[kZoomOut], k[kZoomIn]), zoom, true);
    add(pair(k[kFit], {}), "Fit", true);
    add(pair(keys_now.gallery_name, {}), "Set as wallpaper", true);
    add(pair(k[kCancel], {}), "Cancel", true);
    return hints;
}

} // namespace

#ifndef PHONE_WALLPAPER_TEST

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
//    asset key is at +0x58).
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

bool plausible(uint64_t a)
{
    return a >= 0x10000 && a < 0x0000800000000000ull;
}

// Copies `n` bytes of the game's memory, or says it could not.
bool rd(uint64_t a, void* to, std::size_t n)
{
    if (!plausible(a))
        return false;
    __try {
        std::memcpy(to, reinterpret_cast<const void*>(static_cast<uintptr_t>(a)), n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

template <typename T>
bool rd(uint64_t a, T& v)
{
    return rd(a, &v, sizeof v);
}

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
    uint32_t screen = 0;
    uint32_t index = 0;     // the picture's place, from 1
    uint32_t count = 0;
    uint32_t hash = 0;      // a photo: JOAAT "gallery_app_<uid>"; 0: one of the game's pictures
    bool picture() const { return open && screen == kGalleryOnePicture && hash != 0; }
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
                rd(f + 0x48, view.hash);
    if (!view.open)
        view = {};
    return true;
}

// What the key card shows (drawn on VISE's overlay thread).
struct HudState {
    bool phone_open = false;
    bool picture = false;        // a photo is open in the Gallery
    std::string key = "P";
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
    uint32_t hash = 0;                // the Gallery photo it was opened on
    std::string name;                 // the photo's, as the window says it
    uint32_t width = 0;               // the photo's size (0: not known yet)
    uint32_t height = 0;
    PartState part;
    std::string note;                 // why there is no photo to show
    // The photo, small, for the overlay thread to hand to VISE once.
    std::vector<uint8_t> pixels;
    uint32_t pixels_w = 0;
    uint32_t pixels_h = 0;
    uint64_t pixels_serial = 0;
};

// The keys the window moves the part with, polled on the overlay thread.
enum HeldKey : int { kHeldLeft = 0, kHeldRight, kHeldUp, kHeldDown, kHeldOut, kHeldIn, kHeldKeys };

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

    uint64_t icon_key = 0;
    uint32_t app_id = 0;
    double next_app = 0.0;
    uint32_t app_tries = 0;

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
    // The keys now: replaced whole when PhoneWallpaper.ini changes (the
    // pause menu's Mod Settings page writes it); each thread takes them with
    // keys_now(). The tick looks at the file's time every half second.
    std::shared_ptr<const Keys> keys;
    FILETIME settings_written{};
    double next_settings = 0.0;
    // Keys, counted on the game window's thread.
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
};

Plugin* g_plugin = nullptr;

void log(vise_log_level_t level, const std::string& text)
{
    if (!g_plugin || !g_plugin->host || !g_plugin->host->log)
        return;
    const std::string line = "[PhoneWallpaper] " + text;
    g_plugin->host->log(g_plugin->host->ctx, level, {line.data(), line.size()});
}

// The keys now, for any thread.
std::shared_ptr<const Keys> keys_now(const Plugin& p)
{
    return std::atomic_load(&p.keys);
}

// Every half second: the keys read again when PhoneWallpaper.ini was written
// since (the pause menu's Mod Settings page changes them while the game
// runs). The other settings wait for the next start.
void watch_settings(Plugin& p)
{
    if (p.clock < p.next_settings)
        return;
    p.next_settings = p.clock + 0.5;
    FILETIME written{};
    if (!settings_written(p.folder, written) || CompareFileTime(&written, &p.settings_written) == 0)
        return;
    const auto bytes = read_file(p.folder + L"\\PhoneWallpaper.ini", 64 * 1024);
    if (!bytes)
        return;   // being written: the next look
    p.settings_written = written;
    std::shared_ptr<const Keys> fresh = std::make_shared<Keys>(read_keys(parse_pairs(*bytes)));
    const std::string now = keys_text(*fresh);
    if (now == keys_text(*keys_now(p)))
        return;
    std::atomic_store(&p.keys, fresh);
    log(VISE_LOG_INFO, "keys read again from PhoneWallpaper.ini: " + now);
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
        log(VISE_LOG_ERROR, "this VISE has no game UI table for native plugins; the tile stays off");
        p.api_refused = true;
        return false;
    }
    vise_gameui_api_v1 table{};
    if (get(&table, static_cast<uint32_t>(sizeof table)) != 1)
        return false;
    if (table.version != VISE_GAMEUI_API_VERSION || !table.ctx || table.size < kNeededTable ||
        !table.phone_app_add || !table.phone_app_poll || !table.phone_wallpaper_set ||
        !table.picture_rgba || !table.picture_release) {
        log(VISE_LOG_ERROR, "VISE's game UI table is older than this plugin needs (version " +
                                std::to_string(table.version) + ", " + std::to_string(table.size) +
                                " bytes); the tile stays off");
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

void queue(Plugin& p, const Picture& picture, bool tapped, uint8_t why = kTap, std::string tip_text = {})
{
    Job job;
    job.serial = ++p.serial;
    job.picture = picture;
    job.aspect = p.settings.aspect;
    job.max_height = p.settings.max_height;
    job.tapped = tapped;
    job.why = tapped ? why : kRestore;
    job.tip = std::move(tip_text);
    job.zoom = p.state.zoom;
    job.x = p.state.x;
    job.y = p.state.y;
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
        // A new home: the phone opened, nothing on it focused yet.
        auto& p = *static_cast<Plugin*>(user);
        p.home = value;
        p.home_at = p.clock;
        p.last_tile = 0;
    }
}

bool is_ours(const Plugin& p, uint64_t key)
{
    if (key == p.icon_key || key == p.shown_key || key == p.ready_key || key == p.slot_keys[0] ||
        key == p.slot_keys[1])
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
        if (d.tapped)
            tip(p, "Wallpaper: could not read " + tip_name(d.picture));
        if (d.why == kGallery)
            hud_message(p, "This picture could not be used");
        drop_ready(p);
        return;
    }
    if (!p.ready_key) {
        // The slot not on the screen now.
        const int slot = p.slot_shown == 0 ? 1 : 0;
        const std::string picture_name = slot ? "phone_wallpaper_b" : "phone_wallpaper_a";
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
                if (d.tapped)
                    tip(p, "Wallpaper: no room for another picture right now");
                drop_ready(p);
                return;
            }
            p.next_apply = p.clock + 2.0;
            return;
        }
        if (status != VISE_OK) {
            log(VISE_LOG_WARN, "VISE did not take '" + name + "': " + status_name(status));
            if (d.tapped)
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
    if (!d.tapped && !p.own_done)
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
        std::snprintf(line, sizeof line, "wallpaper: '%s' (%ux%u from %ux%u)%s", name.c_str(),
                      d.width, d.height, d.source_width, d.source_height,
                      d.tapped ? "" : ", set again from the last run");
        log(VISE_LOG_INFO, line);
    }
    if (d.why == kGallery) {
        tip(p, d.tip.empty() ? "Wallpaper: " + tip_name(d.picture) : d.tip);
        hud_message(p, "Wallpaper set");
    } else if (d.why == kTap) {
        const auto list = list_pictures(p.settings);
        const auto at = position(list, d.picture.name);
        std::string text = "Wallpaper: " + tip_name(d.picture);
        if (at)
            text += " (" + std::to_string(at) + " of " + std::to_string(list.size()) + ")";
        tip(p, text);
    }
    p.ready.reset();
}

// Where the pictures come from, for the log.
std::string sources(const Settings& settings)
{
    std::string text = settings.camera ? "camera photos from '" + utf8(settings.gallery) + "'"
                                       : std::string("camera photos off");
    if (!settings.pictures.empty())
        text += ", pictures from '" + utf8(settings.pictures) + "'";
    return text;
}

void on_tap(Plugin& p)
{
    const auto list = list_pictures(p.settings);
    if (list.empty()) {
        log(VISE_LOG_INFO, "tapped; nothing to show yet (" + sources(p.settings) + ")");
        tip(p, p.settings.camera ? "Wallpaper: no photos yet. Take one with the phone's camera."
                                 : "Wallpaper: no pictures yet.");
        return;
    }
    const auto next = next_picture(list, p.state);
    p.state.newest_stamp = list.front().stamp;
    if (next) {
        p.state.current = next->name;
        p.state.current_stamp = next->stamp;
        p.state.zoom = 1.0;
        p.state.x = 0.0;
        p.state.y = 0.0;
        queue(p, *next, true);
    } else {
        p.state.current.clear();
        p.state.current_stamp = 0;
        const bool was_overridden = p.overridden;
        show_stock(p);
        log(VISE_LOG_INFO, std::string("wallpaper: the phone's own") +
                               (!was_overridden ? " (nothing of ours set in this run)"
                                : p.state.own_key ? " (" + hex(p.state.own_key) + ")"
                                                  : std::string(" (not read; phone_home_background_01)")));
        tip(p, "Wallpaper: the phone's own");
    }
    if (!save_state(p.folder, p.state))
        log(VISE_LOG_WARN, "the choice was not saved in '" + utf8(p.folder) + "'");
}

void add_tile(Plugin& p)
{
    if (!p.icon_key) {
        static const std::vector<uint8_t> icon = make_icon(128);
        uint64_t key = 0;
        const auto status = p.api.picture_rgba(p.api.ctx, kIconName, 128, 128, icon.data(),
                                               icon.size(), &key);
        if (status != VISE_OK) {
            if (++p.app_tries == 60)
                log(VISE_LOG_INFO, std::string("waiting to make the tile's icon (") + status_name(status) + ")");
            p.next_app = p.clock + 1.0;
            return;
        }
        p.icon_key = key;
    }
    uint32_t id = 0;
    const auto status = p.api.phone_app_add(p.api.ctx, kAppName, kAppLabel, p.icon_key, &id);
    if (id != 0 && (status == VISE_OK || status == VISE_ERR_UNAVAILABLE)) {
        p.app_id = id;
        log(VISE_LOG_INFO, "tile added (id " + std::to_string(id) + ")");
        return;
    }
    if (++p.app_tries == 60)
        log(VISE_LOG_INFO, std::string("waiting to add the tile (") + status_name(status) + ")");
    p.next_app = p.clock + (status == VISE_ERR_NOT_SUPPORTED ? 2.0 : 1.0);
}

// ----------------------------------------------------- from the Gallery ----

// The picture chosen from the Gallery, with its part: set it, and keep the choice.
void choose(Plugin& p, const Picture& picture, std::string text, const PartState& part)
{
    p.state.current = picture.name;
    p.state.current_stamp = picture.stamp;
    p.state.zoom = part.zoom;
    p.state.x = part.x;
    p.state.y = part.y;
    queue(p, picture, true, kGallery, std::move(text));
    if (!save_state(p.folder, p.state))
        log(VISE_LOG_WARN, "the choice was not saved in '" + utf8(p.folder) + "'");
}

// The file of the photo open in the Gallery; none (and the player told) when
// it is not there.
std::optional<Picture> gallery_photo(Plugin& p)
{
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
        choose(p, *photo, "Wallpaper: " + tip_name(*photo), PartState{});
    }
}

// ------------------------------------------------- the wallpaper window ----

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
    ++p.preview_serial;   // its photo, still being read, is no longer wanted
    log(VISE_LOG_DEBUG, std::string("wallpaper window closed (") + why + ")");
}

// P with one of the player's photos open in the Gallery: the window, on it.
void open_editor(Plugin& p)
{
    const auto photo = gallery_photo(p);
    if (!photo)
        return;
    Job job;
    job.serial = ++p.preview_serial;
    job.picture = *photo;
    job.preview = true;
    p.preview_worker.post(std::move(job));
    {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        Editor& e = p.editor;
        e.open = true;
        e.serial = p.preview_serial;
        e.photo = *photo;
        e.hash = p.view.hash;
        e.name = tip_name(*photo);
        if (!e.name.empty())
            e.name[0] = static_cast<char>(toupper(static_cast<unsigned char>(e.name[0])));
        e.width = photo->width;
        e.height = photo->height;
        // The wallpaper's own part when it is this photo; else all it can show.
        e.part = PartState{};
        if (p.state.current == photo->name) {
            e.part.zoom = p.state.zoom;
            e.part.x = p.state.x;
            e.part.y = p.state.y;
        }
        e.note.clear();
        e.pixels.clear();
        e.pixels_w = e.pixels_h = 0;
        e.pixels_serial = 0;
    }
    p.editor_open = true;
    p.editor_away = 0;
    p.editing.store(true);
    log(VISE_LOG_INFO, "wallpaper window: photo " + utf8(photo->name));
}

// P in the window: its photo and part become the wallpaper.
void apply_editor(Plugin& p)
{
    Picture photo;
    PartState part;
    {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        photo = p.editor.photo;
        part = p.editor.part;
    }
    close_editor(p, "set");
    char line[160];
    std::snprintf(line, sizeof line, " (zoom %.2f, x %.2f, y %.2f)", part.zoom, part.x, part.y);
    log(VISE_LOG_INFO, "from the wallpaper window: photo " + utf8(photo.name) + line);
    choose(p, photo, "Wallpaper: " + tip_name(photo), part);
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

// P, the window's cancel and fit keys, and the window's photo.
void editor_keys(Plugin& p)
{
    const int set = p.key_set.exchange(0), cancel = p.key_cancel.exchange(0), fit = p.key_fit.exchange(0);
    if (set) {
        if (p.editor_open)
            apply_editor(p);
        else if (p.base && p.view.picture())
            p.can_edit ? open_editor(p) : set_from_gallery(p);
    }
    if (!p.editor_open)
        return;
    if (cancel) {
        close_editor(p, "cancelled");
        return;
    }
    if (fit) {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        p.editor.part = PartState{};
    }
    take_preview(p);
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
    }
    p.view = view;
    // The window goes with its photo: the phone closed, the Gallery back to
    // an album, or another photo (twice in a row, not on a passing frame).
    if (p.editor_open) {
        uint32_t hash = 0;
        {
            std::lock_guard<std::mutex> lock(p.editor_mutex);
            hash = p.editor.hash;
        }
        if (!p.phone_open || !view.picture() || view.hash != hash) {
            if (++p.editor_away >= 2)
                close_editor(p, "its photo is no longer open");
        } else {
            p.editor_away = 0;
        }
    }
    const auto keys = keys_now(p);
    std::lock_guard<std::mutex> lock(p.hud_mutex);
    p.hud.phone_open = p.phone_open;
    p.hud.picture = p.base && keys->gallery && p.have_key && view.picture();
    p.hud.key = keys->gallery_name;
}

// Counts the keys of ours (the game window's thread: no game calls here). The
// keys that move the part are polled while they are held (on_hud).
void VISE_CALL on_key(void* user, uint32_t vk, int32_t down, uint32_t modifiers)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !down || (modifiers & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT | VISE_KEY_MOD_REPEAT)))
        return;
    const auto keys = keys_now(*p);
    if (is_key(vk, keys->gallery)) {
        p->key_set.fetch_add(1);
        return;
    }
    if (!p->editing.load())
        return;
    if (is_key(vk, keys->editor[kCancel]))
        p->key_cancel.fetch_add(1);
    else if (is_key(vk, keys->editor[kFit]))
        p->key_fit.fetch_add(1);
}

// Whether the game's window has the keyboard (keys typed elsewhere do nothing).
bool game_focused()
{
    const HWND window = GetForegroundWindow();
    DWORD process = 0;
    return window && GetWindowThreadProcessId(window, &process) && process == GetCurrentProcessId();
}

bool held_down(uint32_t vk)
{
    if (!vk)
        return false;
    if (GetAsyncKeyState(static_cast<int>(vk)) < 0)
        return true;
    return vk >= '0' && vk <= '9' && GetAsyncKeyState(static_cast<int>(VK_NUMPAD0 + (vk - '0'))) < 0;
}

// The keys held move the part (the overlay thread, under editor_mutex): a
// press moves it a step; held past a moment, it moves on steadily.
void move_with_keys(Plugin& p, Editor& e, double dt)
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
    if (!e.width || !e.height)
        return;
    // A tap: 1.5 % of the part's own size, or 1.5 % zoom. Held: 0.9 of its
    // size, or 1.8 times the zoom, a second.
    const double move_step = 0.015, move_speed = 0.9;
    const double zoom_step = std::log(1.015), zoom_speed = std::log(1.8);
    const auto by = [&](int k, double step, double speed) { return amount[k] < 0.0 ? step : amount[k] * speed; };
    const double mx = by(kHeldRight, move_step, move_speed) - by(kHeldLeft, move_step, move_speed);
    const double my = by(kHeldDown, move_step, move_speed) - by(kHeldUp, move_step, move_speed);
    const double zoom = by(kHeldIn, zoom_step, zoom_speed) - by(kHeldOut, zoom_step, zoom_speed);
    const double aspect = p.settings.aspect;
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
    {
        std::lock_guard<std::mutex> lock(p.editor_mutex);
        Editor& e = p.editor;
        if (!e.open) {
            for (auto& h : p.held)
                h = false;
        } else {
            LARGE_INTEGER count{}, freq{};
            QueryPerformanceCounter(&count);
            QueryPerformanceFrequency(&freq);
            double dt = p.last_frame.QuadPart
                            ? static_cast<double>(count.QuadPart - p.last_frame.QuadPart) / freq.QuadPart
                            : 0.0;
            dt = std::clamp(dt, 0.0, 0.1);
            p.last_frame = count;
            move_with_keys(p, e, dt);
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
    screen.keys = editor_hints(*keys_now(p), screen.width, screen.height, screen.aspect, screen.part);

    const float W = draw->viewport_width, H = draw->viewport_height;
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
    draw_editor(paint, W, H, screen);
    return true;
}

// The card beside the phone, or the wallpaper window (VISE's overlay
// thread: no game calls here).
void VISE_CALL on_hud(void* user, const vise_draw_api_v1* draw)
{
    auto* p = static_cast<Plugin*>(user);
    if (!p || !draw || !draw->draw_rect || !draw->draw_rect_outline)
        return;
    if (p->can_edit && draw_window(*p, draw))
        return;
    HudState h;
    {
        std::lock_guard<std::mutex> lock(p->hud_mutex);
        if (!p->hud.phone_open)
            return;
        h = p->hud;
    }
    const uint64_t now = GetTickCount64();
    const bool message = now < h.message_until && !h.message.empty();
    const bool offer = h.picture && !h.key.empty();
    if (!message && !offer)
        return;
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
        rows.push_back({{h.key}, p->can_edit ? "Set as wallpaper..." : "Set as wallpaper"});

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
            draw->draw_rect(draw->ctx, cx, top, cw, cap_h, 1.0f, 1.0f, 1.0f, 0.13f, size * 0.3f);
            draw->draw_rect_outline(draw->ctx, cx, top, cw, cap_h, 1.0f, 1.0f, 1.0f, 0.55f, size * 0.3f,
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

    watch_settings(p);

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
    watch_screen(p);
    learn_own(p, (dt > 0.0 && dt < 10.0) ? dt : 0.0);
    watch_choice(p, notes);

    watch_phone(p);
    editor_keys(p);

    if (auto done = p.worker.take(); done && done->serial == p.serial) {
        drop_ready(p);
        p.ready = std::move(done);
    }
    if (p.ready && p.clock >= p.next_apply)
        apply_ready(p);

    if (!p.app_id && p.clock >= p.next_app)
        add_tile(p);

    if (p.app_id) {
        uint32_t opened = 0;
        if (p.api.phone_app_poll(p.api.ctx, p.app_id, &opened) == VISE_OK && opened != 0)
            on_tap(p);
    }

    // The choice from the last run, once.
    if (!p.restore_started) {
        p.restore_started = true;
        if (!p.state.current.empty()) {
            const auto list = list_pictures(p.settings);
            const auto at = position(list, p.state.current);
            if (at)
                queue(p, list[at - 1], false);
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
    static constexpr char name[] = "PhoneWallpaper";
    static constexpr char author[] = "PhoneWallpaper";
    info->size = sizeof(*info);
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = 0;   // log and ticks only: there since 1.0
    info->name = {name, sizeof name - 1};
    info->version = {kVersion, std::char_traits<char>::length(kVersion)};
    info->author = {author, sizeof author - 1};

    if (g_plugin)
        return VISE_ERR_ALREADY_REGISTERED;
    auto* p = new (std::nothrow) Plugin();
    if (!p)
        return VISE_ERR_OUT_OF_MEMORY;
    p->host = host;
    p->folder = mod_folder();
    p->settings = load_settings(p->folder);
    p->keys = std::make_shared<Keys>(p->settings.keys);
    settings_written(p->folder, p->settings_written);
    // What the pause menu's Mod Settings page shows of this mod.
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

    log(VISE_LOG_INFO, std::string("v") + kVersion + " ready; settings in '" + utf8(p->folder) +
                           "', " + sources(p->settings) +
                           (p->state.current.empty() ? "" : ", last choice '" + utf8(p->state.current) + "'") +
                           "; " + settings_app);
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
    p->worker.stop();
    p->preview_worker.stop();
    // The window's photo goes back to VISE (the overlay no longer calls us;
    // VISE frees it once the GPU is done with it).
    if (p->canvas && p->have_bridge) {
        p->bridge.destroy_canvas(p->bridge.ctx, p->canvas);
        p->canvas = 0;
    }
    // Pictures and the tile go with the game (their removal answers
    // UNAVAILABLE off the game's script thread).
    g_plugin = nullptr;
    // A key or the card's callback may still be running on its thread: the
    // plugin's memory then stays (the module is pinned as well).
    if (!p->have_key && !p->have_hud)
        delete p;
}

#else // PHONE_WALLPAPER_TEST: a console test of the parts that need no game.

#include <cstdlib>

namespace {

int failures = 0;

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

// Taps `count` times, as names ("-" for the phone's own).
std::string taps(const Settings& settings, State& state, int count)
{
    std::string out;
    for (int i = 0; i < count; ++i) {
        const auto list = list_pictures(settings);
        const auto next = next_picture(list, state);
        if (!list.empty())
            state.newest_stamp = list.front().stamp;
        if (list.empty()) {
            out += "none ";
            continue;
        }
        if (next) {
            state.current = next->name;
            state.current_stamp = next->stamp;
            out += utf8(next->name) + " ";
        } else {
            state.current.clear();
            state.current_stamp = 0;
            out += "- ";
        }
    }
    if (!out.empty())
        out.pop_back();
    return out;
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
        // A band of `t` on the box's edge (rounded corners drawn square).
        (void)rounding;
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
    wchar_t temp[MAX_PATH];
    GetTempPathW(MAX_PATH, temp);
    const std::wstring folder = std::wstring(temp) + L"phone-wallpaper-test-" + std::to_wstring(GetCurrentProcessId());
    const std::wstring pictures = folder + L"\\pictures";
    const std::wstring gallery = folder + L"\\storage";
    make_folders(pictures);
    make_folders(gallery);

    // 1. The tap cycle, over a folder of pictures.
    Settings only_pictures;
    only_pictures.camera = false;
    only_pictures.pictures = pictures;
    const uint64_t base = 133800000000000000ull;
    touch(pictures + L"\\photo-1.png", base + 10);
    touch(pictures + L"\\photo-2.png", base + 20);
    touch(pictures + L"\\photo-3.png", base + 30);
    touch(pictures + L"\\notes.txt", base + 40);
    touch(pictures + L"\\photo-4.png.part", base + 50);
    State state;
    check(taps(only_pictures, state, 5) == "photo-3.png photo-2.png photo-1.png - photo-3.png",
          "taps go newest, older, the phone's own, round again");
    // A new picture goes first, from anywhere in the cycle.
    taps(only_pictures, state, 1); // photo-2
    touch(pictures + L"\\photo-4.png", base + 60);
    check(taps(only_pictures, state, 2) == "photo-4.png photo-3.png", "a new picture goes first");
    // Deleted pictures are skipped.
    DeleteFileW((pictures + L"\\photo-2.png").c_str());
    check(taps(only_pictures, state, 3) == "photo-1.png - photo-4.png", "a deleted picture is skipped");
    // The current one deleted: the next older still follows.
    taps(only_pictures, state, 1); // photo-3
    DeleteFileW((pictures + L"\\photo-3.png").c_str());
    check(taps(only_pictures, state, 2) == "photo-1.png -", "the current one deleted: older follows");
    // Same stamps: by name, naturally (photo-10 after photo-9).
    touch(pictures + L"\\photo-9.png", base + 100);
    touch(pictures + L"\\photo-10.png", base + 100);
    State fresh;
    check(taps(only_pictures, fresh, 3) == "photo-10.png photo-9.png photo-4.png", "equal stamps sort by name");

    // 2. The camera's photos, as the game keeps them.
    check(gallery_uid(L"GA412_267818585") == 267818585ull && gallery_uid(L"ga812_1") == 1 &&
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
    const auto camera = list_pictures(only_camera);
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
    State camera_state;
    check(taps(only_camera, camera_state, 5) == "camera:200 camera:300 camera:100 camera:600 -",
          "taps go through the camera photos, then the phone's own");
    Settings both = only_camera;
    both.pictures = pictures;
    const auto mixed = list_pictures(both);
    check(mixed.size() == camera.size() + list_pictures(only_pictures).size() &&
              mixed.front().name == L"camera:200" && mixed.back().name == L"photo-1.png" &&
              tip_name(mixed.back()) == "photo-1.png",
          "camera photos and pictures together, by time");
    Settings off = only_camera;
    off.camera = false;
    check(list_pictures(off).empty(), "camera=0 leaves the camera's photos out");

    // 3. State and settings.
    State saved;
    saved.current = L"photo-\u00e9.png";
    saved.current_stamp = base + 7;
    saved.newest_stamp = base + 9;
    saved.own_key = 0xC58E8A5D46542B25ull;
    check(save_state(folder, saved), "state saves");
    const State loaded = load_state(folder);
    check(loaded.current == saved.current && loaded.current_stamp == saved.current_stamp &&
              loaded.newest_stamp == saved.newest_stamp && loaded.own_key == saved.own_key,
          "state reads back (non-ASCII name too)");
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
    const Settings settings = load_settings(folder);
    const auto ini = read_file(folder + L"\\PhoneWallpaper.ini", 64 * 1024);
    check(ini && ini->find("camera=1") != std::string::npos && ini->find("pictures=") != std::string::npos,
          "default settings file written");
    check(settings.camera && settings.pictures.empty() && settings.gallery == gallery_folder() &&
              std::abs(settings.aspect - 0.64) < 1e-9 && settings.max_height == 1280 && settings.tips,
          "default settings");
    write_file(folder + L"\\PhoneWallpaper.ini",
               "camera=0\r\npictures=D:\\pics\\\r\naspect=0.5625\nmax_height=9999\ntips=0\n");
    const Settings custom = load_settings(folder);
    check(!custom.camera && custom.pictures == L"D:\\pics" && std::abs(custom.aspect - 0.5625) < 1e-9 &&
              custom.max_height == 2048 && !custom.tips,
          "custom settings");
    // \u00d6 is a key where a layout has it (VK_OEM_3 on a Finnish one).
    const uint32_t oe = key_code(L"\u00D6");
    const auto default_keys = [oe](const Settings& s) {
        const uint32_t want[kEditorKeys] = {'J', 'L', 'I', 'K', 'U', 'O', oe, 'N'};
        const char* const label[kEditorKeys] = {"J", "L", "I", "K", "U", "O", oe ? "\xC3\x96" : "", "N"};
        for (int k = 0; k < kEditorKeys; ++k) {
            if (s.keys.editor[k] != want[k] || s.keys.labels[k] != label[k])
                return false;
        }
        return true;
    };
    check(custom.keys.gallery == 'P' && custom.keys.gallery_name == "P" && default_keys(custom),
          "gallery_key P and the window's keys J L I K U O, O-umlaut, N unless set");
    const auto upgraded = read_file(folder + L"\\PhoneWallpaper.ini", 64 * 1024);
    check(upgraded && upgraded->rfind("camera=0\r\n", 0) == 0 && upgraded->find("tips=0") != std::string::npos &&
              upgraded->find("\r\ngallery_key=P\r\n") != std::string::npos &&
              upgraded->find("\r\nmove_left_key=J\r\n") != std::string::npos &&
              upgraded->find("\r\ncancel_key=N\r\n") != std::string::npos &&
              upgraded->find("adjust") == std::string::npos,
          "a settings file of 1.2.0 gets the new settings added, its own kept");
    // What 1.3.0 wrote: its gallery_key comment and adjust go, the window's keys come in their place.
    for (const char* adjust : {"adjust=1\r\n", "adjust=0\r\n"}) {
        const std::string v130 = std::string(kDefaultSettings) + "\r\n" + kGallerySettings130 + "gallery_key=P\r\n" +
                                 kAdjustSettings130 + adjust;
        write_file(folder + L"\\PhoneWallpaper.ini", v130);
        const Settings from130 = load_settings(folder);
        const auto text = read_file(folder + L"\\PhoneWallpaper.ini", 64 * 1024);
        check(text && *text == std::string(kDefaultSettings) + kGallerySettings + kEditorSettings &&
                  default_keys(from130),
              "a settings file of 1.3.0 is brought up to 1.4.1 (as a new one would be written)");
        const Settings again = load_settings(folder);
        const auto text2 = read_file(folder + L"\\PhoneWallpaper.ini", 64 * 1024);
        check(text2 && *text2 == *text && default_keys(again), "and stays so");
    }
    // What 1.4.0 wrote: its keys (4 6 8 2 7 9 5) become the ones of now.
    {
        const std::string v140 = std::string(kDefaultSettings) + kGallerySettings + kEditorSettings140;
        write_file(folder + L"\\PhoneWallpaper.ini", v140);
        const Settings from140 = load_settings(folder);
        const auto text = read_file(folder + L"\\PhoneWallpaper.ini", 64 * 1024);
        check(text && *text == std::string(kDefaultSettings) + kGallerySettings + kEditorSettings &&
                  default_keys(from140),
              "a settings file of 1.4.0 gets 1.4.1's keys");
        // One whose keys were changed keeps them, and its comment.
        std::string mine = v140;
        mine.replace(mine.find("move_left_key=4"), std::strlen("move_left_key=4"), "move_left_key=Q");
        write_file(folder + L"\\PhoneWallpaper.ini", mine);
        const Settings kept = load_settings(folder);
        const auto kept_text = read_file(folder + L"\\PhoneWallpaper.ini", 64 * 1024);
        check(kept_text && *kept_text == mine && kept.keys.editor[kLeft] == 'Q' && kept.keys.editor[kRight] == '6',
              "a 1.4.0 file with a key changed is kept as it is");
    }
    // 1.3.0's file with its comment changed: the window's keys are added at the end.
    write_file(folder + L"\\PhoneWallpaper.ini", "gallery_key=O\r\n; mine\r\nadjust=1\r\n");
    const Settings edited = load_settings(folder);
    const auto edited_text = read_file(folder + L"\\PhoneWallpaper.ini", 64 * 1024);
    check(edited.keys.gallery == 'O' && edited_text &&
              edited_text->rfind(std::string("gallery_key=O\r\n; mine\r\nadjust=1\r\n") + kEditorSettings, 0) == 0,
          "an edited file keeps its lines and gets the window's keys at the end");
    write_file(folder + L"\\PhoneWallpaper.ini",
               "gallery_key=f11\r\nmove_left_key=Num4\r\nmove_right_key=pgdn\r\nfit_key=\r\nzoom_in_key=4\r\n"
               "cancel_key=f11\r\nzoom_out_key=Insert\r\n");
    const Settings keys = load_settings(folder);
    check(keys.keys.gallery == VK_F11 && keys.keys.gallery_name == "F11" && keys.keys.editor[kLeft] == VK_NUMPAD4 &&
              keys.keys.labels[kLeft] == "Num 4" && keys.keys.editor[kRight] == VK_NEXT &&
              keys.keys.labels[kRight] == "PgDn" && keys.keys.editor[kFit] == 0 && keys.keys.labels[kFit].empty(),
          "the window's keys: Num4, PageDown, empty is none");
    check(keys.keys.editor[kZoomIn] == 0 && keys.keys.editor[kCancel] == 0 && keys.keys.editor[kZoomOut] == 0 &&
              keys.keys.editor[kUp] == 'I',
          "a key named twice (4 and Num4 too) is taken once; Insert not at all");
    write_file(folder + L"\\PhoneWallpaper.ini", "gallery_key=\r\n");
    check(load_settings(folder).keys.gallery == 0, "an empty gallery_key is off");
    write_file(folder + L"\\PhoneWallpaper.ini", "gallery_key=t\r\n");
    check(load_settings(folder).keys.gallery_name == "T", "a letter key is shown in capitals");
    check(key_code(L"p") == 'P' && key_code(L" 5 ") == '5' && key_code(L"End") == VK_END &&
              key_code(L"home") == VK_HOME && key_code(L"F24") == VK_F24 && key_code(L"F4") == VK_F4 &&
              key_code(L"num0") == VK_NUMPAD0 && key_code(L"Num9") == VK_NUMPAD9 && key_code(L"PageUp") == VK_PRIOR &&
              key_code(L"PgDn") == VK_NEXT && key_code(L"F25") == 0 && key_code(L"F01") == 0 &&
              key_code(L"num10") == 0 && key_code(L"") == 0 && key_code(L"[") == 0 && key_code(L"ab") == 0,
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
        write_file(folder + L"\\PhoneWallpaper.ini", "gallery_key=P\r\nzoom_in_key=\xE4\r\ncancel_key=N\r\n");
        const Settings ansi = load_settings(folder);
        check(ansi.keys.editor[kZoomIn] == key_code(L"\u00E4") && ansi.keys.labels[kZoomIn] == "\xC3\x84",
              "an ANSI settings file: a-umlaut read as such");
        write_file(folder + L"\\PhoneWallpaper.ini", "gallery_key=P\r\nzoom_in_key=\xC3\xA4\r\ncancel_key=N\r\n");
        const Settings utf = load_settings(folder);
        check(utf.keys.editor[kZoomIn] == key_code(L"\u00E4") && utf.keys.labels[kZoomIn] == "\xC3\x84",
              "a UTF-8 settings file: the same");
    }
    check(key_code(L"F5") == 0 && key_code(L"f10") == 0 && key_code(L"Insert") == 0,
          "VODKA's keys and VISE's menu key are refused");

    // --- Mod Settings (1.5.0) ---
    {
        // modsettings.ini, as the page reads it: the mod, its 9 keys in the
        // settings' order, with defaults that are keys and one each.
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
            for (std::size_t j = 0; j < i; ++j)
                keys_ok = keys_ok && !same_key(defaults[i], defaults[j]);
            keys_ok = keys_ok && (defaults[i] != 0 || kEditorKeyDefaults[i - 1] == std::wstring(L"\u00D6"));
        }
        check(info.name == "Phone Wallpaper" && info.version == kVersion && info.file == L"PhoneWallpaper.ini" &&
                  info.live && keys_ok,
              "modsettings.ini: Phone Wallpaper, live, its 9 keys in order with distinct defaults");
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
        std::string old = std::string(kDefaultSettings) + "move_left_key=H\r\n";
        check(upgrade_settings(old) && lookup(parse_pairs(old), L"move_left_key") == L"H" &&
                  lookup(parse_pairs(old), L"move_right_key") == L"L" &&
                  lookup(parse_pairs(old), L"gallery_key") == L"P",
              "an upgrade keeps a key added at the end (no gallery_key yet)");
        std::string no_window = std::string(kDefaultSettings) + kGallerySettings + "zoom_in_key=Y\r\n";
        check(upgrade_settings(no_window) && lookup(parse_pairs(no_window), L"zoom_in_key") == L"Y" &&
                  lookup(parse_pairs(no_window), L"cancel_key") == L"N",
              "an upgrade keeps a key added at the end (no window keys yet)");
        // The page's write: one line changed, read as the new key.
        const std::string page_wrote = modsettings::set_lines(std::string(kDefaultSettings) + kGallerySettings +
                                                                  kEditorSettings,
                                                              {{"move_left_key", "H"}, {"zoom_in_key", "J"}});
        const Keys changed = read_keys(parse_pairs(page_wrote));
        std::string unchanged = page_wrote;
        check(changed.editor[kLeft] == 'H' && changed.editor[kZoomIn] == 'J' && changed.labels[kLeft] == "H" &&
                  !upgrade_settings(unchanged),
              "the page's change is read as the new key, and the file needs no upgrade");
        Keys none;
        none.gallery = 0;
        none.editor[kFit] = 0;
        check(keys_text(Keys{}) == "P; J L I K U O \xC3\x96 N" && keys_text(none) == "-; J L I K U O - N",
              "the keys for the log");
        // The settings file's time: looked at, and changed by a write.
        FILETIME before{}, after{};
        write_file(folder + L"\\PhoneWallpaper.ini", page_wrote);
        const bool got_before = settings_written(folder, before);
        Sleep(30);
        write_file(folder + L"\\PhoneWallpaper.ini", page_wrote + "tips=0\r\n");
        check(got_before && settings_written(folder, after) && CompareFileTime(&before, &after) != 0,
              "a write changes the settings file's time");
    }
    check(is_key('4', '4') && is_key(VK_NUMPAD4, '4') && is_key(VK_NUMPAD4, VK_NUMPAD4) && !is_key('4', VK_NUMPAD4) &&
              !is_key(VK_NUMPAD5, '4') && !is_key('P', 0) && is_key('P', 'P') && !is_key(VK_NUMPAD0 + 'P' - '0', 'P'),
          "a digit is its number pad key too");
    check(key_label('N') == "N" && key_label(VK_NUMPAD3) == "Num 3" && key_label(VK_PRIOR) == "PgUp" &&
              key_label(VK_F12) == "F12" && key_label(VK_DELETE) == "Del" && key_label(0).empty(),
          "key labels");
    const auto data_dir = env(L"LARP_DATA_DIR");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", L"D:\\larp data\\");
    check(gallery_folder() == L"D:\\larp data\\7952987A\\storage", "LARP_DATA_DIR moves the gallery");
    SetEnvironmentVariableW(L"LARP_DATA_DIR", data_dir.empty() ? nullptr : data_dir.c_str());

    // 4. The icon.
    const auto icon = make_icon(128);
    check(icon.size() == 128 * 128 * 4 && icon[3] == 0 && icon[(64 * 128 + 64) * 4 + 3] == 255,
          "icon: transparent corner, opaque middle");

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
        job.picture.path = pictures + L"\\photo-1.png";   // empty file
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
        // The window's copy: all of the photo.
        Job preview = job;
        preview.preview = true;
        const Decoded small_copy = decode(factory.Get(), preview);
        check(small_copy.ok && small_copy.width == 960 && small_copy.height == 536 && small_copy.source_width == 960 &&
                  small_copy.rgba.size() == 960u * 536u * 4u && small_copy.rgba[3] == 0xFF,
              "the window's copy of a photo: all of it, opaque");

        // 6. The wallpaper window, painted as VISE's overlay would.
        Settings shown_settings;
        EditorScreen screen;
        screen.name = "Camera photo, 17.12.2026 15:57";
        screen.width = 960;
        screen.height = 536;
        screen.part = {1.4, 0.35, -0.2};
        screen.keys = editor_hints(shown_settings.keys, screen.width, screen.height, screen.aspect, screen.part);
        check(screen.keys.size() == 6 && screen.keys[0].keys == std::vector<std::string>{"J", "L"} &&
                  screen.keys[3].keys == std::vector<std::string>{"\xC3\x96"} &&
                  screen.keys[4].keys == std::vector<std::string>{"P"} && screen.keys[4].label == "Set as wallpaper" &&
                  screen.keys[2].label == "Zoom 1.4x" && screen.keys[1].active,
              "the window's key list");
        const auto fit_keys = editor_hints(shown_settings.keys, 960, 536, 0.64, PartState{});
        check(!fit_keys[1].active && fit_keys[0].active, "nothing to move up or down at 1x: those keys are faint");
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
                EditorScreen own = screen;
                own.width = real.source_width;
                own.height = real.source_height;
                own.part = PartState{};
                own.keys = editor_hints(shown_settings.keys, own.width, own.height, own.aspect, own.part);
                TestCanvas canvas(1920, 1080);
                canvas.photo = &real;
                draw_editor(test_painter(canvas, gdi, true), 1920.0f, 1080.0f, own);
                Decoded picture;
                picture.width = 1920;
                picture.height = 1080;
                picture.rgba = canvas.rgba;
                std::wstring path = argv[2];
                path += L".window-photo.png";
                check(save_png(factory.Get(), path, picture), "the window painted with the given photo");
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
            // The camera photo and the icon too, to look at.
            std::wstring camera_path = argv[2];
            camera_path += L".camera.png";
            check(save_png(factory.Get(), camera_path, c), "camera photo written");
            Decoded i;
            i.width = i.height = 128;
            i.rgba = icon;
            std::wstring icon_path = argv[2];
            icon_path += L".icon.png";
            check(save_png(factory.Get(), icon_path, i), "icon written");
        }
    }
    CoUninitialize();

    remove_folder(folder);
    check(GetFileAttributesW(folder.c_str()) == INVALID_FILE_ATTRIBUTES, "test folder removed");
    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}

#endif
