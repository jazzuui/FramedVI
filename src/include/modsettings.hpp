// modsettings.hpp: what ModSettings.asi (the pause menu's Mod Settings page)
// and the mods it lists agree on. Header-only, Windows.
//
//  - Keys: the keys a mod can use, and how a settings file names them: a
//    letter, a digit, Num0-Num9, F1-F24 (not F5-F10, VODKA's), Delete, Home,
//    End, PageUp, PageDown, the arrows (Left, Right, Up, Down), Space, or the
//    character a key types without Shift on the keyboard's layout (Ö is
//    VK_OEM_3 on a Finnish one; not VODKA's [ and ]).
//  - Settings files: key=value lines, read as UTF-8 or else the ANSI code
//    page, one line at a time; ';' and '#' start comments, [sections] are
//    ignored, the last line of a key counts. set_lines() changes a key's
//    lines and keeps the rest of the file as it was.
//  - modsettings.ini: how a mod shows up on the page, in its own folder under
//    the mods folder (LARP_MODS_DIR, or %LOCALAPPDATA%\larp\mods):
//
//      [mod]
//      name=FramedVI
//      version=1.5.0
//      about=What the mod does, in a sentence or two.
//      file=PhoneWallpaper.ini     ; its settings file, beside this one
//      live=1                      ; 1: it takes a changed key at once
//
//      [key]                       ; one section per key, in page order
//      id=gallery_key              ; the key's name in the settings file
//      name=Wallpaper window       ; as the page shows it
//      about=Where the key works and what it does.
//      default=P
//      refuse=F1, F2               ; keys it can't take (optional)
//      alone=1                     ; 1: where the key works the game gets no
//                                  ; keys (the mod holds them), so a key the
//                                  ; game uses is no clash there (optional)

#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <string>
#include <utility>
#include <vector>

namespace modsettings {

// ---------------------------------------------------------------- text ----

inline std::string utf8(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0,
                                      nullptr, nullptr);
    std::string out(static_cast<std::size_t>(std::max(n, 0)), '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), n, nullptr,
                            nullptr);
    return out;
}

inline std::wstring from_utf8(const std::string& text)
{
    if (text.empty())
        return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(static_cast<std::size_t>(std::max(n, 0)), L'\0');
    if (n > 0)
        MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), n);
    return out;
}

// A line of a settings file: UTF-8, or else Windows' ANSI code page (what
// Notepad saves as "ANSI").
inline std::wstring line_text(const std::string& text)
{
    if (text.empty())
        return {};
    const int size = static_cast<int>(text.size());
    if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data(), size, nullptr, 0) > 0)
        return from_utf8(text);
    const int n = MultiByteToWideChar(CP_ACP, 0, text.data(), size, nullptr, 0);
    std::wstring out(static_cast<std::size_t>(std::max(n, 0)), L'\0');
    if (n > 0)
        MultiByteToWideChar(CP_ACP, 0, text.data(), size, out.data(), n);
    return out;
}

inline std::wstring trim(const std::wstring& text)
{
    const auto first = text.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos)
        return {};
    const auto last = text.find_last_not_of(L" \t\r\n");
    return text.substr(first, last - first + 1);
}

inline std::wstring lower(std::wstring text)
{
    if (!text.empty())
        CharLowerBuffW(text.data(), static_cast<DWORD>(text.size()));
    return text;
}

inline std::wstring upper(std::wstring text)
{
    if (!text.empty())
        CharUpperBuffW(text.data(), static_cast<DWORD>(text.size()));
    return text;
}

inline bool starts_with_bom(const std::string& text)
{
    return text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
           static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF;
}

// ---------------------------------------------------------------- keys ----

