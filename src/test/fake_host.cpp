// Drives FramedVI.asi the way VISE does (init, ticks, shutdown) against
// the stand-in vise_core.dll beside it. Usage:
//   fake_host <FramedVI.asi> <photo .jpg, 960x536> <scratch folder>
// The .jpg goes into a stand-in camera gallery the way the game keeps photos.
// 1.7.0 has no Wallpaper tile: a photo is set by the plugin itself, as the
// one chosen in an earlier run (state.ini), once the phone opens.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <timeapi.h>

#include <vise.h>

#include <algorithm>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#pragma comment(lib, "winmm.lib")

namespace {

int failures = 0;
void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        ++failures;
}

vise_tick_fn g_tick = nullptr;
void* g_tick_user = nullptr;
int g_unregistered = 0;
std::string g_log;

// The host's log history, as read_log hands it out.
std::vector<std::string> g_history;
bool g_log_read = true;   // the "log_read" capability

void VISE_CALL host_log(void*, vise_log_level_t level, vise_str_view_t message)
{
    const std::string line(message.data, message.len);
    std::printf("  [log %d] %s\n", static_cast<int>(level), line.c_str());
    g_log += line + "\n";
    g_history.push_back(line);
}

// What VISE's core logs when the phone's home object registers.
void core_logs_home(const void* home)
{
    char line[128];
    std::snprintf(line, sizeof line, "game ui phone: home registered home=%p", home);
    std::printf("  [core log] %s\n", line);
    g_history.push_back(line);
}

vise_status_t VISE_CALL host_read_log(void*, uint64_t after, vise_log_line_fn fn, void* user, uint64_t* out_last)
{
    if (!fn)
        return VISE_ERR_INVALID_ARG;
    uint64_t last = after;
    for (uint64_t sequence = after + 1; sequence <= g_history.size(); ++sequence) {
        const std::string& line = g_history[static_cast<std::size_t>(sequence - 1)];
        fn(user, sequence, VISE_LOG_WARN, {line.data(), line.size()});
        last = sequence;
    }
    if (out_last)
        *out_last = last;
    return VISE_OK;
}

vise_status_t VISE_CALL host_query_capability(void*, vise_str_view_t name, int32_t* out_present)
{
    *out_present = g_log_read && std::string(name.data, name.len) == "log_read" ? 1 : 0;
    return VISE_OK;
}

