// Drives PhoneWallpaper.asi the way VISE does (init, ticks, shutdown) against
// the stand-in vise_core.dll beside it. Usage:
//   fake_host <PhoneWallpaper.asi> <picture .png> <photo .jpg, 960x536> <scratch folder>
// The .jpg goes into a stand-in camera gallery the way the game keeps photos.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>

#include <vise.h>

#include <algorithm>
#include <initializer_list>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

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

template <typename T> T get(HMODULE m, const char* name)
{
    return reinterpret_cast<T>(GetProcAddress(m, name));
}

// Ticks for `seconds` of game time at 60 Hz, sleeping a little so the
// reading thread gets its turn.
void run(double seconds)
{
    for (int i = 0; i < static_cast<int>(seconds * 60); ++i) {
        if (g_tick)
            g_tick(g_tick_user, 1.0 / 60.0);
        Sleep(2);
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

void set_stamp(const std::string& path, int minutes_ago)
{
    HANDLE f = CreateFileA(path.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, 0, nullptr);
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    ULARGE_INTEGER t{{now.dwLowDateTime, now.dwHighDateTime}};
    t.QuadPart -= static_cast<ULONGLONG>(minutes_ago) * 60ull * 10000000ull;
    FILETIME ft{t.LowPart, t.HighPart};
    SetFileTime(f, nullptr, nullptr, &ft);
    CloseHandle(f);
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
constexpr uint64_t kStock = 0xC58E8A5D46542B25ull;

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
    if (argc < 5) {
        std::printf("usage: fake_host <PhoneWallpaper.asi> <picture.png> <photo.jpg> <scratch folder>\n");
        return 2;
    }
    const std::string scratch = argv[4];
    const std::string mods = scratch + "\\mods";
    const std::string photos = scratch + "\\photos";
    const std::string data = scratch + "\\data";
    const std::string gallery = data + "\\7952987A\\storage";
    const std::string ini_path = mods + "\\PhoneWallpaper\\PhoneWallpaper.ini";
    const std::string state_path = mods + "\\PhoneWallpaper\\state.ini";
    for (const auto& dir : {scratch, mods, mods + "\\PhoneWallpaper", photos, data, data + "\\7952987A", gallery})
        CreateDirectoryA(dir.c_str(), nullptr);
    CopyFileA(argv[2], (photos + "\\photo-1.png").c_str(), FALSE);
    CopyFileA(argv[2], (photos + "\\photo-2.png").c_str(), FALSE);
    set_stamp(photos + "\\photo-1.png", 20);
    set_stamp(photos + "\\photo-2.png", 10);
    // A camera photo taken 5 minutes ago, in both of the game's sizes (here
    // both files hold the same JPEG; the plugin takes the square one's).
    const std::string jpeg = read_text(argv[3]);
    const uint64_t taken = static_cast<uint64_t>(std::time(nullptr)) - 300;
    write_text(gallery + "\\GA412_5001", gallery_file(jpeg, 5001, taken, 960, 536));
    write_text(gallery + "\\GA812_5001", gallery_file(jpeg, 5001, taken, 536, 536));
    // The camera's photos and a folder of pictures.
    write_text(ini_path, "camera=1\r\npictures=" + photos + "\r\n");
    SetEnvironmentVariableA("LARP_MODS_DIR", mods.c_str());
    SetEnvironmentVariableA("LARP_DATA_DIR", data.c_str());
    g_home_a[0x50 / 8] = kOwnA;
    g_home_b[0x50 / 8] = kOwnB;
    g_home_c[0x50 / 8] = 0;   // the game has not put one there

    HMODULE core = LoadLibraryA("vise_core.dll");
    check(core != nullptr, "stand-in vise_core.dll loads");
    if (!core)
        return 1;
    auto tap = get<void (*)()>(core, "fake_tap");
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

    // --- first run: no earlier choice ---
    vise_plugin_info_v1 info{};
    check(init(&host, &info) == VISE_OK, "init ok");
    check(info.abi_major == 1 && std::string(info.name.data, info.name.len) == "PhoneWallpaper",
          "plugin info filled");
    check(g_tick != nullptr, "tick registered");
    const std::string ini = read_text(ini_path);
    check(ini.rfind("camera=1\r\npictures=" + photos + "\r\n", 0) == 0 && has(ini, "\r\ngallery_key=P\r\n") &&
              has(ini, "\r\nmove_left_key=Left\r\n") && has(ini, "\r\nmove_down_key=Down\r\n") &&
              has(ini, "\r\nzoom_out_key=\r\nzoom_in_key=\r\n") &&
              has(ini, "\r\nfit_key=F\r\nset_key=Space\r\ncancel_key=R\r\n") && !has(ini, "adjust"),
          "the settings file keeps its own lines and gets the window's keys added (arrows, F, Space, R; no zoom "
          "keys)");
    check(has(g_log, "camera photos from '") && has(g_log, "7952987A\\storage'") && has(g_log, "pictures from '"),
          "the log says where photos come from");

    run(0.5);
    check(app_id() == 7, "tile added (queued while the home is closed)");
    check(rgba_calls() == 1 && last_w() == 128 && last_h() == 128, "icon handed over first");
    check(wallpaper_sets() == 0, "no wallpaper set before a tap (no earlier choice)");

    // The phone opens: its own wallpaper is read from the home object.
    core_logs_home(g_home_a);
    open(1);
    run(0.2);
    check(has(g_log, "the phone's own wallpaper: 0x1111222233334444"),
          "the phone's own wallpaper read when the phone opens");
    check(has(read_text(state_path), "own=0x1111222233334444"), "and kept in state.ini");
    check(wallpaper_sets() == 0, "reading it sets nothing");

    tap();
    run(1.0);
    check(wallpaper() == key_for("phone_wallpaper_a"), "tap 1: the newest, the camera photo, set");
    check(last_w() == 343 && last_h() == 536, "tap 1: the 960x536 photo cut to the phone's shape (343x536)");
    check(has(last_tip(), "Wallpaper: camera photo, ") && has(last_tip(), "(1 of 3)"),
          "tap 1: the tip names it by when it was taken");
    check(has(read_text(state_path), "current=camera:5001"), "tap 1: choice saved");

    tap();
    run(1.0);
    check(wallpaper() == key_for("phone_wallpaper_b"), "tap 2: the next older, a picture, set (the other slot)");
    check(last_w() == 691 && last_h() == 1080, "tap 2: cut to the phone's shape (691x1080)");
    check(has(last_tip(), "photo-2.png (2 of 3)"), "tap 2: tip names it");
    run(5.0);
    check(live() == 3, "tap 2: the icon and two pictures of ours, no more");

    tap();
    run(1.0);
    check(has(last_tip(), "photo-1.png (3 of 3)"), "tap 3: the oldest");

    tap();
    run(0.5);
    check(wallpaper() == kOwnA, "tap 4: the phone's own wallpaper, as read");
    run(5.0);
    check(live() == 3, "tap 4: the two pictures are kept for the next picks");
    check(has(read_text(state_path), "current=\r\n"), "tap 4: the phone's own saved");

    tap();
    run(1.0);
    check(wallpaper() == key_for("phone_wallpaper_a"), "tap 5: round to the newest again (first slot)");

    // A new picture goes first.
    CopyFileA(argv[2], (photos + "\\photo-3.png").c_str(), FALSE);
    set_stamp(photos + "\\photo-3.png", 1);
    tap();
    run(1.0);
    check(has(last_tip(), "photo-3.png (1 of 4)"), "a new picture goes first");

    // Quick taps: only the last choice is shown.
    const int sets_before = wallpaper_sets();
    tap();
    tap();
    run(1.5);
    check(has(last_tip(), "photo-2.png (3 of 4)"), "two quick taps land two steps on");
    check(wallpaper_sets() - sets_before <= 2, "quick taps set at most one picture each");

    shutdown(&host);
    check(g_unregistered == 1, "shutdown unregisters the tick");

    // --- second run: the choice comes back once the phone opens ---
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
    check(wallpaper_sets() == sets + 1 &&
              has(g_log, "'photo-2.png' (691x1080 from 1920x1080), set again from the last run"),
          "then photo-2.png is set again (no tip)");
    check(has(read_text(state_path), "own=0x5555666677778888"), "the new own key is kept");
    shutdown(&host);

    // --- an unreadable choice ---
    open(0);
    write_text(photos + "\\photo-2.png", "not a picture");
    set_stamp(photos + "\\photo-2.png", 10);
    info = {};
    check(init(&host, &info) == VISE_OK, "third init ok");
    const int sets3 = wallpaper_sets();
    run(2.0);
    check(wallpaper_sets() == sets3, "an unreadable file is not set");
    check(has(g_log, "could not read 'photo-2.png'"), "and it is logged");
    shutdown(&host);

    // --- a VISE that cannot hand out its log: the choice is set at once ---
    CopyFileA(argv[2], (photos + "\\photo-2.png").c_str(), FALSE);
    set_stamp(photos + "\\photo-2.png", 10);
    g_log_read = false;
    info = {};
    check(init(&host, &info) == VISE_OK, "fourth init ok (no log_read)");
    const int sets4 = wallpaper_sets();
    run(1.5);
    check(wallpaper_sets() == sets4 + 1, "without log_read the last choice is set with the phone closed");
    tap();   // photo-2 -> photo-1
    run(1.0);
    check(has(last_tip(), "photo-1.png (4 of 4)"), "the next older follows");
    tap();   // photo-1 is the oldest: next is the phone's own
    run(0.5);
    check(wallpaper() == kOwnB, "the phone's own is the key read in an earlier run");
    shutdown(&host);
    g_log_read = true;

    // --- the home object has no wallpaper yet: the wait ends after a while ---
    write_text(state_path, "current=photo-2.png\r\ncurrent_stamp=0\r\nnewest_stamp=0\r\n");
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
    // newest_stamp 0: photo-3 counts as new, so the taps go photo-3, the
    // camera photo, photo-2, photo-1, then the phone's own (never read in
    // this state.ini).
    for (int i = 0; i < 4; ++i) {
        tap();
        run(1.0);
    }
    check(has(last_tip(), "photo-1.png (4 of 4)"), "taps reach the oldest picture");
    tap();
    run(0.5);
    check(wallpaper() == kStock, "the phone's own falls back to phone_home_background_01");
    shutdown(&host);

    // --- a camera photo chosen last time comes back; once deleted, it is skipped ---
    {
        const uint64_t taken_ticks = (taken + 11644473600ull) * 10000000ull;
        char state[256];
        std::snprintf(state, sizeof state, "current=camera:5001\r\ncurrent_stamp=%llu\r\nnewest_stamp=%llu\r\n",
                      static_cast<unsigned long long>(taken_ticks),
                      // newer than every file here: no picture counts as new
                      static_cast<unsigned long long>(taken_ticks + 10ull * 60 * 10000000));
        write_text(state_path, state);
    }
    open(0);
    info = {};
    check(init(&host, &info) == VISE_OK, "sixth init ok");
    core_logs_home(g_home_b);
    open(1);
    run(1.0);
    check(has(g_log, "'camera:5001' (343x536 from 960x536), set again from the last run") &&
              last_w() == 343 && last_h() == 536,
          "the camera photo is set again from its gallery file");
    DeleteFileA((gallery + "\\GA412_5001").c_str());
    DeleteFileA((gallery + "\\GA812_5001").c_str());
    tap();
    run(1.0);
    check(has(last_tip(), "photo-2.png (2 of 3)"), "the photo deleted from the gallery: the next older follows");
    shutdown(&host);

    // --- no photos at all ---
    write_text(ini_path, "camera=1\r\npictures=\r\n");
    write_text(state_path, "");
    info = {};
    check(init(&host, &info) == VISE_OK, "seventh init ok");
    tap();
    run(0.5);
    check(has(last_tip(), "no photos yet"), "an empty gallery says so");
    shutdown(&host);
    check(g_hooks == 0, "without the game's image nothing is hooked");

    // --- 1.5.1: a wallpaper chosen in the phone's Settings app takes the photo's place ---
    make_image();
    g_image_on = true;
    host.target_image = &host_target_image;
    host.register_hook = &host_register_hook;
    host.unregister_hook = &host_unregister_hook;
    auto vise_notify = get<void (*)(NotifyFn, uint64_t)>(core, "fake_vise_notify");
    check(vise_notify != nullptr, "the stand-in core calls the hooked function as VISE does");
    write_text(gallery + "\\GA412_5001", gallery_file(jpeg, 5001, taken, 960, 536));
    write_text(gallery + "\\GA812_5001", gallery_file(jpeg, 5001, taken, 536, 536));
    write_text(ini_path, "camera=1\r\npictures=" + photos + "\r\n");
    const uint64_t taken_ticks = (taken + 11644473600ull) * 10000000ull;
    char photo_state[256];
    std::snprintf(photo_state, sizeof photo_state,
                  "current=camera:5001\r\ncurrent_stamp=%llu\r\nnewest_stamp=%llu\r\nown=0x1111222233334444\r\n",
                  static_cast<unsigned long long>(taken_ticks),
                  static_cast<unsigned long long>(taken_ticks + 10ull * 60 * 10000000));
    const uint64_t photo_a = key_for("phone_wallpaper_a");
    const uint64_t photo_b = key_for("phone_wallpaper_b");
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
    // A tap sets a photo over B; the home builds with B: the photo stays; A chosen: A shows.
    tap();
    run(1.0);
    const uint64_t shown2 = wallpaper();
    check(is_photo(shown2), "a tap sets a photo again");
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
    check(wallpaper() == kOwnA && count(g_log, "the photo makes way") == 2,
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
    check(wallpaper() == kOwnA && count(g_log, "Settings app chose") == 2, "VISE's own writes are not the game's");
    shutdown(&host);
    check(g_unhooks == 1, "shutdown takes the hook off");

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
    uint64_t own_shown = 0;
    for (int i = 0; i < 8 && !own_shown; ++i) {
        const int before = wallpaper_sets();
        tap();
        run(1.5);
        if (wallpaper_sets() > before && !is_photo(wallpaper()))
            own_shown = wallpaper();
    }
    check(own_shown == kOwnB, "the Wallpaper tile goes back to the phone's own as chosen in Settings (B)");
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
    // A photo again (the tile); in Settings the ticked one is chosen and the
    // phone goes back home before the next tick: it still counts.
    screen(1, 14, 7, 0);
    tap();
    run(1.0);
    const uint64_t shown5 = wallpaper();
    check(is_photo(shown5), "11: a tap sets a photo again");
    screen(1, 13, kSettingsTile, 0);
    run(0.2);
    screen(1, -1, 0, 0);
    run(0.6);
    game_and_vise(g_homes[1], kOwnA, shown5);
    screen(1, 13, kSettingsTile, 0);
    run(0.3);
    check(wallpaper() == kOwnA && count(g_log, "chose the phone's own") == 2,
          "11: chosen just before going back home: it counts");
    // The phone closes and opens again: the home builds with A, nothing new.
    screen(0, -1, 0, 0);
    open(0);
    run(0.3);
    core_logs_home(g_homes[2].fields);
    game_writes(g_homes[2], kOwnA);
    open(1);
    screen(1, -1, 0, 0);
    run(0.6);
    check(wallpaper() == kOwnA && count(g_log, "makes way") == 2, "11: the phone again: the phone's own, nothing new");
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

    std::printf("%s (%d failed)\n", failures ? "FAILED" : "all passed", failures);
    return failures ? 1 : 0;
}
