// A stand-in vise_core.dll: hands out a game UI table whose calls record
// what FramedVI.asi asks for, so its tick can be driven without a game.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>

#include <vise.h>
#include <vise/game_ui.hpp>

#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <algorithm>
#include <vector>

namespace {

struct Fake {
    int pending_taps = 0;
    int not_ready = 0;            // picture_rgba answers not_supported this many times
    int busy_rgba = 0;            // and then unavailable this many times
    int busy_releases = 1;        // picture_release answers unavailable this many times per key
    uint64_t wallpaper = 0;
    int wallpaper_sets = 0;
    int rgba_calls = 0;
    uint32_t last_w = 0, last_h = 0;
    double last_light = 0.0;      // the last picture's red, green and blue, on average (1.8.0 test)
    std::string last_name;
    std::vector<uint64_t> live;   // pictures inserted and not released
    std::vector<std::pair<uint64_t, int>> release_tries;
    int tips = 0;
    std::string last_tip;
    uint32_t app_id = 0;
    std::string app_label;
    uint64_t app_icon = 0;
    int open = 0;                 // phone_is_open answers this
    int home_active = 0;          // phone_screen_state answers these (1.5.2 test)
    int32_t slot = -1;
    uint32_t tile = 0;
    int overlay = 0;
    int fill_active = 0;
    uint64_t fill_gen = 0;
    uint64_t clear_gen = 0;
    int no_screen = 0;            // the table has no phone_screen_state
    // Imported Photos (2.1.0): the picture table's room (VISE 0.9.1 holds 16), and
    // each live picture's pixels.
    size_t room = 100000;
    struct Pic {
        uint32_t w = 0, h = 0;
        std::vector<uint8_t> px;
    };
    std::map<uint64_t, Pic> pics;
} g;

uint64_t key_for(const char* name)
{
    uint64_t h = 1469598103934665603ull;
    for (const char* c = name; *c; ++c)
        h = (h ^ static_cast<unsigned char>(*c)) * 1099511628211ull;
    return h | 1u;
}

vise_status_t VISE_CALL status(void*, const char** out)
{
    *out = "fake";
    return VISE_OK;
}

vise_status_t VISE_CALL notice_show(void*, int32_t kind, const char*, const char* body, uint64_t,
                                    float, const char* const*, uint32_t, uint32_t* out_id)
{
    ++g.tips;
    g.last_tip = body ? body : "";
    std::printf("  [core] notice kind=%d '%s'\n", kind, g.last_tip.c_str());
    *out_id = static_cast<uint32_t>(g.tips);
    return VISE_OK;
}

vise_status_t VISE_CALL phone_app_add(void*, const char* name, const char* label, uint64_t icon,
                                      uint32_t* out_id)
{
    if (!icon)
        return VISE_ERR_INVALID_ARG;
    g.app_id = 7;
    g.app_label = label;
    g.app_icon = icon;
    std::printf("  [core] app add '%s' label='%s' icon=0x%016llX\n", name, label,
                static_cast<unsigned long long>(icon));
    *out_id = g.app_id;
    return VISE_ERR_UNAVAILABLE;   // the home is closed: queued, as in the game
}

vise_status_t VISE_CALL phone_app_poll(void*, uint32_t id, uint32_t* out)
{
    *out = 0;
    if (id != g.app_id)
        return VISE_ERR_NOT_FOUND;
    if (g.pending_taps > 0) {
        --g.pending_taps;
        *out = id;
    }
    return VISE_OK;
}

vise_status_t VISE_CALL phone_wallpaper_set(void*, uint64_t key)
{
    if (!key)
        return VISE_ERR_INVALID_ARG;
    g.wallpaper = key;
    ++g.wallpaper_sets;
    std::printf("  [core] wallpaper set 0x%016llX\n", static_cast<unsigned long long>(key));
    return VISE_OK;
}

vise_status_t VISE_CALL picture_rgba(void*, const char* name, uint32_t w, uint32_t h,
                                     const uint8_t* pixels, size_t len, uint64_t* out_key)
{
    *out_key = 0;
    if (!pixels || w == 0 || h == 0 || w > 4096 || h > 4096 || len != size_t(w) * h * 4)
        return VISE_ERR_INVALID_ARG;
    if (g.busy_rgba > 0) {
        --g.busy_rgba;
        return VISE_ERR_UNAVAILABLE;
    }
    if (g.not_ready > 0) {
        --g.not_ready;
        return VISE_ERR_NOT_SUPPORTED;
    }
    ++g.rgba_calls;
    g.last_w = w;
    g.last_h = h;
    g.last_name = name;
    double sum = 0.0;
    for (size_t i = 0; i + 3 < len; i += 4)
        sum += pixels[i] + pixels[i + 1] + pixels[i + 2];
    g.last_light = sum / (3.0 * w * h);
    // Imported Photos (2.1.0): with FAKE_PICTURE_DIR set, each picture is kept as <name>.ppm there.
    char dir[MAX_PATH];
    const DWORD n = GetEnvironmentVariableA("FAKE_PICTURE_DIR", dir, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        const std::string path = std::string(dir) + "\\" + name + ".ppm";
        if (FILE* f = std::fopen(path.c_str(), "wb")) {
            std::fprintf(f, "P6\n%u %u\n255\n", w, h);
            for (size_t i = 0; i + 3 < len; i += 4)
                std::fwrite(pixels + i, 1, 3, f);
            std::fclose(f);
        }
    }
    const uint64_t key = key_for(name);
    // As VISE: a picture loaded again under its name keeps its key and slot;
    // a new one needs room in the table (out_of_memory when it is full).
    if (std::find(g.live.begin(), g.live.end(), key) == g.live.end()) {
        if (g.live.size() >= g.room) {
            std::printf("  [core] picture '%s': the table is full (%zu)\n", name, g.room);
            return VISE_ERR_OUT_OF_MEMORY;
        }
        g.live.push_back(key);
    }
    g.pics[key] = {w, h, std::vector<uint8_t>(pixels, pixels + len)};
    std::printf("  [core] picture '%s' %ux%u key=0x%016llX alpha0=%u\n", name, w, h,
                static_cast<unsigned long long>(key), pixels[3]);
    *out_key = key;
    return VISE_OK;
}

vise_status_t VISE_CALL picture_release(void*, uint64_t key)
{
    for (auto& [k, tries] : g.release_tries) {
        if (k == key) {
            if (tries++ < g.busy_releases)
                return VISE_ERR_UNAVAILABLE;
            for (auto it = g.live.begin(); it != g.live.end(); ++it) {
                if (*it == key) {
                    g.live.erase(it);
                    g.pics.erase(key);
                    std::printf("  [core] released 0x%016llX\n", static_cast<unsigned long long>(key));
                    return VISE_OK;
                }
            }
            return VISE_ERR_NOT_FOUND;
        }
    }
    g.release_tries.push_back({key, 1});
    return g.busy_releases > 0 ? VISE_ERR_UNAVAILABLE : picture_release(nullptr, key);
}

uint32_t joaat(const char* text)
{
    uint32_t h = 0;
    for (const char* c = text; *c; ++c) {
        h += static_cast<unsigned char>(*c >= 'A' && *c <= 'Z' ? *c + 32 : *c);
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

int g_text_calls = 0;
std::string g_last_text;

vise_status_t VISE_CALL text_key(void*, const char* text, uint32_t* out_hash)
{
    if (!text || !*text || !out_hash)
        return VISE_ERR_INVALID_ARG;
    ++g_text_calls;
    g_last_text = text;
    *out_hash = joaat(text) | 1u;
    return VISE_OK;
}

vise_status_t VISE_CALL phone_is_open(void*, int32_t* out_open)
{
    if (!out_open)
        return VISE_ERR_INVALID_ARG;
    *out_open = g.open;
    return VISE_OK;
}

vise_status_t VISE_CALL phone_screen_state(void*, vise_gameui_phone_state_v1* out)
{
    if (!out || out->size < sizeof *out)
        return VISE_ERR_INVALID_ARG;
    out->home_active = static_cast<uint32_t>(g.home_active);
    out->native_overlay_busy = static_cast<uint32_t>(g.overlay);
    out->focused_app_id = g.tile;
    out->focused_app_kind = g.tile ? 3u : 0u;   // a stock app's tile
    out->focused_tile_id = g.tile;
    out->focused_slot = g.slot;
    out->home_fill_active = static_cast<uint32_t>(g.fill_active);
    out->home_fill_generation = g.fill_gen;
    out->home_clear_generation = g.clear_gen;
    return VISE_OK;
}

int g_ctx = 0;

} // namespace

extern "C" __declspec(dllexport) int VISE_CALL vise_core_get_gameui_api(void* out_api, uint32_t api_size)
{
    vise_gameui_api_v1 api{};
    api.size = sizeof api;
    api.version = VISE_GAMEUI_API_VERSION;
    api.available = 1;
    api.ctx = &g_ctx;
    api.status = &status;
    api.notice_show = &notice_show;
    api.phone_app_add = &phone_app_add;
    api.phone_app_poll = &phone_app_poll;
    api.phone_wallpaper_set = &phone_wallpaper_set;
    api.picture_rgba = &picture_rgba;
    api.picture_release = &picture_release;
    api.phone_is_open = &phone_is_open;
    api.phone_screen_state = g.no_screen ? nullptr : &phone_screen_state;
    api.text_key = &text_key;
    std::memcpy(out_api, &api, api_size < sizeof api ? api_size : sizeof api);
    return 1;
}

// Control and readings for the host.
extern "C" __declspec(dllexport) void fake_tap() { ++g.pending_taps; }
extern "C" __declspec(dllexport) void fake_open(int open) { g.open = open; }
extern "C" __declspec(dllexport) void fake_not_ready(int n) { g.not_ready = n; }
extern "C" __declspec(dllexport) void fake_busy_rgba(int n) { g.busy_rgba = n; }
extern "C" __declspec(dllexport) uint64_t fake_wallpaper() { return g.wallpaper; }
extern "C" __declspec(dllexport) int fake_wallpaper_sets() { return g.wallpaper_sets; }
extern "C" __declspec(dllexport) int fake_rgba_calls() { return g.rgba_calls; }
extern "C" __declspec(dllexport) uint32_t fake_last_w() { return g.last_w; }
extern "C" __declspec(dllexport) uint32_t fake_last_h() { return g.last_h; }
extern "C" __declspec(dllexport) double fake_last_light() { return g.last_light; }
extern "C" __declspec(dllexport) const char* fake_last_name() { return g.last_name.c_str(); }
extern "C" __declspec(dllexport) int fake_live() { return static_cast<int>(g.live.size()); }
extern "C" __declspec(dllexport) int fake_tips() { return g.tips; }
extern "C" __declspec(dllexport) const char* fake_last_tip() { return g.last_tip.c_str(); }
extern "C" __declspec(dllexport) uint32_t fake_app_id() { return g.app_id; }
extern "C" __declspec(dllexport) uint64_t fake_key_for(const char* name) { return key_for(name); }
// Imported Photos (2.1.0): the table's room, a fresh table, other mods' pictures in it,
// and what a picture holds.
extern "C" __declspec(dllexport) void fake_room(int n) { g.room = n < 0 ? 100000 : static_cast<size_t>(n); }
extern "C" __declspec(dllexport) void fake_clear_pictures()
{
    g.live.clear();
    g.release_tries.clear();
    g.pics.clear();
}
extern "C" __declspec(dllexport) int fake_fill_others(int n)
{
    static const uint8_t px[4] = {1, 2, 3, 255};
    int made = 0;
    for (int i = 0; i < n; ++i) {
        uint64_t key = 0;
        const std::string name = "other_mod_" + std::to_string(i + 1);
        if (picture_rgba(nullptr, name.c_str(), 1, 1, px, 4, &key) == VISE_OK)
            ++made;
    }
    return made;
}
extern "C" __declspec(dllexport) int fake_size(uint64_t key, uint32_t* w, uint32_t* h)
{
    const auto it = g.pics.find(key);
    if (it == g.pics.end())
        return 0;
    *w = it->second.w;
    *h = it->second.h;
    return 1;
}
// RGBA as 0xRRGGBBAA (0 when there is no such picture or pixel).
extern "C" __declspec(dllexport) uint32_t fake_pixel(uint64_t key, uint32_t x, uint32_t y)
{
    const auto it = g.pics.find(key);
    if (it == g.pics.end() || x >= it->second.w || y >= it->second.h)
        return 0;
    const uint8_t* q = &it->second.px[(size_t(y) * it->second.w + x) * 4];
    return (uint32_t(q[0]) << 24) | (uint32_t(q[1]) << 16) | (uint32_t(q[2]) << 8) | q[3];
}
// Imported Photos (2.1.0): VISE's text keys (the album's name).
extern "C" __declspec(dllexport) uint32_t fake_text_hash(const char* text) { return joaat(text) | 1u; }
extern "C" __declspec(dllexport) int fake_text_calls() { return g_text_calls; }
// Whether a picture of this name is held (1.8.0 test: the lock screen's).
extern "C" __declspec(dllexport) int fake_has(const char* name)
{
    return std::find(g.live.begin(), g.live.end(), key_for(name)) != g.live.end() ? 1 : 0;
}
// The phone's screen state (1.5.2 test): the home there, the focused slot and
// tile (-1 and 0: none), an overlay drawn; and whether the table has the call.
extern "C" __declspec(dllexport) void fake_screen(int home_active, int slot, uint32_t tile, int overlay)
{
    g.home_active = home_active;
    g.slot = slot;
    g.tile = tile;
    g.overlay = overlay;
}
extern "C" __declspec(dllexport) void fake_no_screen(int none) { g.no_screen = none; }
// The home grid: its fill window open, and VISE's counts of fills and clears.
extern "C" __declspec(dllexport) void fake_grid(int fill_active, uint64_t fills, uint64_t clears)
{
    g.fill_active = fill_active;
    g.fill_gen = fills;
    g.clear_gen = clears;
}

// VISE telling the UI of a field (1.5.1 test): the hooked function is called
// from this module, as VISE calls it from vise_core.dll.
volatile int g_after_notify = 0;
extern "C" __declspec(dllexport) __declspec(noinline) void fake_vise_notify(
    uint64_t (*fn)(uint64_t, uint64_t, uint64_t, uint64_t), uint64_t field)
{
    if (fn)
        fn(field, 0, 0, 0);
    g_after_notify = g_after_notify + 1;   // keeps it a call: the return address stays in this module
}

// (2.1.0) VISE's UI drawing table, as far as FramedVI's wallpaper window needs
// it (framedvi.cpp's UiBridge has the same layout): canvases that keep their
// pixels; the rest does nothing.
namespace {

struct Canvas {
    uint32_t w = 0, h = 0;
    std::vector<uint8_t> px;
};
std::map<uint32_t, Canvas> g_canvases;
uint32_t g_next_canvas = 1;
int g_canvas_draws = 0;

uint32_t VISE_CALL create_canvas(void*, uint32_t w, uint32_t h)
{
    if (!w || !h || w > 1024 || h > 1024)
        return 0;
    g_canvases[g_next_canvas] = {w, h, {}};
    return g_next_canvas++;
}

int VISE_CALL update_canvas(void*, uint32_t id, const uint8_t* px, std::size_t n, uint32_t stride)
{
    const auto it = g_canvases.find(id);
    if (it == g_canvases.end() || stride != it->second.w * 4u || n != std::size_t(stride) * it->second.h)
        return 0;
    it->second.px.assign(px, px + n);
    return 1;
}

int VISE_CALL draw_canvas(void*, uint32_t id, float, float, float, float, float, float, float, float)
{
    ++g_canvas_draws;
    return g_canvases.count(id) ? 1 : 0;
}

void VISE_CALL destroy_canvas(void*, uint32_t id) { g_canvases.erase(id); }

struct Bridge {
    uint32_t size = sizeof(Bridge);
    void* ctx = nullptr;
    void* before_canvas[20] = {};   // windows, widgets, text and fonts
    decltype(&create_canvas) create = &create_canvas;
    decltype(&update_canvas) update = &update_canvas;
    decltype(&draw_canvas) draw = &draw_canvas;
    decltype(&destroy_canvas) destroy = &destroy_canvas;
    void* after_canvas[4] = {};
};

} // namespace

extern "C" __declspec(dllexport) int VISE_CALL vise_core_get_ui_bridge(void* out, uint32_t size)
{
    const Bridge bridge;
    if (!out || size < sizeof bridge)
        return 0;
    std::memcpy(out, &bridge, sizeof bridge);
    return 1;
}
extern "C" __declspec(dllexport) int fake_canvases() { return static_cast<int>(g_canvases.size()); }
extern "C" __declspec(dllexport) int fake_canvas_draws() { return g_canvas_draws; }
// The newest canvas: its size, and a pixel as 0xRRGGBBAA.
extern "C" __declspec(dllexport) int fake_canvas_size(uint32_t* w, uint32_t* h)
{
    if (g_canvases.empty() || g_canvases.rbegin()->second.px.empty())
        return 0;
    *w = g_canvases.rbegin()->second.w;
    *h = g_canvases.rbegin()->second.h;
    return 1;
}
extern "C" __declspec(dllexport) uint32_t fake_canvas_pixel(uint32_t x, uint32_t y)
{
    if (g_canvases.empty())
        return 0;
    const Canvas& c = g_canvases.rbegin()->second;
    if (x >= c.w || y >= c.h || c.px.empty())
        return 0;
    const uint8_t* q = &c.px[(std::size_t(y) * c.w + x) * 4];
    return (uint32_t(q[0]) << 24) | (uint32_t(q[1]) << 16) | (uint32_t(q[2]) << 8) | q[3];
}