// The keyboard layouts a key's character is looked for in: this thread's
// first, then the others installed.
inline std::vector<HKL> keyboard_layouts()
{
    std::vector<HKL> layouts{GetKeyboardLayout(0)};
    const int n = GetKeyboardLayoutList(0, nullptr);
    if (n > 0) {
        std::vector<HKL> list(static_cast<std::size_t>(n));
        const int got = GetKeyboardLayoutList(n, list.data());
        for (int i = 0; i < got; ++i) {
            if (std::find(layouts.begin(), layouts.end(), list[static_cast<std::size_t>(i)]) == layouts.end())
                layouts.push_back(list[static_cast<std::size_t>(i)]);
        }
    }
    return layouts;
}

// The key that types `c` without Shift, Ctrl or Alt, on the first of
// `layouts` that has one; 0: none.
inline uint32_t layout_key(wchar_t c, const std::vector<HKL>& layouts)
{
    for (HKL layout : layouts) {
        const SHORT found = VkKeyScanExW(c, layout);
        if (found != -1 && ((found >> 8) & 0xFF) == 0)
            return static_cast<uint32_t>(found & 0xFF);
    }
    return 0;
}

// A key's virtual-key code from its name in a settings file (a character
// other than a letter or a digit is looked for in `layouts`); 0: none, or a
// key a mod can't have.
inline uint32_t key_code(const std::wstring& text, const std::vector<HKL>& layouts)
{
    const auto name = lower(trim(text));
    if (name.size() == 1) {
        const wchar_t c = name[0];
        if (c >= L'a' && c <= L'z')
            return 'A' + static_cast<uint32_t>(c - L'a');
        if (c >= L'0' && c <= L'9')
            return '0' + static_cast<uint32_t>(c - L'0');
        // Another key by the character it types: Ö on a Nordic keyboard. Not
        // VODKA's [ and ] (aim sensitivity; ´ and Å on a Nordic keyboard).
        const uint32_t vk = layout_key(c, layouts);
        return vk == VK_OEM_4 || vk == VK_OEM_6 ? 0 : vk;
    }
    if ((name.size() == 2 || name.size() == 3) && name[0] == L'f') {
        // F5-F10 are VODKA's own.
        const int n = _wtoi(name.c_str() + 1);
        if (n >= 1 && n <= 24 && (n < 5 || n > 10) && std::to_wstring(n) == name.substr(1))
            return VK_F1 + static_cast<uint32_t>(n - 1);
        return 0;
    }
    if (name.size() == 4 && name.compare(0, 3, L"num") == 0 && name[3] >= L'0' && name[3] <= L'9')
        return VK_NUMPAD0 + static_cast<uint32_t>(name[3] - L'0');
    // Insert is VISE's menu key.
    static const struct {
        const wchar_t* name;
        uint32_t vk;
    } named[] = {{L"delete", VK_DELETE}, {L"home", VK_HOME},     {L"end", VK_END},
                 {L"pageup", VK_PRIOR},  {L"pagedown", VK_NEXT}, {L"pgup", VK_PRIOR},
                 {L"pgdn", VK_NEXT},     {L"left", VK_LEFT},     {L"right", VK_RIGHT},
                 {L"up", VK_UP},         {L"down", VK_DOWN},     {L"space", VK_SPACE}};
    for (const auto& k : named) {
        if (name == k.name)
            return k.vk;
    }
    return 0;
}

inline uint32_t key_code(const std::wstring& text)
{
    return key_code(text, keyboard_layouts());
}

// How a key cap names a key of the kinds above with a name of its own; empty
// for a key named by its character (see key_cap).
inline std::string key_label(uint32_t vk)
{
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        return std::string(1, static_cast<char>(vk));
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        return "Num " + std::to_string(vk - VK_NUMPAD0);
    if (vk >= VK_F1 && vk <= VK_F24)
        return "F" + std::to_string(vk - VK_F1 + 1);
    switch (vk) {
    case VK_DELETE: return "Del";
    case VK_HOME: return "Home";
    case VK_END: return "End";
    case VK_PRIOR: return "PgUp";
    case VK_NEXT: return "PgDn";
    case VK_LEFT: return "Left";
    case VK_RIGHT: return "Right";
    case VK_UP: return "Up";
    case VK_DOWN: return "Down";
    case VK_SPACE: return "Space";
    default: return {};
    }
}