vise_status_t VISE_CALL host_register_tick(void*, vise_tick_fn fn, void* user, vise_handle_t* out)
{
    g_tick = fn;
    g_tick_user = user;
    out->id = 1;
    out->generation = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL host_unregister_tick(void*, vise_handle_t handle)
{
    if (handle.id == 1) {
        ++g_unregistered;
        g_tick = nullptr;
    }
    return VISE_OK;
}

// VISE's events (ABI 1.3, 1.8.0 test): the plugin's subscriptions, and what
// it emits.
struct Subscription {
    std::string name;
    vise_event_fn fn = nullptr;
    void* user = nullptr;
    uint32_t id = 0;
    bool on = false;
};
std::vector<Subscription> g_subs;
struct Emitted {
    std::string name, payload;
    uint32_t flags = 0;
};
std::vector<Emitted> g_emitted;
uint32_t g_next_sub = 1;

vise_status_t VISE_CALL host_subscribe_event(void*, vise_str_view_t name, vise_event_fn fn, void* user,
                                             vise_handle_t* out)
{
    if (!fn || !out || !name.data || !name.len)
        return VISE_ERR_INVALID_ARG;
    g_subs.push_back({std::string(name.data, name.len), fn, user, g_next_sub, true});
    out->id = g_next_sub++;
    out->generation = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL host_unsubscribe_event(void*, vise_handle_t handle)
{
    for (auto& s : g_subs) {
        if (s.id == handle.id && s.on) {
            s.on = false;
            return VISE_OK;
        }
    }
    return VISE_ERR_NOT_FOUND;
}

vise_status_t VISE_CALL host_emit_event(void*, vise_str_view_t name, vise_str_view_t payload, uint32_t flags)
{
    if (!name.data || !name.len)
        return VISE_ERR_INVALID_ARG;
    g_emitted.push_back({std::string(name.data, name.len),
                         payload.data ? std::string(payload.data, payload.len) : std::string(), flags});
    std::printf("  [event out] %s %s (flags %u)\n", g_emitted.back().name.c_str(), g_emitted.back().payload.c_str(),
                flags);
    return VISE_OK;
}

// Another mod's event, as VISE delivers it: to each subscription of its name.
int deliver(const char* name, const char* payload)
{
    int n = 0;
    for (const auto& s : g_subs) {
        if (s.on && s.name == name) {
            s.fn(s.user, {name, std::strlen(name)}, {payload, std::strlen(payload)});
            ++n;
        }
    }
    std::printf("  [event in] %s %s (%d listening)\n", name, payload, n);
    return n;
}

int listening(const char* name)
{
    int n = 0;
    for (const auto& s : g_subs)
        n += s.on && s.name == name ? 1 : 0;
    return n;
}

int listening_any()
{
    int n = 0;
    for (const auto& s : g_subs)
        n += s.on ? 1 : 0;
    return n;
}

std::size_t sent_count(const char* name)
{
    std::size_t n = 0;
    for (const auto& e : g_emitted)
        n += e.name == name ? 1 : 0;
    return n;
}

const Emitted* last_sent(const char* name)
{
    for (auto it = g_emitted.rbegin(); it != g_emitted.rend(); ++it) {
        if (it->name == name)
            return &*it;
    }
    return nullptr;
}

template <typename T> T get(HMODULE m, const char* name)
{
    return reinterpret_cast<T>(GetProcAddress(m, name));
}

// Ticks for `seconds` of game time at 60 Hz, sleeping a little (5 ms, with
// the 1 ms timer main() asks for) so the reading thread gets its turn.
void run(double seconds)
{
    for (int i = 0; i < static_cast<int>(seconds * 60); ++i) {
        if (g_tick)
            g_tick(g_tick_user, 1.0 / 60.0);
        Sleep(5);
    }
}

std::string read_text(const std::string& path)
{
    std::string out;
    if (FILE* f = std::fopen(path.c_str(), "rb")) {
        char buf[4096];
        size_t n;
        while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
            out.append(buf, n);
        std::fclose(f);
    }
    return out;
}

void write_text(const std::string& path, const std::string& text)
{
    if (FILE* f = std::fopen(path.c_str(), "wb")) {
        std::fwrite(text.data(), 1, text.size(), f);
        std::fclose(f);
    }
}

// A gallery file laid out the way the game writes one (GTA V's Snapmatic
// layout: ASAV header, JPEG, JSON, TITL, DESC, JEND).
std::string gallery_file(const std::string& jpeg, uint64_t uid, uint64_t creat, uint32_t width, uint32_t height)
{
    const uint32_t table = 0x170;
    const uint32_t jpeg_at = table + 16;
    const uint32_t capacity = std::max<uint32_t>(0x4cccc, static_cast<uint32_t>(jpeg.size()) + 64);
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
    put(title_at, "TITL", 4);
    put32(title_at + 4, 0x100);
    put(desc_at, "DESC", 4);
    put32(desc_at + 4, 0x100);
    put(end - 4, "JEND", 4);
    return b;
}

// Stand-ins for the phone's home object: VISE logs its field base, and the
// game's wallpaper key sits 0x50 past it.
alignas(16) uint64_t g_home_a[32];
alignas(16) uint64_t g_home_b[32];
alignas(16) uint64_t g_home_c[32];
constexpr uint64_t kOwnA = 0x1111222233334444ull;
constexpr uint64_t kOwnB = 0x5555666677778888ull;

bool has(const std::string& text, const char* part)
{
    return text.find(part) != std::string::npos;
}

std::size_t count(const std::string& text, const char* part)
{
    std::size_t n = 0;
    for (std::size_t at = text.find(part); at != std::string::npos; at = text.find(part, at + 1))
        ++n;
    return n;
}

// --- 1.5.1: the phone's Settings app ---
// A stand-in game image: the build stamp and the first bytes of the code the
// plugin checks (the Gallery's) and hooks (the field-notify function). The
// rest is reserved, unreadable memory (the Gallery's table reads fail: no
// Gallery, no calls into the stand-in code).
constexpr uint64_t kImageSize = 0xA000000;
uint8_t* g_image = nullptr;
bool g_image_on = false;   // target_image answers
constexpr uint64_t kNotifyRva = 0x1517F10;

void image_bytes(uint64_t rva, std::initializer_list<uint8_t> bytes)
{
    VirtualAlloc(g_image + (rva & ~0xFFFull), 0x2000, MEM_COMMIT, PAGE_READWRITE);
    std::copy(bytes.begin(), bytes.end(), g_image + rva);
}

void make_image()
{
    g_image = static_cast<uint8_t*>(VirtualAlloc(nullptr, kImageSize, MEM_RESERVE, PAGE_NOACCESS));
    image_bytes(0x1540FD0, {0x56, 0x48, 0x83, 0xEC, 0x30, 0x85, 0xC9, 0x0F});
    image_bytes(0x4B40, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53});
    image_bytes(0x4D9DAB0, {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A});
    image_bytes(kNotifyRva, {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x89, 0xCE, 0xE8});
}

vise_status_t VISE_CALL host_target_image(void*, vise_target_image_info_v1* out)
{
    if (!out || !g_image_on || !g_image)
        return VISE_ERR_UNAVAILABLE;
    out->coff_timestamp = 0x6AF783D4;
    out->base_address = reinterpret_cast<uint64_t>(g_image);
    out->image_size = kImageSize;
    out->build = {"1.0.2.1", 7};
    return VISE_OK;
}

using NotifyFn = uint64_t (*)(uint64_t, uint64_t, uint64_t, uint64_t);
NotifyFn g_detour = nullptr;
int g_hooks = 0;
int g_unhooks = 0;
int g_original_calls = 0;
uint64_t g_hook_rva = 0;

uint64_t fake_original(uint64_t, uint64_t, uint64_t, uint64_t)
{
    ++g_original_calls;
    return 0;
}

vise_status_t VISE_CALL host_register_hook(void*, const vise_hook_desc_v1* desc, vise_handle_t* out)
{
    if (!desc || desc->size != sizeof *desc || !desc->detour || !out || !g_image ||
        desc->target_rva >= kImageSize)
        return VISE_ERR_INVALID_ARG;
    g_hook_rva = desc->target_rva;
    if (desc->expected_len && std::memcmp(g_image + desc->target_rva, desc->expected, desc->expected_len) != 0)
        return VISE_ERR_NOT_FOUND;
    if (desc->original)
        *desc->original = reinterpret_cast<void*>(&fake_original);
    g_detour = reinterpret_cast<NotifyFn>(desc->detour);
    ++g_hooks;
    out->id = 9;
    out->generation = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL host_unregister_hook(void*, vise_handle_t handle)
{
    if (handle.id == 9) {
        ++g_unhooks;
        g_detour = nullptr;
    }
    return VISE_OK;
}

// A home object as the game makes it: its class first (type at +0x18), then
// the fields (VISE logs their base, the object + 8); the wallpaper key is at
// +0x50 of the fields.
struct FakeClass {
    uint8_t bytes[64] = {};
    FakeClass(uint32_t type) { std::memcpy(bytes + 0x18, &type, sizeof type); }
};
FakeClass g_home_class(0x910D6A0F);
FakeClass g_other_class(0x12345678);
struct FakeHome {
    uint64_t klass = reinterpret_cast<uint64_t>(&g_home_class);
    uint64_t fields[32] = {};
    uint64_t& wallpaper() { return fields[0x50 / 8]; }
    uint64_t field() { return reinterpret_cast<uint64_t>(&fields[0x50 / 8]); }
};
FakeHome g_homes[6];

// The game's script writes the key and tells the UI (from the game: this exe).
void game_writes(FakeHome& home, uint64_t key)
{
    home.wallpaper() = key;
    if (g_detour)
        g_detour(home.field(), 0, 0, 0);
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 4) {
        std::printf("usage: fake_host <FramedVI.asi> <photo.jpg> <scratch folder>\n");
        return 2;
    }
    timeBeginPeriod(1);
    const std::string scratch = argv[3];
    const std::string mods = scratch + "\\mods";
    const std::string data = scratch + "\\data";
    const std::string gallery = data + "\\7952987A\\storage";
    const std::string ini_path = mods + "\\FramedVI\\FramedVI.ini";
    const std::string state_path = mods + "\\FramedVI\\state.ini";
    // Up to 2.0.0 the mod's folder and settings had its old name (2.0.1 takes them).
    const std::string old_folder = mods + "\\PhoneWallpaper";
    const std::string old_ini_path = old_folder + "\\PhoneWallpaper.ini";
    for (const auto& dir : {scratch, mods, mods + "\\PhoneWallpaper", data, data + "\\7952987A", gallery})
        CreateDirectoryA(dir.c_str(), nullptr);
    // A camera photo taken 5 minutes ago, in both of the game's sizes (here
    // both files hold the same JPEG; the plugin takes the square one's).
    const std::string jpeg = read_text(argv[2]);
    const uint64_t taken = static_cast<uint64_t>(std::time(nullptr)) - 300;
    const auto put_photo = [&](const std::string& bytes) {
        write_text(gallery + "\\GA412_5001", gallery_file(bytes, 5001, taken, 960, 536));
        write_text(gallery + "\\GA812_5001", gallery_file(bytes, 5001, taken, 536, 536));
    };
    put_photo(jpeg);
    // A settings file as 1.2.0 to 1.6.0 had them, in the folder of the mod's
    // old name: taken from there at the first start (2.0.1), and camera and
    // pictures (the Wallpaper tile's) go. The old plugin's modsettings.ini goes.
    const std::string old_ini = "camera=1\r\npictures=" + scratch + "\\pictures\r\n";
    write_text(old_ini_path, old_ini);
    write_text(old_folder + "\\modsettings.ini", "[mod]\r\nname=Phone Wallpaper\r\nfile=PhoneWallpaper.ini\r\n");
    SetEnvironmentVariableA("LARP_MODS_DIR", mods.c_str());
    SetEnvironmentVariableA("LARP_DATA_DIR", data.c_str());
    g_home_a[0x50 / 8] = kOwnA;
    g_home_b[0x50 / 8] = kOwnB;
    g_home_c[0x50 / 8] = 0;   // the game has not put one there
    // The photo chosen in an earlier run, as state.ini keeps it, with `own`
    // (the phone's own wallpaper's line, or nothing).
    const uint64_t taken_ticks = (taken + 11644473600ull) * 10000000ull;
    const auto photo_state_with = [&](const char* own) {
        char text[256];
        std::snprintf(text, sizeof text, "current=camera:5001\r\ncurrent_stamp=%llu\r\n%s",
                      static_cast<unsigned long long>(taken_ticks), own);
        return std::string(text);
    };

    HMODULE core = LoadLibraryA("vise_core.dll");
    check(core != nullptr, "stand-in vise_core.dll loads");
    if (!core)
        return 1;
    auto open = get<void (*)(int)>(core, "fake_open");
    auto not_ready = get<void (*)(int)>(core, "fake_not_ready");
    auto wallpaper = get<uint64_t (*)()>(core, "fake_wallpaper");
    auto wallpaper_sets = get<int (*)()>(core, "fake_wallpaper_sets");
    auto rgba_calls = get<int (*)()>(core, "fake_rgba_calls");
    auto last_w = get<uint32_t (*)()>(core, "fake_last_w");
    auto last_h = get<uint32_t (*)()>(core, "fake_last_h");
    auto live = get<int (*)()>(core, "fake_live");
    auto last_tip = get<const char* (*)()>(core, "fake_last_tip");
    auto app_id = get<uint32_t (*)()>(core, "fake_app_id");
    auto key_for = get<uint64_t (*)(const char*)>(core, "fake_key_for");

    HMODULE plugin = LoadLibraryA(argv[1]);
    check(plugin != nullptr, "plugin loads");
    if (!plugin)
        return 1;
    auto init = get<vise_plugin_entry_fn>(plugin, "vise_plugin_init");
    auto shutdown = get<vise_plugin_shutdown_fn>(plugin, "vise_plugin_shutdown");
    check(init && shutdown, "plugin exports init and shutdown");

    int ctx = 0;
    vise_host_api_v1 host{};
    host.size = sizeof host;
    host.abi_major = VISE_ABI_MAJOR;
    host.abi_minor = VISE_ABI_MINOR;
    host.ctx = &ctx;
    host.log = &host_log;
    host.register_tick = &host_register_tick;
    host.unregister_tick = &host_unregister_tick;
    host.query_capability = &host_query_capability;
    host.read_log = &host_read_log;

    // --- (2.0.1) PhoneWallpaper.asi beside it: it stays off, nothing touched ---
    {
        const std::string beside = scratch + "\\plugins-old";
        CreateDirectoryA(beside.c_str(), nullptr);
        CopyFileA(argv[1], (beside + "\\FramedVI.asi").c_str(), FALSE);
        write_text(beside + "\\PhoneWallpaper.asi", "the old plugin");
        HMODULE twin = LoadLibraryA((beside + "\\FramedVI.asi").c_str());
        auto twin_init = twin ? get<vise_plugin_entry_fn>(twin, "vise_plugin_init") : nullptr;
        vise_plugin_info_v1 twin_info{};
        const vise_status_t twin_status = twin_init ? twin_init(&host, &twin_info) : VISE_ERR_INTERNAL;
        check(twin && twin != plugin && twin_status == VISE_ERR_UNAVAILABLE && g_tick == nullptr &&
                  has(g_log, "FramedVI stays off: PhoneWallpaper.asi, its plugin under the mod's old name") &&
                  GetFileAttributesA((mods + "\\FramedVI").c_str()) == INVALID_FILE_ATTRIBUTES &&
                  read_text(old_ini_path) == old_ini,
              "PhoneWallpaper.asi beside it: init says unavailable, no tick, no settings touched");
        if (twin)
            FreeLibrary(twin);
    }

    // --- first run: no earlier choice ---
    vise_plugin_info_v1 info{};
    check(init(&host, &info) == VISE_OK, "init ok");
    check(info.abi_major == 1 && std::string(info.name.data, info.name.len) == "FramedVI",
          "plugin info filled");
    check(g_tick != nullptr, "tick registered");
    check(has(g_log, "settings taken from the mod's old folder") &&
              GetFileAttributesA((old_folder + "\\modsettings.ini").c_str()) == INVALID_FILE_ATTRIBUTES &&
              read_text(old_ini_path) == old_ini,
          "the old folder's settings taken (it keeps them; its modsettings.ini goes)");
    const std::string ini = read_text(ini_path);
    check(!has(ini, "camera=") && !has(ini, "pictures=") && has(ini, "\r\ngallery_key=P\r\n") &&
              has(ini, "\r\nmove_left_key=Left\r\n") && has(ini, "\r\nmove_down_key=Down\r\n") &&
              has(ini, "\r\nzoom_out_key=\r\nzoom_in_key=\r\n") &&
              has(ini, "\r\nfit_key=F\r\nset_key=Space\r\ncancel_key=R\r\n") && !has(ini, "adjust"),
          "the settings file loses camera and pictures (the tile's) and gets the window's keys (arrows, F, "
          "Space, R; no zoom keys)");
    check(has(g_log, "camera photos from '") && has(g_log, "7952987A\\storage'") && !has(g_log, "pictures from"),
          "the log says where photos come from");

    run(0.5);
    check(app_id() == 0 && rgba_calls() == 0, "no tile on the phone, and no icon (1.7.0)");
    check(wallpaper_sets() == 0, "nothing set (no earlier choice)");

    // The phone opens: its own wallpaper is read from the home object.
    core_logs_home(g_home_a);
    open(1);
    run(0.2);
    check(has(g_log, "the phone's own wallpaper: 0x1111222233334444"),
          "the phone's own wallpaper read when the phone opens");
    check(has(read_text(state_path), "own=0x1111222233334444"), "and kept in state.ini");
    run(5.0);
    check(wallpaper_sets() == 0 && app_id() == 0 && live() == 0, "reading it sets nothing, and still no tile");
    shutdown(&host);
    check(g_unregistered == 1, "shutdown unregisters the tick");

    // --- second run: the photo chosen in an earlier run comes back once the phone opens ---
    write_text(state_path, photo_state_with("own=0x1111222233334444\r\n"));
    open(0);
    not_ready(3);
    const int sets = wallpaper_sets();
    info = {};
    check(init(&host, &info) == VISE_OK, "second init ok");
    run(10.0);
    check(wallpaper_sets() == sets, "the last choice waits while the phone stays closed");
    core_logs_home(g_home_b);
    open(1);
    run(0.3);
    check(has(g_log, "the phone's own wallpaper: 0x5555666677778888"),
          "the phone's own wallpaper read again (another home)");
    check(wallpaper_sets() == sets + 1 && wallpaper() == key_for("framedvi_a") &&
              has(g_log, "'camera:5001' (343x536 from 960x536), set again from the last run") &&
              last_w() == 343 && last_h() == 536,
          "then the camera photo is set again from its gallery file, cut to the phone's shape");
    check(std::string(last_tip()).empty(), "with no tip");
    const std::string state2 = read_text(state_path);
    check(has(state2, "own=0x5555666677778888") && has(state2, "current=camera:5001\r\n") &&
              !has(state2, "newest_stamp"),
          "state.ini: the new own key, the photo still chosen, no newest_stamp (the tile's)");
    run(5.0);
    check(live() == 1, "one picture of ours");
    shutdown(&host);

    // --- an unreadable choice ---
    open(0);
    put_photo("not a JPEG");
    info = {};
    check(init(&host, &info) == VISE_OK, "third init ok");
    const int sets3 = wallpaper_sets();
    run(2.0);
    check(wallpaper_sets() == sets3, "an unreadable photo is not set");
    check(has(g_log, "could not read 'camera:5001'"), "and it is logged");
    shutdown(&host);
    put_photo(jpeg);

    // --- a VISE that cannot hand out its log: the choice is set at once ---
    g_log_read = false;
    info = {};
    check(init(&host, &info) == VISE_OK, "fourth init ok (no log_read)");
    const int sets4 = wallpaper_sets();
    run(1.5);
    check(wallpaper_sets() == sets4 + 1, "without log_read the last choice is set with the phone closed");
    shutdown(&host);
    g_log_read = true;

    // --- the home object has no wallpaper yet: the wait ends after a while ---
    write_text(state_path, photo_state_with(""));
    info = {};
    check(init(&host, &info) == VISE_OK, "fifth init ok");
    const int sets5 = wallpaper_sets();
    core_logs_home(g_home_c);
    open(1);
    run(1.0);
    check(wallpaper_sets() == sets5, "waits while the phone's own cannot be read yet");
    run(1.5);
    check(wallpaper_sets() == sets5 + 1, "then the last choice is set anyway");
    check(has(g_log, "the phone's own wallpaper could not be read"), "and that is logged");
    shutdown(&host);

    // --- the photo deleted from the gallery since: nothing is set ---
    write_text(state_path, photo_state_with("own=0x5555666677778888\r\n"));
    DeleteFileA((gallery + "\\GA412_5001").c_str());
    DeleteFileA((gallery + "\\GA812_5001").c_str());
    open(0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "sixth init ok");
    const int sets6 = wallpaper_sets();
    core_logs_home(g_home_b);
    open(1);
    run(1.5);
    check(wallpaper_sets() == sets6 && has(g_log, "'camera:5001' is gone; the phone keeps its own wallpaper"),
          "a photo deleted from the gallery is not set, and that is logged");
    shutdown(&host);
    check(g_hooks == 0, "without the game's image nothing is hooked");
    put_photo(jpeg);

    // --- 1.5.1: a wallpaper chosen in the phone's Settings app takes the photo's place ---
    make_image();
    g_image_on = true;
    host.target_image = &host_target_image;
    host.register_hook = &host_register_hook;
    host.unregister_hook = &host_unregister_hook;
    auto vise_notify = get<void (*)(NotifyFn, uint64_t)>(core, "fake_vise_notify");
    check(vise_notify != nullptr, "the stand-in core calls the hooked function as VISE does");
    const std::string photo_state = photo_state_with("own=0x1111222233334444\r\n");
    const uint64_t photo_a = key_for("framedvi_a");
    const uint64_t photo_b = key_for("framedvi_b");
    const auto is_photo = [&](uint64_t key) { return key == photo_a || key == photo_b; };
    // VISE at a home's registration, and after the game's write: its key, told of.
    const auto vise_writes = [&](FakeHome& home, uint64_t key) {
        home.wallpaper() = key;
        vise_notify(g_detour, home.field());
    };

    write_text(state_path, photo_state);
    open(0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "eighth init ok (the game's image and hooks)");
    check(g_hooks == 1 && g_hook_rva == kNotifyRva && g_detour != nullptr, "the game's field-notify function is hooked");
    check(has(g_log, "the phone's Settings app is followed"), "the log says the Settings app is followed");
    // The phone opens: the game writes its own (A) into the new home; the photo comes back.
    core_logs_home(g_homes[0].fields);
    game_writes(g_homes[0], kOwnA);
    open(1);
    run(1.0);
    const uint64_t shown = wallpaper();
    check(is_photo(shown), "the photo is set again from the last run");
    check(g_original_calls >= 1, "the hooked function still runs");
    vise_writes(g_homes[0], shown);
    run(0.2);
    // The home builds again (the phone opened again): the game writes its own, VISE the photo.
    core_logs_home(g_homes[1].fields);
    vise_writes(g_homes[1], shown);
    game_writes(g_homes[1], kOwnA);
    vise_writes(g_homes[1], shown);
    run(0.3);
    check(wallpaper() == shown && !has(g_log, "Settings app chose"),
          "the home building again with the phone's own: the photo stays");
    // In the Settings app another wallpaper (B) is chosen; back home, the game writes it.
    core_logs_home(g_homes[2].fields);
    vise_writes(g_homes[2], shown);
    game_writes(g_homes[2], kOwnB);
    vise_writes(g_homes[2], shown);
    run(0.3);
    check(wallpaper() == kOwnB, "a wallpaper chosen in the Settings app takes the photo's place");
    check(has(g_log, "the phone's Settings app chose another wallpaper: 0x5555666677778888 (was "
                     "0x1111222233334444); the photo makes way for it"),
          "and that is logged");
    std::string state_now = read_text(state_path);
    check(has(state_now, "current=\r\n") && has(state_now, "own=0x5555666677778888"),
          "state.ini: no photo chosen, the phone's own is B");
    // Home again with B: nothing new.
    core_logs_home(g_homes[3].fields);
    vise_writes(g_homes[3], kOwnB);
    game_writes(g_homes[3], kOwnB);
    run(0.3);
    check(count(g_log, "Settings app chose") == 1 && wallpaper() == kOwnB, "the same key again changes nothing");
    shutdown(&host);
    check(g_unhooks == 1, "shutdown takes the hook off");

    // --- the photo over B, the phone's own then: the home builds with B, the
    // photo stays; A chosen in the Settings app: A shows ---
    write_text(state_path, photo_state_with("own=0x5555666677778888\r\n"));
    open(0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "eighth init again ok (the photo over B)");
    core_logs_home(g_homes[3].fields);
    game_writes(g_homes[3], kOwnB);
    open(1);
    run(1.0);
    const uint64_t shown2 = wallpaper();
    check(is_photo(shown2), "the photo is set again over B");
    vise_writes(g_homes[3], shown2);
    run(0.2);
    core_logs_home(g_homes[4].fields);
    vise_writes(g_homes[4], shown2);
    game_writes(g_homes[4], kOwnB);
    vise_writes(g_homes[4], shown2);
    run(0.3);
    check(wallpaper() == shown2, "the photo stays while the game writes the phone's own (B)");
    core_logs_home(g_homes[5].fields);
    vise_writes(g_homes[5], shown2);
    game_writes(g_homes[5], kOwnA);
    vise_writes(g_homes[5], shown2);
    run(0.3);
    check(wallpaper() == kOwnA && count(g_log, "the photo makes way") == 1,
          "A chosen in the Settings app takes the photo's place");
    // The home's memory taken by another object: its field is not followed.
    g_homes[5].klass = reinterpret_cast<uint64_t>(&g_other_class);
    game_writes(g_homes[5], 0x9999AAAABBBBCCCCull);
    run(0.3);
    check(wallpaper() == kOwnA && has(g_log, "is not a home object's field now"),
          "a field that is no longer a home's is not followed");
    g_homes[5].klass = reinterpret_cast<uint64_t>(&g_home_class);
    // VISE writing another key there (another mod's wallpaper): not the game's choice.
    vise_writes(g_homes[5], 0x7777777777777777ull);
    run(0.3);
    check(wallpaper() == kOwnA && count(g_log, "Settings app chose") == 1, "VISE's own writes are not the game's");
    shutdown(&host);
    check(g_unhooks == 2, "shutdown takes the hook off again");

    // --- nothing of ours set: the phone's own follows the Settings app ---
    write_text(state_path, "current=\r\nown=0x1111222233334444\r\n");
    open(0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "ninth init ok");
    const int sets9 = wallpaper_sets();
    core_logs_home(g_homes[0].fields);
    game_writes(g_homes[0], kOwnA);
    open(1);
    run(0.5);
    core_logs_home(g_homes[1].fields);
    game_writes(g_homes[1], kOwnB);
    run(0.3);
    check(wallpaper_sets() == sets9, "nothing of ours set: nothing is set");
    check(has(read_text(state_path), "own=0x5555666677778888"), "the phone's own follows the Settings app (B)");
    shutdown(&host);

    // --- the phone's own unread when the photo came back: the first key the game writes is learned ---
    write_text(state_path, photo_state);
    open(0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "tenth init ok");
    g_homes[2].wallpaper() = 0;   // the game has not put one there
    core_logs_home(g_homes[2].fields);
    open(1);
    run(2.8);
    const uint64_t shown3 = wallpaper();
    check(is_photo(shown3) && has(g_log, "could not be read"), "the photo comes back after the wait");
    core_logs_home(g_homes[3].fields);
    vise_writes(g_homes[3], shown3);
    game_writes(g_homes[3], kOwnB);
    vise_writes(g_homes[3], shown3);
    run(0.3);
    check(wallpaper() == shown3 && has(g_log, "the phone's own wallpaper: 0x5555666677778888 (was 0x1111222233334444)"),
          "the first key seen is the phone's own (B, not the A of state.ini): the photo stays");
    core_logs_home(g_homes[4].fields);
    vise_writes(g_homes[4], shown3);
    game_writes(g_homes[4], kOwnA);
    vise_writes(g_homes[4], shown3);
    run(0.3);
    check(wallpaper() == kOwnA, "then A chosen in the Settings app takes the photo's place");
    shutdown(&host);

    // --- 1.5.2: the wallpaper the Settings app shows ticked (the phone's own) chosen ---
    // As traced in the game: the Settings app writes the chosen key into the
    // live home at once (no new home), and VISE writes the photo back over it.
    auto screen = get<void (*)(int, int, uint32_t, int)>(core, "fake_screen");
    auto no_screen = get<void (*)(int)>(core, "fake_no_screen");
    auto grid = get<void (*)(int, uint64_t, uint64_t)>(core, "fake_grid");
    check(screen != nullptr && no_screen != nullptr && grid != nullptr,
          "the stand-in core gives the phone's screen state");
    constexpr uint32_t kSettingsTile = 0xA4FEB6F7;   // JOAAT "settings"
    constexpr uint32_t kOtherTile = 0x25584DB6;      // another stock app's tile
    const auto game_and_vise = [&](FakeHome& home, uint64_t key, uint64_t vise_key) {
        game_writes(home, key);
        vise_writes(home, vise_key);
    };
    write_text(state_path, photo_state);   // the photo from the last run; the phone's own A
    open(0);
    screen(0, -1, 0, 0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "eleventh init ok");
    core_logs_home(g_homes[0].fields);
    game_writes(g_homes[0], kOwnA);
    open(1);
    screen(1, -1, 0, 0);
    run(1.0);
    const uint64_t shown4 = wallpaper();
    check(is_photo(shown4), "11: the photo is set again from the last run");
    vise_writes(g_homes[0], shown4);
    run(0.2);
    screen(1, 4, kOtherTile, 0);
    run(0.2);
    game_and_vise(g_homes[0], kOwnA, shown4);
    run(0.3);
    check(wallpaper() == shown4, "11: the phone's own written with a home tile focused: the photo stays");
    screen(1, -1, 0, 0);   // that tile's app opened
    run(0.3);
    game_and_vise(g_homes[0], kOwnA, shown4);
    run(0.3);
    check(wallpaper() == shown4, "11: ... in another app: the photo stays");
    screen(1, 13, kSettingsTile, 0);
    run(0.2);
    screen(1, -1, 0, 1);   // Settings opened, an overlay drawn over the phone
    run(0.3);
    game_and_vise(g_homes[0], kOwnA, shown4);
    run(0.3);
    check(wallpaper() == shown4, "11: ... with an overlay drawn: the photo stays");
    screen(1, -1, 0, 0);   // in the Settings app, long enough
    run(0.6);
    core_logs_home(g_homes[1].fields);   // a new home at once: its building
    vise_writes(g_homes[1], shown4);
    game_and_vise(g_homes[1], kOwnA, shown4);
    run(0.3);
    check(wallpaper() == shown4 && !has(g_log, "chose the phone's own"),
          "11: a home building just after the Settings app: the photo stays");
    // A page turned from the Settings tile, as VISE's paging turns it: no
    // tile focused for two ticks (no fill or clear counted), then the new
    // page's first tile. The game writing the phone's own then is not a choice.
    screen(1, 13, kSettingsTile, 0);
    run(0.6);
    screen(1, -1, 0, 0);
    game_and_vise(g_homes[1], kOwnA, shown4);
    run(2.0 / 60);
    screen(1, 0, kOtherTile, 0);
    run(0.3);
    check(wallpaper() == shown4 && !has(g_log, "chose the phone's own"),
          "11: a page turned from the Settings tile: the photo stays");
    // The home's grid filled again while the Settings app is open: not a choice.
    screen(1, 13, kSettingsTile, 0);
    run(0.2);
    screen(1, -1, 0, 0);
    run(0.6);
    grid(1, 1, 2);
    game_and_vise(g_homes[1], kOwnA, shown4);
    run(0.3);
    grid(0, 2, 2);
    run(0.3);
    check(wallpaper() == shown4 && !has(g_log, "chose the phone's own"),
          "11: the home's grid filled again in the Settings app: the photo stays");
    screen(1, 13, kSettingsTile, 0);
    run(0.2);
    screen(1, -1, 0, 0);
    run(0.6);
    game_and_vise(g_homes[1], kOwnA, shown4);
    run(0.3);
    check(wallpaper() == kOwnA, "11: the ticked one (the phone's own) chosen in the Settings app takes the photo's place");
    check(has(g_log, "the phone's Settings app chose the phone's own wallpaper: 0x1111222233334444; "
                     "the photo makes way for it"),
          "11: and that is logged");
    state_now = read_text(state_path);
    check(has(state_now, "current=\r\n") && has(state_now, "own=0x1111222233334444"),
          "11: state.ini: no photo chosen, the phone's own is still A");
    game_writes(g_homes[1], kOwnA);
    run(0.3);
    check(count(g_log, "chose the phone's own") == 1 && wallpaper() == kOwnA,
          "11: chosen again with no photo set: nothing more");
    shutdown(&host);

    // --- 11b: the photo again (from the last run); in Settings the ticked
    // one is chosen and the phone goes back home before the next tick: it
    // still counts ---
    write_text(state_path, photo_state);   // the photo; the phone's own A
    open(0);
    screen(0, -1, 0, 0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "eleventh init again ok");
    core_logs_home(g_homes[1].fields);
    game_writes(g_homes[1], kOwnA);
    open(1);
    screen(1, -1, 0, 0);
    run(1.0);
    const uint64_t shown5 = wallpaper();
    check(is_photo(shown5), "11b: the photo is set again from the last run");
    vise_writes(g_homes[1], shown5);
    run(0.2);
    screen(1, 13, kSettingsTile, 0);
    run(0.2);
    screen(1, -1, 0, 0);
    run(0.6);
    game_and_vise(g_homes[1], kOwnA, shown5);
    screen(1, 13, kSettingsTile, 0);
    run(0.3);
    check(wallpaper() == kOwnA && count(g_log, "chose the phone's own") == 1,
          "11b: chosen just before going back home: it counts");
    // The phone closes and opens again: the home builds with A, nothing new.
    screen(0, -1, 0, 0);
    open(0);
    run(0.3);
    core_logs_home(g_homes[2].fields);
    game_writes(g_homes[2], kOwnA);
    open(1);
    screen(1, -1, 0, 0);
    run(0.6);
    check(wallpaper() == kOwnA && count(g_log, "makes way") == 1, "11b: the phone again: the phone's own, nothing new");
    shutdown(&host);
    grid(0, 0, 0);

    // --- a VISE without the phone's screen state: the ticked one leaves the photo ---
    no_screen(1);
    write_text(state_path, photo_state);
    open(0);
    screen(0, -1, 0, 0);
    g_log.clear();
    info = {};
    check(init(&host, &info) == VISE_OK, "twelfth init ok");
    core_logs_home(g_homes[3].fields);
    game_writes(g_homes[3], kOwnA);
    open(1);
    screen(1, -1, 0, 0);
    run(1.0);
    const uint64_t shown6 = wallpaper();
    check(is_photo(shown6), "12: the photo is set again from the last run");
    check(has(g_log, "does not give the phone's screen state"), "12: the log says the ticked one is not seen");
    vise_writes(g_homes[3], shown6);
    screen(1, 13, kSettingsTile, 0);
    run(0.2);
    screen(1, -1, 0, 0);
    run(0.6);
    game_and_vise(g_homes[3], kOwnA, shown6);
    run(0.3);
    check(wallpaper() == shown6 && !has(g_log, "chose the phone's own"), "12: the ticked one chosen: the photo stays");
    game_and_vise(g_homes[3], kOwnB, shown6);
    run(0.3);
    check(wallpaper() == kOwnB, "12: another wallpaper chosen still takes the photo's place");
    shutdown(&host);
    no_screen(0);

    // --- 13 (1.8.0, 2.0.0): the lock screen's script: lock_screen, the phone's home, the photo ---
    auto has_picture = get<int (*)(const char*)>(core, "fake_has");
    auto last_name = get<const char* (*)()>(core, "fake_last_name");
    auto tips = get<int (*)()>(core, "fake_tips");
    auto last_light = get<double (*)()>(core, "fake_last_light");
    check(has_picture != nullptr && last_name != nullptr && tips != nullptr && last_light != nullptr,
          "13: the stand-in core says which pictures it holds, and how light the last one is");
    {
        constexpr char kLockEvent[] = "framedvi:lock_screen";
        constexpr char kSettingsEvent[] = "framedvi:settings";
        constexpr char kHomeEvent[] = "framedvi:home";
        constexpr char kHello[] = "framedvi:hello";
        constexpr char kHello210[] = "{\"version\":\"2.1.0\",\"wallpaper\":1}";
        host.subscribe_event = &host_subscribe_event;
        host.unsubscribe_event = &host_unsubscribe_event;
        host.emit_event = &host_emit_event;
        const std::string lock_lines = "lock=camera:5001\r\nlock_stamp=" + std::to_string(taken_ticks) +
                                       "\r\nlock_zoom=1.000\r\nlock_x=0.000\r\nlock_y=0.000\r\ntarget=lock\r\n";
        write_text(state_path, photo_state + lock_lines);
        open(0);
        screen(0, -1, 0, 0);
        g_log.clear();
        g_emitted.clear();
        info = {};
        check(init(&host, &info) == VISE_OK, "13: init ok (with VISE's events)");
        check(listening(kHello) == 1 && listening_any() == 1,
              "13: the plugin listens for its lock screen script's hello, and for nothing else");
        check(has(g_log, "the lock screen: on, a photo for it offered once its script says hello") &&
                  has(g_log, ", the lock screen's 'camera:5001'"),
              "13: the log says the lock screen is on, that its photo waits for its script, and names the photo");
        const std::string ini_text = read_text(ini_path);
        check(has(ini_text, "\r\nlock_screen=1\r\n\r\n; lock_screen_photo:") &&
                  has(ini_text, "\r\nlock_screen_photo=1\r\n") && !has(ini_text, "Phone Lock Screen"),
              "13: the settings file has lock_screen, then lock_screen_photo");
        run(1.0);
        const Emitted* setting = last_sent(kSettingsEvent);
        check(sent_count(kSettingsEvent) == 1 && setting && setting->payload == "{\"lock_screen\":true}" &&
                  (setting->flags & VISE_EVENT_EMIT_DEFERRED) != 0,
              "13: its script is told lock_screen once at the start (deferred)");
        // The phone's home, as VISE's log gives it: its script is told where (2.0.0).
        core_logs_home(g_home_b);
        run(0.3);
        char want_home[64];
        std::snprintf(want_home, sizeof want_home, "{\"home\":\"0x%016llX\",\"n\":",
                      static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(g_home_b)));
        const Emitted* home = last_sent(kHomeEvent);
        check(home && home->payload.rfind(want_home, 0) == 0 && home->payload.back() == '}' &&
                  (home->flags & VISE_EVENT_EMIT_DEFERRED) != 0 &&
                  has(g_log, "the lock screen's script was told where the phone's home is (for its reminders)"),
              "13: a home logged: its script is told where it is (deferred), and the log says so");
        const std::size_t homes0 = sent_count(kHomeEvent);
        run(0.5);
        check(sent_count(kHomeEvent) == homes0, "13: told once a home");
        const int tips0 = tips();
        // a) A script of another version that can't show a photo: none offered, a warning;
        // lock_screen and the home told again (its hello: it may have just loaded).
        const std::size_t settings_a = sent_count(kSettingsEvent);
        check(deliver(kHello, "{\"version\":\"1.9.9\"}") == 1, "13a: a hello of another version delivered");
        run(1.0);
        check(has(g_log, "the lock screen's script is 1.9.9, this plugin 2.1.0: put in both from the same FramedVI") &&
                  has(g_log, "the lock screen's script is running but can't show a photo") &&
                  sent_count(kLockEvent) == 0 && !has_picture("framedvi_lock"),
              "13a: no photo offered, nothing sent of one, no picture; the versions logged");
        home = last_sent(kHomeEvent);
        check(sent_count(kSettingsEvent) == settings_a + 1 && sent_count(kHomeEvent) == homes0 + 1 && home &&
                  home->payload.rfind(want_home, 0) == 0,
              "13a: after its hello: lock_screen and the home again");
        // b) 2.1.0: the photo from the last run, cut to the lock screen's shape, and its script told.
        const int rgba_b = rgba_calls();
        g_log.clear();
        check(deliver(kHello, kHello210) == 1, "13b: a hello of 2.1.0 delivered");
        run(1.0);
        char want[200];
        std::snprintf(want, sizeof want,
                      "{\"photo\":true,\"key\":\"0x%016llX\",\"name\":\"framedvi_lock\",\"width\":307,"
                      "\"height\":536,\"dim\":0.30}",
                      static_cast<unsigned long long>(key_for("framedvi_lock")));
        const Emitted* told = last_sent(kLockEvent);
        check(has(g_log, "the lock screen's script is running: the wallpaper window offers the lock screen") &&
                  !has(g_log, "put in both from the same") && has_picture("framedvi_lock") &&
                  rgba_calls() == rgba_b + 1 && std::string(last_name()) == "framedvi_lock" &&
                  last_w() == 307 && last_h() == 536,
              "13b: the lock screen's photo from the last run is read, cut to its shape (307x536 of 960x536)");
        check(told && told->payload == want && (told->flags & VISE_EVENT_EMIT_DEFERRED) != 0,
              "13b: its script is told the picture's key and name (deferred)");
        check(sent_count(kLockEvent) == 1, "13b: told once, when the photo is ready (not of its own background first)");
        check(has(g_log, "lock screen: 'camera:5001' (307x536 from 960x536), set again from the last run") &&
                  tips() == tips0,
              "13b: logged, with no tip");
        // c) Its script again (reloaded): told again, the photo not read again.
        const std::size_t sent_c = sent_count(kLockEvent);
        const std::size_t settings_c = sent_count(kSettingsEvent);
        deliver(kHello, "{ \"wallpaper\" : 1, \"version\" : \"2.1.0\" }");
        run(0.5);
        told = last_sent(kLockEvent);
        check(sent_count(kLockEvent) == sent_c + 1 && told && told->payload == want && rgba_calls() == rgba_b + 1 &&
                  sent_count(kSettingsEvent) == settings_c + 1,
              "13c: a hello again (its script reloaded): told again, nothing read again");
        // d) lock_screen_photo off in the settings (as Manage Mods writes it): its own background at once.
        const std::string ini_on = read_text(ini_path);
        std::string ini_off = ini_on;
        ini_off.replace(ini_off.find("lock_screen_photo=1"), std::strlen("lock_screen_photo=1"), "lock_screen_photo=0");
        Sleep(30);
        write_text(ini_path, ini_off);
        run(1.0);
        told = last_sent(kLockEvent);
        check(told && told->payload == "{\"photo\":false}" &&
                  has(g_log, "lock_screen_photo read again from FramedVI.ini: off") &&
                  has(g_log, "the lock screen shows its own background (lock_screen_photo is off)") &&
                  has_picture("framedvi_lock"),
              "13d: lock_screen_photo off: the lock screen's own background at once; the picture kept");
        // e) On again: the photo again, not read again.
        Sleep(30);
        write_text(ini_path, ini_on);
        run(1.0);
        told = last_sent(kLockEvent);
        check(told && told->payload == want && has(g_log, "lock_screen_photo read again from FramedVI.ini: on") &&
                  rgba_calls() == rgba_b + 1,
              "13e: on again: the photo again, without reading it again");
        // f) lock_screen off in the settings (as Manage Mods writes it): its script told at once.
        const std::size_t sent_f = sent_count(kLockEvent);
        std::string ini_screen_off = ini_on;
        ini_screen_off.replace(ini_screen_off.find("\r\nlock_screen=1"), std::strlen("\r\nlock_screen=1"),
                               "\r\nlock_screen=0");
        Sleep(30);
        write_text(ini_path, ini_screen_off);
        run(1.0);
        setting = last_sent(kSettingsEvent);
        check(setting && setting->payload == "{\"lock_screen\":false}" &&
                  has(g_log, "lock_screen read again from FramedVI.ini: off") && sent_count(kLockEvent) == sent_f,
              "13f: lock_screen off: its script told at once; the photo's event not sent again");
        Sleep(30);
        write_text(ini_path, ini_on);
        run(1.0);
        setting = last_sent(kSettingsEvent);
        check(setting && setting->payload == "{\"lock_screen\":true}" &&
                  has(g_log, "lock_screen read again from FramedVI.ini: on"),
              "13f: on again: told at once");
        shutdown(&host);
        check(listening_any() == 0, "13: shutdown stops listening");
        // g) The lock screen's photo gone; a photo for the home screen only.
        write_text(state_path, photo_state + "lock=camera:9999\r\nlock_stamp=1\r\n");
        g_log.clear();
        g_emitted.clear();
        info = {};
        check(init(&host, &info) == VISE_OK, "13g: init ok");
        run(0.5);
        const int rgba_g = rgba_calls();
        deliver(kHello, kHello210);
        run(1.0);
        told = last_sent(kLockEvent);
        check(has(g_log, "'camera:9999' is gone; the lock screen keeps its own background") && told &&
                  told->payload == "{\"photo\":false}" && rgba_calls() == rgba_g,
              "13g: the lock screen's photo gone: logged, and its own background");
        check(has(read_text(state_path), "lock=camera:9999"), "13g: the choice is kept (the photo may come back)");
        shutdown(&host);
        // h) lock_screen_photo off at start: no picture read until it is turned on.
        write_text(state_path, photo_state + lock_lines);
        write_text(ini_path, ini_off);
        g_log.clear();
        g_emitted.clear();
        info = {};
        check(init(&host, &info) == VISE_OK, "13h: init ok (lock_screen_photo off)");
        check(has(g_log, "(lock_screen_photo is off)"), "13h: the log says it is off");
        run(0.5);
        const int rgba_h = rgba_calls();
        deliver(kHello, kHello210);
        run(1.0);
        told = last_sent(kLockEvent);
        check(told && told->payload == "{\"photo\":false}" && rgba_calls() == rgba_h,
              "13h: off at start: its own background, the photo not read");
        Sleep(30);
        write_text(ini_path, ini_on);
        run(1.5);
        told = last_sent(kLockEvent);
        check(told && told->payload == want && rgba_calls() == rgba_h + 1,
              "13h: turned on: the photo is read and shown");
        shutdown(&host);
        // i) The lock screen's darkness (1.8.0) from the last run: its script is told
        // how strong to draw its black; the picture itself is not darkened.
        double lock_light[2] = {};
        for (const int i : {0, 1}) {
            write_text(state_path, photo_state + lock_lines + (i ? "lock_dim=0.55\r\n" : "lock_dim=0\r\n"));
            g_log.clear();
            g_emitted.clear();
            info = {};
            check(init(&host, &info) == VISE_OK, "13i: init ok");
            run(0.5);
            deliver(kHello, kHello210);
            run(1.0);
            told = last_sent(kLockEvent);
            lock_light[i] = last_light();
            const char* const dim_json = i ? ",\"dim\":0.55}" : ",\"dim\":0.00}";
            check(told && told->payload.size() > std::strlen(dim_json) &&
                      told->payload.compare(told->payload.size() - std::strlen(dim_json), std::string::npos,
                                            dim_json) == 0 &&
                      has(g_log, i ? "(307x536, darkness 55%)" : "(307x536, darkness 0%)"),
                  i ? "13i: lock_dim=0.55: its script is told \"dim\":0.55, and the log says 55%"
                    : "13i: lock_dim=0: told \"dim\":0.00 (no black at all)");
            shutdown(&host);
        }
        check(lock_light[0] > 20.0 && std::abs(lock_light[1] - lock_light[0]) < 0.01,
              "13i: the lock screen's picture is the same either way (its script darkens it)");
        // j) lock_screen off at start (2.0.0): logged, and its script told so first.
        write_text(ini_path, ini_screen_off);
        g_log.clear();
        g_emitted.clear();
        info = {};
        check(init(&host, &info) == VISE_OK, "13j: init ok (lock_screen off)");
        run(0.5);
        setting = last_sent(kSettingsEvent);
        check(has(g_log, "the lock screen: off (lock_screen)") && sent_count(kSettingsEvent) == 1 && setting &&
                  setting->payload == "{\"lock_screen\":false}",
              "13j: off at start: logged, and its script told so");
        shutdown(&host);
        write_text(ini_path, ini_on);
        host.subscribe_event = nullptr;
        host.unsubscribe_event = nullptr;
        host.emit_event = nullptr;
    }

    // --- 14 (1.8.0): the home screen's darkness, from the last run: the photo itself darker ---
    {
        double light[2] = {};
        for (const int i : {0, 1}) {
            write_text(state_path, photo_state_with("own=0x1111222233334444\r\n") + (i ? "dim=0.50\r\n" : ""));
            open(0);
            g_log.clear();
            info = {};
            check(init(&host, &info) == VISE_OK, "14: init ok");
            const int sets14 = wallpaper_sets();
            core_logs_home(g_home_b);
            open(1);
            run(0.5);
            check(wallpaper_sets() == sets14 + 1 && last_w() == 343 && last_h() == 536,
                  "14: the photo set again from the last run");
            light[i] = last_light();
            if (i)
                check(has(g_log, "'camera:5001' (343x536 from 960x536, darkness 50%), set again from the last run"),
                      "14: logged with its darkness");
            shutdown(&host);
        }
        check(light[0] > 20.0 && std::abs(light[1] / light[0] - 0.5) < 0.02,
              "14: dim=0.50: the home screen's photo half as light");
    }

    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}