// How a key cap names the key of a setting written as `text`: its label, or
// else the character it was named by (Ö), in capitals.
inline std::string key_name(const std::wstring& text, uint32_t vk)
{
    if (!vk)
        return {};
    std::string label = key_label(vk);
    const std::wstring name = trim(text);
    if (label.empty() && name.size() == 1)
        label = utf8(upper(name));
    return label;
}

// Whether a key pressed (`vk`) is the key of a setting: a digit is also its
// number pad key.
inline bool is_key(uint32_t vk, uint32_t setting)
{
    return setting != 0 &&
           (vk == setting || (setting >= '0' && setting <= '9' && vk == VK_NUMPAD0 + (setting - '0')));
}

// Whether two settings' keys are one key (a digit and its number pad key are).
inline bool same_key(uint32_t a, uint32_t b)
{
    return a && b && (is_key(a, b) || is_key(b, a));
}

// The character a key types without Shift on the first of `layouts` that
// has one (0: none).
inline wchar_t key_char(uint32_t vk, const std::vector<HKL>& layouts)
{
    for (HKL layout : layouts) {
        const UINT c = MapVirtualKeyExW(vk, MAPVK_VK_TO_CHAR, layout) & 0xFFFFu;
        if (c >= 0x20 && c != 0x7F)
            return static_cast<wchar_t>(c);
    }
    return 0;
}

// The name a settings file gives the key `vk` (key_code reads it back as
// `vk`); empty: the key has none, or a mod can't have it.
inline std::wstring key_text(uint32_t vk, const std::vector<HKL>& layouts)
{
    std::wstring text;
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9'))
        text = std::wstring(1, static_cast<wchar_t>(vk));
    else if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9)
        text = L"Num" + std::to_wstring(vk - VK_NUMPAD0);
    else if (vk >= VK_F1 && vk <= VK_F24)
        text = L"F" + std::to_wstring(vk - VK_F1 + 1);
    else if (vk == VK_DELETE)
        text = L"Delete";
    else if (vk == VK_HOME)
        text = L"Home";
    else if (vk == VK_END)
        text = L"End";
    else if (vk == VK_PRIOR)
        text = L"PageUp";
    else if (vk == VK_NEXT)
        text = L"PageDown";
    else if (vk == VK_LEFT)
        text = L"Left";
    else if (vk == VK_RIGHT)
        text = L"Right";
    else if (vk == VK_UP)
        text = L"Up";
    else if (vk == VK_DOWN)
        text = L"Down";
    else if (vk == VK_SPACE)
        text = L"Space";
    else if (const wchar_t c = key_char(vk, layouts))
        text = upper(std::wstring(1, c));
    // Only a name that reads back as this very key.
    return !text.empty() && key_code(text, layouts) == vk ? text : std::wstring{};
}

// How a message names any key, whether a mod can have it or not.
inline std::string key_cap(uint32_t vk, const std::vector<HKL>& layouts)
{
    if (std::string label = key_label(vk); !label.empty())
        return label;
    switch (vk) {
    case VK_RETURN: return "Enter";
    case VK_SPACE: return "Space";
    case VK_BACK: return "Backspace";
    case VK_ESCAPE: return "Esc";
    case VK_TAB: return "Tab";
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: return "Shift";
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: return "Ctrl";
    case VK_MENU: case VK_LMENU: case VK_RMENU: return "Alt";
    case VK_CAPITAL: return "Caps Lock";
    case VK_UP: return "Up";
    case VK_DOWN: return "Down";
    case VK_LEFT: return "Left";
    case VK_RIGHT: return "Right";
    case VK_INSERT: return "Insert";
    case VK_SCROLL: return "Scroll Lock";
    case VK_PAUSE: return "Pause";
    case VK_SNAPSHOT: return "Print Screen";
    case VK_NUMLOCK: return "Num Lock";
    case VK_LWIN: case VK_RWIN: return "Windows";
    case VK_APPS: return "Menu";
    case VK_MULTIPLY: return "Num *";
    case VK_ADD: return "Num +";
    case VK_SUBTRACT: return "Num -";
    case VK_DIVIDE: return "Num /";
    case VK_DECIMAL: return "Num .";
    case VK_CLEAR: return "Num 5";
    default: break;
    }
    if (const wchar_t c = key_char(vk, layouts))
        return utf8(upper(std::wstring(1, c)));
    char hex[16];
    std::snprintf(hex, sizeof hex, "key 0x%02X", vk & 0xFFu);
    return hex;
}

// Why no mod can have the key `vk` whatever its settings say, for VODKA's
// and VISE's sake (empty: nothing stops it here).
inline std::string vodka_key(uint32_t vk, const std::vector<HKL>& layouts)
{
    if (vk >= VK_F5 && vk <= VK_F10)
        return key_cap(vk, layouts) + " is one of VODKA's own keys (F5 to F10).";
    if (vk == VK_OEM_4 || vk == VK_OEM_6)
        return key_cap(vk, layouts) + " changes VODKA's aim sensitivity.";
    if (vk == VK_INSERT)
        return "Insert opens VISE's menu.";
    if (vk == VK_SCROLL)
        return "Scroll Lock reloads ViceHook.";
    return {};
}

// ------------------------------------------------------- settings files ----

using Pairs = std::vector<std::pair<std::wstring, std::wstring>>;

// key=value lines (the key in lower case); ';' and '#' start comments,
// [sections] are ignored.
inline Pairs read_pairs(const std::string& bytes)
{
    std::string text = bytes;
    if (starts_with_bom(text))
        text.erase(0, 3);
    Pairs pairs;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const auto line = trim(line_text(text.substr(start, end - start)));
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

// The value of a key (the last line naming it), or `fallback`.
inline std::wstring lookup(const Pairs& pairs, const std::wstring& key, const std::wstring& fallback = {})
{
    const auto wanted = lower(key);
    for (auto it = pairs.rbegin(); it != pairs.rend(); ++it) {
        if (it->first == wanted)
            return it->second;
    }
    return fallback;
}

// A key's new value (UTF-8) for set_lines.
struct Change {
    std::string id;
    std::string value;
};

// `text` (a settings file) with each change's key set to its value: every
// line naming the key gets the value after its '=' (the rest of the line
// kept), and a key no line names is added at the end. Other lines, a UTF-8
// mark at the start and the line ends stay as they were.
inline std::string set_lines(const std::string& text, const std::vector<Change>& changes)
{
    const bool bom = starts_with_bom(text);
    const std::string body = bom ? text.substr(3) : text;
    const std::string eol = body.find("\r\n") != std::string::npos ? "\r\n"
                            : body.find('\n') != std::string::npos ? "\n"
                                                                   : "\r\n";
    std::vector<bool> found(changes.size(), false);
    std::string out;
    std::size_t start = 0;
    while (start < body.size()) {
        auto end = body.find('\n', start);
        const bool has_newline = end != std::string::npos;
        if (!has_newline)
            end = body.size();
        std::string line = body.substr(start, end - start);
        start = end + 1;
        const bool cr = !line.empty() && line.back() == '\r';
        if (cr)
            line.pop_back();
        const auto first = line.find_first_not_of(" \t");
        const auto eq = line.find('=');
        if (first != std::string::npos && eq != std::string::npos && eq > first && line[first] != ';' &&
            line[first] != '#' && line[first] != '[') {
            const std::wstring key = lower(trim(line_text(line.substr(first, eq - first))));
            for (std::size_t i = 0; i < changes.size(); ++i) {
                if (key != lower(trim(from_utf8(changes[i].id))))
                    continue;
                // Keep the spaces after '=' as the line had them.
                std::size_t value_at = eq + 1;
                while (value_at < line.size() && (line[value_at] == ' ' || line[value_at] == '\t'))
                    ++value_at;
                line = line.substr(0, value_at) + changes[i].value;
                found[i] = true;
                break;
            }
        }
        out += line;
        if (cr)
            out += '\r';
        if (has_newline)
            out += '\n';
    }
    for (std::size_t i = 0; i < changes.size(); ++i) {
        if (found[i])
            continue;
        if (!out.empty() && out.back() != '\n')
            out += eol;
        out += changes[i].id + "=" + changes[i].value + eol;
    }
    return bom ? std::string("\xEF\xBB\xBF") + out : out;
}

// -------------------------------------------------------- modsettings.ini ----

struct KeyInfo {
    std::string id;                  // the key's name in the settings file
    std::string name;                // as the page shows it
    std::string about;
    std::wstring default_text;       // its default, as the settings file names it
    std::vector<std::wstring> refuse;// keys it can't take, by name
    bool alone = false;              // where it works the game gets no keys
};

struct ModInfo {
    std::string name;
    std::string version;
    std::string about;
    std::string link;                // its page (link=, url= or github=): https://github.com/owner/repo
    std::wstring file;               // the settings file: beside modsettings.ini, or a full path
    bool live = true;                // the mod takes a changed key at once
    std::vector<KeyInfo> keys;
};

inline bool is_off_value(const std::wstring& value)
{
    const auto v = lower(trim(value));
    return v == L"0" || v == L"off" || v == L"false" || v == L"no";
}

// Splits "a, b, c".
inline std::vector<std::wstring> split_list(const std::wstring& text)
{
    std::vector<std::wstring> out;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find(L',', start);
        if (end == std::wstring::npos)
            end = text.size();
        auto item = trim(text.substr(start, end - start));
        if (!item.empty())
            out.push_back(std::move(item));
        start = end + 1;
    }
    return out;
}

inline ModInfo read_mod_info(const std::string& bytes)
{
    std::string text = bytes;
    if (starts_with_bom(text))
        text.erase(0, 3);
    ModInfo mod;
    enum { kNone, kMod, kKey } section = kNone;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find('\n', start);
        if (end == std::string::npos)
            end = text.size();
        const auto line = trim(line_text(text.substr(start, end - start)));
        start = end + 1;
        if (line.empty() || line[0] == L';' || line[0] == L'#')
            continue;
        if (line[0] == L'[') {
            const auto close = line.find(L']');
            const auto name = lower(trim(line.substr(1, close == std::wstring::npos ? std::wstring::npos : close - 1)));
            section = name == L"mod" ? kMod : name == L"key" ? kKey : kNone;
            if (section == kKey)
                mod.keys.emplace_back();
            continue;
        }
        const auto eq = line.find(L'=');
        if (eq == std::wstring::npos)
            continue;
        const auto key = lower(trim(line.substr(0, eq)));
        const auto value = trim(line.substr(eq + 1));
        if (section == kMod) {
            if (key == L"name")
                mod.name = utf8(value);
            else if (key == L"version")
                mod.version = utf8(value);
            else if (key == L"about")
                mod.about = utf8(value);
            else if (key == L"link" || key == L"url" || key == L"github")
                mod.link = utf8(value);
            else if (key == L"file")
                mod.file = value;
            else if (key == L"live")
                mod.live = !is_off_value(value);
        } else if (section == kKey && !mod.keys.empty()) {
            KeyInfo& k = mod.keys.back();
            if (key == L"id")
                k.id = utf8(value);
            else if (key == L"name")
                k.name = utf8(value);
            else if (key == L"about")
                k.about = utf8(value);
            else if (key == L"default")
                k.default_text = value;
            else if (key == L"refuse")
                k.refuse = split_list(value);
            else if (key == L"alone")
                k.alone = !value.empty() && !is_off_value(value);
        }
    }
    // A key needs its id; its name is the id when it has none.
    mod.keys.erase(std::remove_if(mod.keys.begin(), mod.keys.end(), [](const KeyInfo& k) { return k.id.empty(); }),
                   mod.keys.end());
    for (KeyInfo& k : mod.keys) {
        if (k.name.empty())
            k.name = k.id;
    }
    return mod;
}

} // namespace modsettings
