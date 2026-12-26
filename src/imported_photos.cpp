// The Imported Photos album (2.1.0): FramedVI's own album in the phone's
// Gallery app, with the player's own pictures from a folder on the PC. The
// wallpaper window works on them as on the Camera app's photos.
//
// The idea of a folder of the player's own pictures came from BetterSettings
// VI (BSVI) by Nagatito, https://github.com/Nagatito/bsvi. None of its code is
// used here.
//
// The folder (imported_folder in the settings; "Imported Photos" in the
// player's Pictures folder unless it names another):
//  - it is read on a thread of its own, below normal priority, from the
//    plugin's first tick on: its newest pictures (kMostPictures at most; JPG,
//    PNG, BMP, GIF's first frame, TIFF, and WebP, HEIC or AVIF where Windows
//    has their decoders), each turned upright by its EXIF orientation and made
//    at most kMostSide pixels on its longer side. (The Gallery's full view
//    draws a picture about 500 x 920 on a 1440p screen.) Nothing in the folder
//    is ever changed;
//  - Windows says when something in the folder changes: once it has been quiet
//    for a moment and the phone is away, the folder is read again, so a new
//    picture is there the next time the phone comes out.
//
// The pictures go to VISE (picture_rgba), one at a tick, which makes each a
// texture of the game's (4 bytes a pixel) and keeps no copy; ours is let go.
// VISE has one table of pictures for every mod (16 in VISE 0.9.1, 64 from
// 0.9.5): the first time, the pictures wait for the phone to come out, after
// the other mods made theirs at the start, and kOthersRoom places stay free,
// with those FramedVI's own wallpapers may still need.
//
// The album, for GTA VI Xbox 1.0.2.1 (the build and every piece of code read,
// called or hooked is checked; on any other there is no album). How the
// Gallery app keeps its albums was read with OpenRAGE
// (https://github.com/ragetools/openrage). While the phone's Gallery builds
// its list of albums, one more is added to the app's own list; the game's
// script then makes its row, its grid and its full view as it does for the
// albums the game comes with. Nothing of it is saved: the Gallery makes a new
// list each time it opens, and the album goes when it closes.
//
// Finding the Gallery app:
//  - FramedVI finds UiGallery, the Gallery's UI object. A script object's
//    first word (its top byte masked) is its type record; a record holds the
//    type's 64-bit hash at +0x10, its index at +0x1C, its flags at +0x6C and
//    its script program at +0x50, and a program lists its type records at
//    +0x30 (0x88 bytes each);
//  - the phone's root object is found by a search of the two script heaps, the
//    way VISE's story flow finds its controller (VISE core/src/story_flow.cpp,
//    after ViceHook's research; MIT): once, then checked before each use;
//  - root+0x18 is the open app's launcher: +0x148 the app, +0x154 its id
//    (0x1A7E17BC: the Gallery). The Gallery app: +0x68 UiGallery, +0x88 its
//    albums. Offsets are from the object's start. Lists: +0x08 the array,
//    +0x10 the count, +0x14 a change counter. Arrays: +0x08 length (the slots
//    the collector reads), +0x0C room, +0x10 stride, +0x20 the element type,
//    elements from +0x28.
//
// Adding the album:
//  - for each album in the app's list the Gallery makes a row and tells the UI
//    through the native _EVENTS_UI_NOTIFY_ARRAY_APPENDED (handler 0x44CC7C0,
//    given the list field's address), reading the album count again on each
//    pass. That handler is hooked through VISE (ABI 1.6, "hooks"): right after
//    the game's own has run for UiGallery's rows (+0x38), and while our album
//    is not in the app's list, it is made and put at the list's end, and the
//    loop comes to it;
//  - an album (0x38 bytes): +0x08 its index, +0x10 camera photo ids (none
//    here), +0x18 its pictures' keys, +0x20 its label, +0x24 and +0x28 a
//    texture and dictionary for the cover (none here), +0x30 the cover's key;
//  - its objects are made with the game's own allocator, inside the script's
//    own call, as VISE's phone does (VISE core/src/game_ui.cpp, MIT). The game
//    runs scripts on more than one thread, so what the tick and the hook share
//    is atomic, or set before the hook may write, and neither waits for the
//    other. An allocation can move objects, so every address is read again
//    after each one, and each new object is put at once where the collector
//    sees it. Only then does the list's count go up.

#include "imported_photos.hpp"

#include "game_memory.hpp"
#include "picture_file.hpp"

#include <knownfolders.h>
#include <shlobj.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <iterator>
#include <memory>
#include <new>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace imported {

namespace {

using game::plausible;
using game::rd;
using game::rv;
using game::wr;
using picture_file::ComPtr;

// ------------------------------------------------------------ the game ----

constexpr uint64_t kLock = 0x4B40;                     // the UI lock, its unlock and its object
constexpr uint64_t kUnlock = 0x4D9DAB0;
constexpr uint64_t kLockObject = 0xAAD44E0;
constexpr uint64_t kNewObject = 0x7CD470;              // the script heap's allocator: new(out, type)
constexpr uint64_t kHeapTest = kNewObject + 0x40;      // its young/old heap test
constexpr uint64_t kYoungHeapVar = 0xABCE178;
constexpr uint64_t kOldHeapVar = 0xABCE1E8;
constexpr uint64_t kCardsVar = 0xABCE1F8;              // the old heap's card table (VISE: phone_cards_rva)
constexpr uint64_t kYoungSpan = 0x200000;              // VISE: young objects lie in [young, young + 2 MB),
constexpr uint64_t kOldSpan = 0x1000000;               // and the cards cover 16 MB of old heap, 512 bytes each
constexpr uint64_t kHeaderMask = 0x00FFFFFFFFFFFFFFull;
constexpr uint64_t kAppendHandler = 0x44CC7C0;         // _EVENTS_UI_NOTIFY_ARRAY_APPENDED's handler
constexpr uint64_t kAppendImpl = 0x44D1310;            // what it calls under the UI lock
constexpr uint64_t kNewArray = 0xAEB590;               // new_array(length, room, element type)
constexpr uint64_t kArrayStore = 0x3DFDBB0;            // array_store(array, index, value)
constexpr uint32_t kNotPlainFlags = 0x405C;            // VISE: a type with these is not made in the young heap

// Script types, by the 64-bit hash their records hold.
constexpr uint64_t kTypeUiGallery = 0xA8E28CA86E9222B0ull;
constexpr uint64_t kTypeGalleryApp = 0x6BB14B6D7AE26E1Dull;
constexpr uint64_t kTypePhoneRoot = 0xFAB3AEE18697CDE1ull;
constexpr uint64_t kTypeLauncher = 0xE96EB4E124C369B6ull;
constexpr uint64_t kTypeLauncherList = 0xAAA47F42B5E71A27ull;
constexpr uint64_t kTypeAlbum = 0x8E09A768A1D28B3Full;
constexpr uint64_t kTypeAlbumList = 0x250C7E2A48B1B726ull;
constexpr uint32_t kGalleryAppId = 0x1A7E17BC;

// The allocator's heap test (VISE's story_flow_layout.hpp): -1 is any byte.
constexpr int kHeapTestPattern[] = {
    0x48, 0x8B, 0x05, -1,   -1,   -1,   -1,   0x48, 0x89, 0x1E, 0x48, 0x8D, 0x88, 0xFF, 0xFF,
    0x1F, 0x00, 0x48, 0x39, 0xD8, 0x0F, 0x96, 0xC0, 0x48, 0x39, 0xD9, 0x0F, 0x93, 0xC1, 0x20,
    0xC1, 0x80, 0xF9, 0x01, 0x75, -1,   0x48, 0x2B, 0x35, -1,   -1,   -1,   -1};

// The first bytes of what is called, as VISE checks them (game_ui.cpp,
// phone_symbols), and the hooked handler's first 32, which VISE checks again
// before it hooks.
constexpr uint8_t kNewStart[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8D,
                                 0x5C, 0x24, 0x28, 0x48, 0x89, 0xCE, 0x48, 0x89, 0xD7};
constexpr uint8_t kNewArrayStart[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x85, 0xD2, 0x89,
                                      0xCE, 0x0F, 0x44, 0xD1, 0x4C, 0x89, 0xC1, 0xE8};
constexpr uint8_t kArrayStoreStart[] = {0x4C, 0x8B, 0x49, 0x20, 0x48, 0x89, 0xC8, 0x45, 0x8B,
                                        0x51, 0x6C, 0x41, 0xF6, 0xC2, 0x1C, 0x74, 0x50};
constexpr uint8_t kAppendStart[32] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48,
                                      0x89, 0xCE, 0x78, 0x28, 0x48, 0x8D, 0x3D, 0x0A, 0x7D, 0x60, 0x06,
                                      0x48, 0x89, 0xF9, 0xE8, 0x62, 0x83, 0xB3, 0xFB, 0x48, 0x8B};

// ----------------------------------------------------------- the album ----

constexpr char kAlbumLabel[] = "Imported Photos";
constexpr wchar_t kFolderName[] = L"Imported Photos";   // in the player's Pictures folder
constexpr uint32_t kMostSide = 1024;                    // a picture's longer side at most, in pixels
constexpr uint32_t kOthersRoom = 4;                     // places in VISE's table left to other mods (an app of theirs needs a few)
constexpr uint64_t kMostFileBytes = 512ull << 20;
constexpr uint64_t kMostFilePixels = 300ull * 1000 * 1000;
constexpr uint64_t kTogether = 10 * 10000000ull;        // files that came at most this long after another came together (10 s)
constexpr double kQuiet = 1.5;                          // the folder unchanged this long (s) before it is read again
constexpr uint32_t kMostScans = 40;                     // searches of the script heaps in a run at most
constexpr uint32_t kTypesTries = 8;                     // looks for the script types before giving up

// One picture read, for VISE.
struct Decoded {
    File file;
    uint32_t w = 0, h = 0;
    std::vector<uint8_t> rgba;       // tight RGBA8
};

// One reading of the folder. Its thread fills it, then sets `done`; the tick
// reads it only after `done`, and nothing writes it after.
struct Reader {
    std::wstring folder;
    bool own = false;                // make the folder when it is not there
    bool watch = false;              // ask Windows to say when it changes
    uint64_t known = 0;              // the folder's mark at the last reading (0: none): the same, nothing is read
    std::atomic<bool> cancel{false};
    std::atomic<bool> done{false};
    bool made = false;               // the folder was made now
    bool same = false;               // nothing in it changed since
    uint64_t mark = 0;
    std::string error;
    std::vector<Decoded> pictures;   // in the album's order
    std::vector<std::string> skipped;   // "name (why)"
    uint32_t files = 0;              // picture files in it
    uint32_t others = 0;             // other files
    double ms = 0.0;
    HANDLE changes = nullptr;        // Windows' word of changes, asked for before the folder was listed

    Reader() = default;
    Reader(const Reader&) = delete;
    Reader& operator=(const Reader&) = delete;
    ~Reader()
    {
        if (changes)
            FindCloseChangeNotification(changes);
    }
};

// The script types used: found once, before the hook may write.
struct Types {
    uint64_t ui = 0, app = 0, root = 0, launcher = 0, launchers = 0, album = 0, album_list = 0;
    bool all() const { return ui && app && root && launcher && launchers && album && album_list; }
};

// What the hook adds: made whole by the tick, never changed after.
struct Shown {
    std::vector<uint64_t> keys;
    uint32_t label = 0;
};

// A picture of ours that VISE has.
struct Held {
    uint64_t key = 0;
    File file;
};

struct Album {
    const vise_host_api_v1* host = nullptr;
    LogFn log = nullptr;
    uint64_t base = 0;

    // The tick's own.
    double clock = 0.0;
    double next_check = 0.0;
    bool on = false;
    std::wstring folder;
    bool own = false;
    std::string off;                 // why there can be no album in this run (empty: there can)
    vise_gameui_api_v1 api{};        // VISE's calls, as the last tick had them
    bool phone_out = false;
    bool read_wanted = false;        // on, and the folder not read since
    std::shared_ptr<Reader> reader;  // a reading under way
    HANDLE changes = nullptr;        // Windows' word of changes in the folder
    double changed_at = -1.0;        // `clock` when it last said so, not read again since (-1: none)
    uint64_t mark = 0;               // the folder's, at the last reading
    std::vector<Decoded> next;       // read, not VISE's yet
    bool have_next = false;
    std::string said;                // what the log said of the last reading without pictures
    std::size_t handed = 0;          // of `next`, offered to VISE so far
    bool handing = false;
    bool handed_once = false;        // in this run
    bool full = false;               // VISE's table took no more
    uint32_t refused = 0;
    uint32_t tries = 0;
    double next_try = 0.0;
    double hand_t0 = 0.0;            // when the hand-over began (now_ms)
    std::vector<Held> fresh;         // the hand-over's, so far
    std::vector<Held> held;          // the album's pictures, in its order
    std::vector<uint64_t> freeing;   // pictures to give back, until VISE takes them
    uint32_t returning = 0;          // the album's among them (the log counts them)
    double next_free = 0.0;
    uint32_t label = 0;              // VISE's text key of kAlbumLabel
    uint32_t types_tries = 0;
    double next_scan = 0.0;

    // The hook's too, on whichever thread runs the Gallery's script.
    bool hooked = false;
    vise_handle_t hook{};
    Types types;                     // set before `armed`, not changed after
    std::shared_ptr<const Shown> shown;   // by atomic_load and atomic_store
    std::atomic<uint64_t> root{0};   // the phone's root object, while it checks out
    std::atomic<uint32_t> scans{0};
    std::atomic<bool> armed{false};  // the album may be added: the phone is out and the pictures are in
    std::atomic<bool> writing{false};
    std::atomic<const char*> fault{nullptr};   // a call into the game faulted
    std::atomic<uint32_t> note_kind{0};        // the last note (one is logged again only after another)
    std::atomic<uint32_t> added{0};  // times in this run
};

std::atomic<Album*> g_album{nullptr};

using HandlerFn = void(__fastcall*)(void*);
HandlerFn g_append_original = nullptr;   // the handler as it was (VISE writes it before it hooks)

void say(const Album& a, vise_log_level_t level, const std::string& text)
{
    if (a.log)
        a.log(level, "Imported Photos: " + text);
}

// ------------------------------------------------------------- helpers ----

double now_ms()
{
    static const double per_ms = [] {
        LARGE_INTEGER freq{};
        QueryPerformanceFrequency(&freq);
        return static_cast<double>(freq.QuadPart) / 1000.0;
    }();
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / per_ms;
}

std::string text_ms(double ms)
{
    char text[32];
    std::snprintf(text, sizeof text, ms < 10.0 ? "%.2f ms" : "%.0f ms", ms);
    return text;
}

const char* status_text(vise_status_t status)
{
    switch (status) {
    case VISE_OK: return "ok";
    case VISE_ERR_INVALID_ARG: return "invalid argument";
    case VISE_ERR_NOT_SUPPORTED: return "not supported";
    case VISE_ERR_UNAVAILABLE: return "unavailable";
    case VISE_ERR_OUT_OF_MEMORY: return "out of memory";
    case VISE_ERR_ALREADY_REGISTERED: return "another plugin has it";
    case VISE_ERR_NOT_FOUND: return "not found";
    case VISE_ERR_INTERNAL: return "internal error";
    default: return "error";
    }
}

std::string utf8(const std::wstring& text)
{
    if (text.empty())
        return {};
    const int length = static_cast<int>(text.size());
    const int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), length, nullptr, 0, nullptr, nullptr);
    std::string out(n > 0 ? static_cast<std::size_t>(n) : 0, '\0');
    if (n > 0)
        WideCharToMultiByte(CP_UTF8, 0, text.data(), length, out.data(), n, nullptr, nullptr);
    return out;
}

uint64_t ticks(const FILETIME& t)
{
    return (static_cast<uint64_t>(t.dwHighDateTime) << 32) | t.dwLowDateTime;
}

// ------------------------------------------------- calls into the game ----
// Each guarded: a fault answers false.

bool call_new(uint64_t base, uint64_t type, uint64_t& object)
{
    using Fn = void(__fastcall*)(void**, void*);
    const auto fn = reinterpret_cast<Fn>(static_cast<uintptr_t>(base + kNewObject));
    void* out = nullptr;
    __try {
        fn(&out, reinterpret_cast<void*>(static_cast<uintptr_t>(type)));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    object = reinterpret_cast<uint64_t>(out);
    return true;
}

bool call_new_array(uint64_t base, uint32_t length, uint32_t room, uint64_t element, uint64_t& array)
{
    using Fn = void*(__fastcall*)(uint32_t, uint32_t, void*);
    const auto fn = reinterpret_cast<Fn>(static_cast<uintptr_t>(base + kNewArray));
    __try {
        array = reinterpret_cast<uint64_t>(fn(length, room, reinterpret_cast<void*>(static_cast<uintptr_t>(element))));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool call_array_store(uint64_t base, uint64_t array, uint32_t index, uint64_t value)
{
    using Fn = void(__fastcall*)(void*, uint32_t, void*);
    const auto fn = reinterpret_cast<Fn>(static_cast<uintptr_t>(base + kArrayStore));
    __try {
        fn(reinterpret_cast<void*>(static_cast<uintptr_t>(array)), index,
           reinterpret_cast<void*>(static_cast<uintptr_t>(value)));
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// ------------------------------------------------------- the game's code ----

uint64_t rip_target(uint64_t at, unsigned operand)
{
    int32_t rel = 0;
    if (!rd(at + operand, rel))
        return 0;
    return at + operand + 4 + static_cast<int64_t>(rel);
}

bool starts_with(uint64_t at, const uint8_t* bytes, std::size_t n)
{
    uint8_t have[32] = {};
    return n <= sizeof have && rd(at, have, n) && std::memcmp(have, bytes, n) == 0;
}

// Empty: the code used here is what this plugin knows.
std::string check_code(uint64_t base)
{
    if (!starts_with(base + kNewObject, kNewStart, sizeof kNewStart))
        return "the script heap's allocator is not the code this plugin knows";
    uint8_t test[std::size(kHeapTestPattern)] = {};
    if (!rd(base + kHeapTest, test, sizeof test))
        return "the script heap's test can't be read";
    for (std::size_t i = 0; i < sizeof test; ++i) {
        if (kHeapTestPattern[i] >= 0 && test[i] != kHeapTestPattern[i])
            return "the script heap's test is not the code this plugin knows";
    }
    if (rip_target(base + kHeapTest, 3) != base + kYoungHeapVar || rip_target(base + kHeapTest, 39) != base + kOldHeapVar)
        return "the script heaps are not where this plugin expects them";
    if (!starts_with(base + kNewArray, kNewArrayStart, sizeof kNewArrayStart))
        return "the script heap's array allocator is not the code this plugin knows";
    if (!starts_with(base + kArrayStore, kArrayStoreStart, sizeof kArrayStoreStart))
        return "the script heap's array store is not the code this plugin knows";
    // The handler: its lock and unlock, and its call of kAppendImpl with the field.
    const uint64_t h = base + kAppendHandler;
    static const uint8_t kCallImpl[] = {0x48, 0x8B, 0x06, 0x48, 0x8B, 0x08, 0xE8};   // mov rax,[rsi]; mov rcx,[rax]; call
    if (!starts_with(h, kAppendStart, sizeof kAppendStart) || !starts_with(h + 0x1E, kCallImpl, sizeof kCallImpl) ||
        rv<uint8_t>(h + 0x32) != 0xE9 || rip_target(h + 0x0F, 3) != base + kLockObject ||
        rip_target(h + 0x19, 1) != base + kLock || rip_target(h + 0x24, 1) != base + kAppendImpl ||
        rip_target(h + 0x32, 1) != base + kUnlock)
        return "the game's \"array appended\" handler is not the code this plugin knows";
    const uint64_t cards = rv<uint64_t>(base + kCardsVar);
    if (cards != 0 && !plausible(cards))
        return "the old heap's card table is not where this plugin expects it";
    return {};
}

// ------------------------------------------------------ the Gallery app ----

// A script object's type record (0: it can't be read).
uint64_t type_of(uint64_t object)
{
    uint64_t header = 0;
    return rd(object, header) ? (header & kHeaderMask) : 0;
}

uint64_t type_hash(uint64_t record)
{
    return record ? rv<uint64_t>(record + 0x10) : 0;
}

// The records of the types used here, from UiGallery's program.
Types find_types(uint64_t ui)
{
    Types t;
    const uint64_t record = type_of(ui);
    if (type_hash(record) != kTypeUiGallery)
        return t;
    t.ui = record;
    const uint64_t program = rv<uint64_t>(record + 0x50);
    const uint64_t records = rv<uint64_t>(program + 0x30);
    for (uint32_t i = 0; i < 400000 && !t.all(); ++i) {
        const uint64_t rec = records + 0x88ull * i;
        uint32_t index = 0;
        uint64_t its_program = 0, hash = 0;
        if (!rd(rec + 0x1C, index) || index != i || !rd(rec + 0x50, its_program) || its_program != program ||
            !rd(rec + 0x10, hash))
            break;
        if (hash == kTypeGalleryApp)
            t.app = rec;
        else if (hash == kTypePhoneRoot)
            t.root = rec;
        else if (hash == kTypeLauncher)
            t.launcher = rec;
        else if (hash == kTypeLauncherList)
            t.launchers = rec;
        else if (hash == kTypeAlbum)
            t.album = rec;
        else if (hash == kTypeAlbumList)
            t.album_list = rec;
    }
    return t;
}

// The phone's root object checks out: its type, its launcher list and its
// launcher (none, or one of the launcher type).
bool valid_root(const Types& t, uint64_t root)
{
    if (!root || type_of(root) != t.root)
        return false;
    const uint64_t list = rv<uint64_t>(root + 0x1C0);
    if (!list || type_of(list) != t.launchers)
        return false;
    const uint64_t launcher = rv<uint64_t>(root + 0x18);
    return !launcher || type_of(launcher) == t.launcher;
}

struct Hits {
    uint64_t at[8] = {};
    uint32_t count = 0;
};

// One committed run of a heap: every 8-byte word whose low 56 bits are the
// phone root's type record (VISE's story flow reads its heap the same way).
void scan_run(uint64_t at, uint64_t limit, uint64_t type, Hits& hits)
{
    __try {
        for (uint64_t p = at; p + 8 <= limit; p += 8) {
            const uint64_t word = *reinterpret_cast<const uint64_t*>(static_cast<uintptr_t>(p)) & kHeaderMask;
            if (word == type) {
                if (hits.count < 8)
                    hits.at[hits.count] = p;
                ++hits.count;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

// Searches the allocation holding `start`, unless it is `skip`; gives back
// the allocation (0: none).
uint64_t scan_heap(uint64_t start, uint64_t skip, uint64_t& budget, uint64_t type, Hits& hits)
{
    MEMORY_BASIC_INFORMATION first{};
    if (!plausible(start) ||
        !VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(start)), &first, sizeof first) ||
        !first.AllocationBase)
        return 0;
    const auto allocation = reinterpret_cast<uint64_t>(first.AllocationBase);
    if (allocation == skip)
        return allocation;
    for (uint64_t at = allocation; budget != 0;) {
        MEMORY_BASIC_INFORMATION region{};
        if (!VirtualQuery(reinterpret_cast<const void*>(static_cast<uintptr_t>(at)), &region, sizeof region) ||
            region.AllocationBase != first.AllocationBase)
            break;
        const auto end = reinterpret_cast<uint64_t>(region.BaseAddress) + region.RegionSize;
        if (region.State == MEM_COMMIT && !(region.Protect & PAGE_GUARD) &&
            (region.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE))) {
            const uint64_t size = std::min(end - at, budget);
            budget -= size;
            scan_run(at, at + size, type, hits);
        }
        at = end;
    }
    return allocation;
}

// Looks for the phone's root object (from the tick, or the hook when the tick
// has none yet).
void find_root(Album& a)
{
    const uint32_t scan = ++a.scans;
    Hits hits;
    uint64_t budget = 1ull << 30;
    const double t0 = now_ms();
    const uint64_t old_heap = scan_heap(rv<uint64_t>(a.base + kOldHeapVar), 0, budget, a.types.root, hits);
    scan_heap(rv<uint64_t>(a.base + kYoungHeapVar), old_heap, budget, a.types.root, hits);
    uint64_t root = 0;
    uint32_t good = 0;
    for (uint32_t i = 0; i < hits.count && i < 8; ++i) {
        if (valid_root(a.types, hits.at[i])) {
            root = hits.at[i];
            ++good;
        }
    }
    a.root.store(root, std::memory_order_release);
    say(a, good > 1 ? VISE_LOG_WARN : VISE_LOG_DEBUG,
        "the phone's root object " + (root ? "found" : std::string("not found")) + " (search " + std::to_string(scan) +
            ", " + text_ms(now_ms() - t0) + (good > 1 ? "; more than one checks out, the last one taken" : "") + ")");
}

// The open Gallery app (0: another app, none, or the root is gone).
uint64_t gallery_app(const Album& a)
{
    const Types& t = a.types;
    const uint64_t root = a.root.load(std::memory_order_acquire);
    if (!valid_root(t, root))
        return 0;
    const uint64_t launcher = rv<uint64_t>(root + 0x18);
    if (!launcher || rv<uint32_t>(launcher + 0x154) != kGalleryAppId)
        return 0;
    const uint64_t app = rv<uint64_t>(launcher + 0x148);
    return app && type_of(app) == t.app ? app : 0;
}

// ------------------------------------------------------ adding the album ----

// The hook's notes: each kind (a fixed word) logged once, until another kind
// comes or the phone goes away. No string is shared with the tick, which may
// run on another thread at the same time.
void note(Album& a, const char* kind, const std::string& text)
{
    uint32_t id = 2166136261u;
    for (const char* c = kind; *c; ++c)
        id = (id ^ static_cast<uint8_t>(*c)) * 16777619u;
    if ((id | 1u) != a.note_kind.exchange(id | 1u, std::memory_order_acq_rel))
        say(a, VISE_LOG_WARN, "the album was not added: " + text);
}

// A call into the game faulted: no album in the rest of the run (the tick
// says so at its next look).
void faulted(Album& a, const char* why)
{
    a.armed.store(false, std::memory_order_release);
    const char* expected = nullptr;
    a.fault.compare_exchange_strong(expected, why, std::memory_order_acq_rel);
}

// The app's album list, checked: its type, an array of albums with 8-byte
// slots, and a count within the slots the collector reads.
struct Albums {
    uint64_t list = 0, array = 0;
    int32_t count = 0, changes = 0;
    uint32_t length = 0, room = 0;
};

bool read_albums(const Types& t, uint64_t app, Albums& a)
{
    a = Albums{};
    uint32_t stride = 0;
    uint64_t element = 0;
    return rd(app + 0x88, a.list) && a.list && type_of(a.list) == t.album_list && rd(a.list + 0x08, a.array) &&
           a.array && rd(a.list + 0x10, a.count) && rd(a.list + 0x14, a.changes) && rd(a.array + 0x08, a.length) &&
           rd(a.array + 0x0C, a.room) && rd(a.array + 0x10, stride) && stride == 8 && rd(a.array + 0x20, element) &&
           (element & kHeaderMask) == t.album && a.count >= 0 && static_cast<uint32_t>(a.count) <= a.length &&
           a.length <= a.room && a.room <= 4096;
}

uint64_t album_at(const Albums& a, int32_t i)
{
    return rv<uint64_t>(a.array + 0x28 + 8ull * static_cast<uint32_t>(i));
}

// A reference stored in an object's field, with the card mark VISE makes
// (store_phone_reference) when an old-heap field now points at a young object.
bool store_ref(uint64_t base, uint64_t field, uint64_t value)
{
    uint64_t young = 0, old = 0, cards = 0;
    if (!rd(base + kYoungHeapVar, young) || !rd(base + kOldHeapVar, old) || !rd(base + kCardsVar, cards) || !young ||
        !old || !cards || !wr(field, value))
        return false;
    if (value >= young && value - young < kYoungSpan && field >= old && field - old < kOldSpan)
        return wr<uint8_t>(cards + ((field - old) >> 9), 1);
    return true;
}

// The app and its album list read again after an allocation: the same app,
// the same count, our album parked at `index` (when `album` is given).
bool read_again(const Album& p, uint32_t label, int32_t index, Albums& a, uint64_t* album)
{
    const uint64_t app = gallery_app(p);
    if (!app || !read_albums(p.types, app, a) || a.count != index)
        return false;
    if (!album)
        return true;
    *album = album_at(a, index);
    return *album && type_of(*album) == p.types.album && rv<uint32_t>(*album + 0x20) == label;
}

// Adds the album at the end of the Gallery app's album list, unless it is
// there. Runs inside the script's own call, on whichever thread runs the
// Gallery's script.
void add_album(Album& p, uint64_t ui)
{
    const std::shared_ptr<const Shown> shown = std::atomic_load(&p.shown);
    if (!shown || shown->keys.empty())
        return;
    const Types& t = p.types;
    const uint32_t label = shown->label;
    uint64_t app = gallery_app(p);
    if (!app || rv<uint64_t>(app + 0x68) != ui) {
        if (p.scans.load(std::memory_order_relaxed) < kMostScans)
            find_root(p);
        app = gallery_app(p);
    }
    if (!app || rv<uint64_t>(app + 0x68) != ui)
        return note(p, "no app", "the Gallery app was not found");
    Albums a;
    if (!read_albums(t, app, a))
        return note(p, "list", "the Gallery's album list is not as expected");
    for (int32_t i = 0; i < a.count; ++i) {
        if (rv<uint32_t>(album_at(a, i) + 0x20) == label)
            return;   // it is there: the loop is on its way to it, or past it
    }
    // Its pictures' list and array: of the types a built-in album's have.
    uint64_t list_type = 0, key_type = 0;
    for (int32_t i = 0; i < a.count && !key_type; ++i) {
        const uint64_t keys = rv<uint64_t>(album_at(a, i) + 0x18);
        const uint64_t array = keys ? rv<uint64_t>(keys + 0x08) : 0;
        if (array && rv<uint32_t>(array + 0x10) == 8 && type_of(keys)) {
            list_type = type_of(keys);
            key_type = rv<uint64_t>(array + 0x20) & kHeaderMask;
        }
    }
    if (!key_type)
        return note(p, "no model", "none of the game's albums has a picture list to copy");
    if ((rv<uint32_t>(t.album + 0x6C) & kNotPlainFlags) || (rv<uint32_t>(list_type + 0x6C) & kNotPlainFlags))
        return note(p, "flags", "the game makes its albums or their lists in another way than expected");
    const int32_t index = a.count;
    if (static_cast<uint32_t>(index) >= a.room)
        return note(p, "full", "the Gallery's album list is full (" + std::to_string(a.count) + ")");
    const uint32_t pictures = static_cast<uint32_t>(shown->keys.size());
    const double t0 = now_ms();

    // 1. The album, parked in the list's array past its count.
    uint64_t album = 0;
    if (!call_new(p.base, t.album, album) || !album) {
        faulted(p, "the game's allocator faulted");
        return note(p, "new album", "the game's allocator gave no album");
    }
    if (!read_again(p, label, index, a, nullptr) || static_cast<uint32_t>(index) >= a.room)
        return note(p, "after album", "the Gallery's album list changed while it was made");
    if (!wr<int32_t>(album + 0x08, index) || !wr<uint64_t>(album + 0x10, 0) || !wr<uint64_t>(album + 0x18, 0) ||
        !wr<uint32_t>(album + 0x20, label) || !wr<uint32_t>(album + 0x24, 0) || !wr<uint64_t>(album + 0x28, 0) ||
        !wr<uint64_t>(album + 0x30, shown->keys[0]))
        return note(p, "fields", "its fields could not be written");
    if (!call_array_store(p.base, a.array, static_cast<uint32_t>(index), album)) {
        faulted(p, "the game's array store faulted");
        return note(p, "park", "the game's array store faulted");
    }
    if (a.length < static_cast<uint32_t>(index) + 1 && !wr<uint32_t>(a.array + 0x08, static_cast<uint32_t>(index) + 1))
        return note(p, "length", "the album array's length could not be written");

    // 2. Its pictures' list, in the album.
    uint64_t list = 0;
    if (!call_new(p.base, list_type, list) || !list) {
        faulted(p, "the game's allocator faulted");
        return note(p, "new list", "the game's allocator gave no picture list");
    }
    if (!read_again(p, label, index, a, &album))
        return note(p, "after list", "the album or the list it is in changed while its picture list was made");
    if (!wr<uint64_t>(list + 0x08, 0) || !wr<int32_t>(list + 0x10, 0) || !wr<int32_t>(list + 0x14, 0) ||
        !store_ref(p.base, album + 0x18, list))
        return note(p, "store list", "its picture list could not be put in it");

    // 3. The list's array of keys.
    uint64_t array = 0;
    if (!call_new_array(p.base, pictures, pictures, key_type, array) || !array) {
        faulted(p, "the game's array allocator faulted");
        return note(p, "new array", "the game's allocator gave no picture array");
    }
    if (!read_again(p, label, index, a, &album))
        return note(p, "after array", "the album or the list it is in changed while its picture array was made");
    list = rv<uint64_t>(album + 0x18);
    if (!list || type_of(list) != list_type || rv<uint32_t>(array + 0x08) != pictures ||
        rv<uint32_t>(array + 0x0C) < pictures || rv<uint32_t>(array + 0x10) != 8 ||
        (rv<uint64_t>(array + 0x20) & kHeaderMask) != key_type)
        return note(p, "array", "its picture array is not as expected");
    for (uint32_t i = 0; i < pictures; ++i) {
        if (!wr<uint64_t>(array + 0x28 + 8ull * i, shown->keys[i]))
            return note(p, "keys", "its pictures' keys could not be written");
    }
    if (!store_ref(p.base, list + 0x08, array) || !wr<int32_t>(list + 0x10, static_cast<int32_t>(pictures)))
        return note(p, "store array", "its picture array could not be put in its list");

    // 4. The count: the album is in the list.
    if (!read_again(p, label, index, a, &album) || !wr<int32_t>(a.list + 0x10, index + 1) ||
        !wr<int32_t>(a.list + 0x14, a.changes + 1))
        return note(p, "count", "it could not be counted in");
    p.note_kind.store(0, std::memory_order_release);
    say(p, VISE_LOG_INFO, "the album is in the phone's Gallery: " + std::to_string(pictures) + " picture(s), after " +
                              std::to_string(index) + " other album(s) (" + text_ms(now_ms() - t0) + "; time " +
                              std::to_string(p.added.fetch_add(1) + 1) + " in this run)");
}

bool read_cell_field(void* cell, uint64_t& field)
{
    __try {
        const auto args = *static_cast<uint64_t* const*>(cell);
        if (!args)
            return false;
        field = args[0];
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// In place of the game's "array appended" handler: runs it, then, for
// UiGallery's rows while the album may be added, adds it (one at a time).
void __fastcall on_array_appended(void* cell)
{
    uint64_t field = 0;
    const bool have_field = read_cell_field(cell, field);
    g_append_original(cell);
    Album* const a = g_album.load(std::memory_order_acquire);
    if (!have_field || !a || !a->armed.load(std::memory_order_acquire) || field < 0x38 ||
        type_of(field - 0x38) != a->types.ui || a->writing.exchange(true, std::memory_order_acq_rel))
        return;
    try {
        add_album(*a, field - 0x38);
    } catch (...) {
        // Out of memory for a line of the log: nothing of that goes into the game.
    }
    a->writing.store(false, std::memory_order_release);
}

// ---------------------------------------------------- reading the folder ----

struct Entry {
    std::wstring name;
    uint64_t stamp = 0;
    uint64_t bytes = 0;
};

// The later of when a file came into the folder and when it was last written:
// a picture copied in keeps its old write time, one saved there has both now.
uint64_t file_stamp(const FILETIME& created, const FILETIME& written)
{
    return std::max(ticks(created), ticks(written));
}

// One picture file: its first frame, upright, at most kMostSide on its longer
// side, as RGBA8 (what is see-through stays so: the Gallery draws it).
bool decode(IWICImagingFactory* factory, Decoded& d, std::string& why)
{
    const std::wstring& path = d.file.path;
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    HRESULT hr = factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand,
                                                    &decoder);
    if (SUCCEEDED(hr))
        hr = decoder->GetFrame(0, &frame);   // a GIF's first frame
    UINT w = 0, h = 0;
    if (SUCCEEDED(hr))
        hr = frame->GetSize(&w, &h);
    if (FAILED(hr)) {
        why = picture_file::why(hr, path);
        return false;
    }
    if (w == 0 || h == 0 || static_cast<uint64_t>(w) * h > kMostFilePixels) {
        why = "too big (" + std::to_string(w) + " x " + std::to_string(h) + " pixels)";
        return false;
    }
    const uint16_t orientation = picture_file::orientation(frame.Get());
    const bool side = picture_file::on_its_side(orientation);
    d.file.width = side ? h : w;
    d.file.height = side ? w : h;

    // 32-bit colour first (a GIF's or a PNG's palette can't be scaled), and
    // again after the scaler, which may give its pixels in another order.
    ComPtr<IWICBitmapSource> source;
    bool swapped = false;
    hr = picture_file::as_32bit(factory, frame.Get(), false, source, swapped);
    const double scale = std::min(1.0, static_cast<double>(kMostSide) / std::max(w, h));
    const auto scaled = [scale](UINT n) { return std::max<UINT>(1, static_cast<UINT>(std::lround(n * scale))); };
    const UINT out_w = scaled(w), out_h = scaled(h);
    if (SUCCEEDED(hr) && (out_w != w || out_h != h)) {
        ComPtr<IWICBitmapScaler> scaler;
        hr = factory->CreateBitmapScaler(&scaler);
        if (SUCCEEDED(hr))
            hr = scaler->Initialize(source.Get(), out_w, out_h, WICBitmapInterpolationModeFant);
        if (SUCCEEDED(hr))
            hr = picture_file::as_32bit(factory, scaler.Get(), false, source, swapped);
    }
    if (SUCCEEDED(hr)) {
        try {
            d.rgba.resize(static_cast<std::size_t>(out_w) * out_h * 4);
        } catch (const std::bad_alloc&) {
            hr = E_OUTOFMEMORY;
        }
    }
    if (SUCCEEDED(hr))
        hr = source->CopyPixels(nullptr, out_w * 4, static_cast<UINT>(d.rgba.size()), d.rgba.data());
    if (FAILED(hr)) {
        std::vector<uint8_t>().swap(d.rgba);
        why = picture_file::why(hr, path);
        return false;
    }
    if (swapped)
        picture_file::swap_red_blue(d.rgba);
    d.w = side ? out_h : out_w;
    d.h = side ? out_w : out_h;
    picture_file::turn_upright(d.rgba, d.w, d.h, orientation);
    return true;
}

// What the folder holds, as one number: its picture files' names, times and
// sizes (never 0).
uint64_t folder_mark(const std::vector<Entry>& entries)
{
    uint64_t h = 1469598103934665603ull;
    const auto add = [&h](const void* data, std::size_t n) {
        for (std::size_t i = 0; i < n; ++i)
            h = (h ^ static_cast<const uint8_t*>(data)[i]) * 1099511628211ull;
    };
    for (const Entry& e : entries) {
        add(e.name.c_str(), (e.name.size() + 1) * sizeof(wchar_t));
        add(&e.stamp, sizeof e.stamp);
        add(&e.bytes, sizeof e.bytes);
    }
    return h | 1u;
}

// Newest first; those that came together (copied in at once, one after the
// other) by name, as Explorer sorts them.
void sort_entries(std::vector<Entry>& entries)
{
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) { return a.stamp > b.stamp; });
    for (auto first = entries.begin(); first != entries.end();) {
        auto last = first + 1;
        while (last != entries.end() && (last - 1)->stamp - last->stamp <= kTogether)
            ++last;
        std::sort(first, last, [](const Entry& a, const Entry& b) {
            return StrCmpLogicalW(a.name.c_str(), b.name.c_str()) < 0;
        });
        first = last;
    }
}

// Lists the folder's picture files, in the album's order.
std::vector<Entry> list_folder(Reader& r)
{
    std::vector<Entry> entries;
    WIN32_FIND_DATAW found{};
    const HANDLE find = FindFirstFileExW((r.folder + L"\\*").c_str(), FindExInfoBasic, &found, FindExSearchNameMatch,
                                         nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (find == INVALID_HANDLE_VALUE) {
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_NOT_FOUND)
            r.error = "the folder could not be read (error " + std::to_string(error) + ")";
        return entries;
    }
    do {
        if (found.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))
            continue;
        if (!picture_name(found.cFileName)) {
            ++r.others;
            continue;
        }
        entries.push_back({found.cFileName, file_stamp(found.ftCreationTime, found.ftLastWriteTime),
                           (static_cast<uint64_t>(found.nFileSizeHigh) << 32) | found.nFileSizeLow});
    } while (FindNextFileW(find, &found));
    FindClose(find);
    sort_entries(entries);
    return entries;
}

void read_pictures(Reader& r, const std::vector<Entry>& entries)
{
    ComPtr<IWICImagingFactory> factory;
    const HRESULT hr = CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
    if (FAILED(hr) || !factory) {
        r.error = "Windows' picture decoders can't be used, " + picture_file::why(hr, {});
        return;
    }
    for (const Entry& e : entries) {
        if (r.cancel.load(std::memory_order_relaxed) || r.pictures.size() >= kMostPictures)
            return;
        std::string why;
        if (e.bytes > kMostFileBytes) {
            why = "bigger than 512 MB";
        } else {
            Decoded d;
            d.file.name = e.name;
            d.file.path = r.folder + L"\\" + e.name;
            d.file.stamp = e.stamp;
            if (decode(factory.Get(), d, why)) {
                r.pictures.push_back(std::move(d));
                continue;
            }
        }
        r.skipped.push_back(utf8(e.name) + " (" + why + ")");
    }
}

// The reading's thread. It touches nothing but the Reader.
void read_folder(std::shared_ptr<Reader> r)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    const double t0 = now_ms();
    const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    try {
        DWORD attributes = GetFileAttributesW(r->folder.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES && r->own && CreateDirectoryW(r->folder.c_str(), nullptr)) {
            r->made = true;
            attributes = GetFileAttributesW(r->folder.c_str());
        }
        if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
            r->error = "the folder is not there";
        } else {
            // Asked for before the folder is listed, so no change is missed.
            if (r->watch) {
                const HANDLE changes = FindFirstChangeNotificationW(
                    r->folder.c_str(), FALSE,
                    FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_SIZE | FILE_NOTIFY_CHANGE_LAST_WRITE);
                r->changes = changes == INVALID_HANDLE_VALUE ? nullptr : changes;
            }
            const std::vector<Entry> entries = list_folder(*r);
            r->files = static_cast<uint32_t>(entries.size());
            r->mark = folder_mark(entries);
            r->same = r->known != 0 && r->mark == r->known;
            if (!r->same && !entries.empty())
                read_pictures(*r, entries);
        }
    } catch (const std::bad_alloc&) {
        r->error = "out of memory";
    }
    if (SUCCEEDED(com))
        CoUninitialize();
    r->ms = now_ms() - t0;
    r->done.store(true, std::memory_order_release);
}

void start_reader(Album& a)
{
    a.read_wanted = false;
    auto r = std::make_shared<Reader>();
    r->folder = a.folder;
    r->own = a.own;
    r->watch = a.changes == nullptr;
    r->known = a.mark;
    a.changed_at = -1.0;
    if (a.folder.empty()) {
        r->error = "Windows did not say where the Pictures folder is";
        r->done.store(true, std::memory_order_release);
    } else {
        try {
            std::thread(read_folder, r).detach();
        } catch (...) {
            r->error = "no thread could be started to read it";
            r->done.store(true, std::memory_order_release);
        }
    }
    a.reader = std::move(r);
}

// What the log says of a reading: the files read are not named, those left
// out are (the first few), with why.
std::string reading_text(const Reader& r)
{
    std::string text = shown_path(r.folder) + (r.made ? " (made now)" : "") + ": ";
    if (r.pictures.empty() && !r.error.empty())
        return text + r.error;
    text += std::to_string(r.pictures.size()) + " picture(s) read in " + text_ms(r.ms);
    const std::size_t left = r.files - std::min<std::size_t>(r.files, r.pictures.size() + r.skipped.size());
    if (left)
        text += ", the newest of " + std::to_string(r.files) + " (the album holds " + std::to_string(kMostPictures) + ")";
    if (!r.error.empty())
        text += "; " + r.error;
    constexpr std::size_t kNamed = 8;
    for (std::size_t i = 0; i < r.skipped.size() && i < kNamed; ++i)
        text += (i ? ", " : "; left out: ") + r.skipped[i];
    if (r.skipped.size() > kNamed)
        text += " and " + std::to_string(r.skipped.size() - kNamed) + " more";
    if (r.others)
        text += "; " + std::to_string(r.others) + " other file(s) there";
    return text;
}

// ------------------------------------------------------- VISE's pictures ----

std::string picture_name_of(std::size_t place)
{
    return "framedvi_photo_" + std::to_string(place + 1);
}

// A picture of the album's that VISE may have back (free_pictures).
void give_back(Album& a, uint64_t key)
{
    if (std::find(a.freeing.begin(), a.freeing.end(), key) != a.freeing.end())
        return;
    a.freeing.push_back(key);
    ++a.returning;
}

// Gives VISE back what waits for it: a picture on the screen is held until the
// phone lets go of it, so again and again.
void free_pictures(Album& a)
{
    if (a.freeing.empty() || a.clock < a.next_free || !a.api.picture_release)
        return;
    a.next_free = a.clock + 0.5;
    a.freeing.erase(std::remove_if(a.freeing.begin(), a.freeing.end(),
                                   [&a](uint64_t key) {
                                       const auto status = a.api.picture_release(a.api.ctx, key);
                                       return status == VISE_OK || status == VISE_ERR_NOT_FOUND ||
                                              status == VISE_ERR_INVALID_ARG;
                                   }),
                    a.freeing.end());
    if (a.freeing.empty() && a.returning) {
        say(a, VISE_LOG_INFO, std::to_string(a.returning) + " picture(s) given back to VISE");
        a.returning = 0;
    }
}

// No album from here on (the hook sees it at once).
void hide(Album& a)
{
    a.armed.store(false, std::memory_order_release);
    std::atomic_store(&a.shown, std::shared_ptr<const Shown>());
}

// Drops a hand-over under way or waiting; what of it VISE has goes back.
void drop_next(Album& a)
{
    for (const Held& h : a.fresh)
        give_back(a, h.key);
    a.fresh.clear();
    a.next.clear();
    a.next.shrink_to_fit();
    a.have_next = false;
    a.handing = false;
}

void free_held(Album& a)
{
    for (const Held& h : a.held)
        give_back(a, h.key);
    a.held.clear();
}

// There can be no album in the rest of this run.
void switch_off(Album& a, const std::string& why)
{
    if (!a.off.empty())
        return;
    a.off = why;
    hide(a);
    if (a.reader) {
        a.reader->cancel.store(true, std::memory_order_relaxed);
        a.reader.reset();
    }
    drop_next(a);
    say(a, VISE_LOG_WARN, "no album in the rest of this run: " + why);
}

// Whether `reserve` more pictures fit in VISE's table: that many tiny ones are
// tried, and let go again. Returns how many did.
uint32_t room_left(Album& a, uint32_t reserve)
{
    static const uint8_t kPixel[4] = {0, 0, 0, 0};
    std::vector<uint64_t> tried;
    uint32_t room = 0;
    for (; room < reserve; ++room) {
        uint64_t key = 0;
        const std::string name = "framedvi_room_" + std::to_string(room + 1);
        const auto status = a.api.picture_rgba(a.api.ctx, name.c_str(), 1, 1, kPixel, sizeof kPixel, &key);
        if (status == VISE_ERR_OUT_OF_MEMORY)
            break;
        // Refused for another reason: no sign of a full table.
        if (status == VISE_OK && key)
            tried.push_back(key);
    }
    for (const uint64_t key : tried) {
        const auto status = a.api.picture_release(a.api.ctx, key);
        if (status != VISE_OK && status != VISE_ERR_NOT_FOUND)
            a.freeing.push_back(key);
    }
    return room;
}

// All that fitted is VISE's: room made for the others, and the album shown
// from now on.
void finish_hand_over(Album& a, uint32_t own_slots)
{
    const uint32_t reserve = kOthersRoom + own_slots;
    const uint32_t room = a.full ? 0 : room_left(a, reserve);
    uint32_t given_back = 0;
    while (room + given_back < reserve && !a.fresh.empty()) {
        give_back(a, a.fresh.back().key);
        a.fresh.pop_back();
        ++given_back;
    }
    // The pictures of the last reading that this one didn't take the place of.
    for (const Held& h : a.held) {
        const bool again = std::any_of(a.fresh.begin(), a.fresh.end(), [&h](const Held& f) { return f.key == h.key; });
        if (!again)
            give_back(a, h.key);
    }
    const std::size_t offered = a.next.size();
    a.held = std::move(a.fresh);
    a.fresh.clear();
    a.next.clear();
    a.next.shrink_to_fit();
    a.have_next = false;
    a.handing = false;
    a.handed_once = true;
    std::string text;
    if (offered > a.held.size())
        text = "; VISE has no room for the other " + std::to_string(offered - a.held.size()) +
               " (every mod's pictures share it" +
               (a.refused ? "; it refused " + std::to_string(a.refused) : std::string()) + ")";
    if (a.held.empty())
        return say(a, VISE_LOG_WARN, "no album: VISE has no room for its pictures (every mod's share it" +
                                         (a.refused ? "; it refused " + std::to_string(a.refused) : std::string()) + ")");
    if (!a.label) {
        const auto status = a.api.text_key(a.api.ctx, kAlbumLabel, &a.label);
        if (status != VISE_OK || !a.label) {
            a.label = 0;
            free_held(a);
            return switch_off(a, std::string("VISE gave no key for the album's name (") + status_text(status) + ")");
        }
    }
    auto shown = std::make_shared<Shown>();
    shown->label = a.label;
    for (const Held& h : a.held)
        shown->keys.push_back(h.key);
    std::atomic_store(&a.shown, std::shared_ptr<const Shown>(std::move(shown)));
    a.next_check = 0.0;   // the album may be added at once
    say(a, VISE_LOG_INFO, std::to_string(a.held.size()) + " picture(s) ready for the phone's Gallery (handed to VISE in " +
                              text_ms(now_ms() - a.hand_t0) + ")" + text);
}

// The next picture to VISE, one at a tick: VISE copies its pixels on the
// script's thread.
void hand_over(Album& a, uint32_t own_slots)
{
    if (a.clock < a.next_try)
        return;
    if (a.handed < a.next.size() && !a.full) {
        Decoded& d = a.next[a.handed];
        const std::string name = picture_name_of(a.fresh.size());
        uint64_t key = 0;
        const auto status =
            a.api.picture_rgba(a.api.ctx, name.c_str(), d.w, d.h, d.rgba.data(), d.rgba.size(), &key);
        if (status == VISE_ERR_UNAVAILABLE || status == VISE_ERR_NOT_SUPPORTED) {
            // VISE's pictures are not ready (the game is loading): in a moment.
            a.next_try = a.clock + 0.5;
            if (++a.tries == 40)
                say(a, VISE_LOG_INFO, std::string("still waiting to hand VISE the pictures (") + status_text(status) + ")");
            return;
        }
        a.tries = 0;
        if (status == VISE_OK && key) {
            a.fresh.push_back({key, std::move(d.file)});
            // One of an earlier album's that waited to go back is in use again.
            const auto waiting = std::find(a.freeing.begin(), a.freeing.end(), key);
            if (waiting != a.freeing.end()) {
                a.freeing.erase(waiting);
                a.returning -= a.returning ? 1 : 0;
            }
        } else if (status == VISE_ERR_OUT_OF_MEMORY || ++a.refused >= 3) {
            // Its table is full, or the game has no memory for more textures.
            a.full = true;
        }
        std::vector<uint8_t>().swap(d.rgba);
        ++a.handed;
        if (a.handed < a.next.size() && !a.full)
            return;
    }
    finish_hand_over(a, own_slots);
}

// ----------------------------------------------------------- the folder ----

// A reading that is over: its pictures wait for VISE.
void take_reading(Album& a)
{
    if (!a.reader || !a.reader->done.load(std::memory_order_acquire))
        return;
    const std::shared_ptr<Reader> r = std::move(a.reader);
    a.reader.reset();
    if (r->changes) {
        a.changes = r->changes;
        r->changes = nullptr;
    }
    if (r->same)
        return;
    a.mark = r->mark;
    drop_next(a);
    const std::string text = reading_text(*r);
    if (r->pictures.empty()) {
        // None (or none any more): no album.
        hide(a);
        free_held(a);
        if (text != a.said)   // a folder that isn't there is looked for again and again
            say(a, r->error.empty() && r->skipped.empty() ? VISE_LOG_INFO : VISE_LOG_WARN,
                "no album: " + text + "; pictures (JPG, PNG, GIF, WebP ...) put in that folder show in the phone's Gallery");
        a.said = text;
        return;
    }
    a.said.clear();
    say(a, VISE_LOG_INFO, text);
    a.next = std::move(r->pictures);
    a.have_next = true;
    a.handed = 0;
    a.full = false;
    a.refused = 0;
    a.tries = 0;
    a.next_try = 0.0;
}

// Reads the folder again once Windows says something in it changed, it has
// been quiet since, and the phone is away. (Without Windows' word, as for a
// folder that wasn't there, it is looked at each time the phone is put away.)
void watch_folder(Album& a, bool put_away)
{
    if (a.changes && WaitForSingleObject(a.changes, 0) == WAIT_OBJECT_0) {
        a.changed_at = a.clock;
        if (!FindNextChangeNotification(a.changes)) {
            FindCloseChangeNotification(a.changes);
            a.changes = nullptr;
        }
    }
    if (a.reader || a.handing || a.phone_out)
        return;
    if ((a.changed_at >= 0.0 && a.clock - a.changed_at >= kQuiet) || (put_away && !a.changes))
        start_reader(a);
}

void stop_watching(Album& a)
{
    if (a.changes)
        FindCloseChangeNotification(a.changes);
    a.changes = nullptr;
    a.changed_at = -1.0;
}

// The game's handler hooked, the first time the album is on.
void hook(Album& a)
{
    if (a.hooked || !a.off.empty())
        return;
    std::string why = a.base ? check_code(a.base) : "the game is not the build this plugin knows";
    const vise_host_api_v1* host = a.host;
    if (why.empty() && (host->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(host->unregister_hook) ||
                        !host->register_hook || !host->unregister_hook))
        why = "this VISE has no hooks for plugins";
    if (why.empty()) {
        vise_hook_desc_v1 desc{};
        desc.size = sizeof desc;
        desc.target_rva = kAppendHandler;
        desc.detour = reinterpret_cast<void*>(&on_array_appended);
        desc.original = reinterpret_cast<void**>(&g_append_original);
        desc.expected = kAppendStart;
        desc.expected_len = sizeof kAppendStart;
        const auto status = host->register_hook(host->ctx, &desc, &a.hook);
        a.hooked = status == VISE_OK && g_append_original;
        if (!a.hooked)
            why = std::string("VISE did not hook the game's \"array appended\" handler (") + status_text(status) + ")";
    }
    a.off = why;
}

} // namespace

// ---------------------------------------------------------- for FramedVI ----

std::string shown_path(const std::wstring& path)
{
    wchar_t profile[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableW(L"USERPROFILE", profile, MAX_PATH);
    if (n > 0 && n < MAX_PATH && path.size() >= n &&
        CompareStringOrdinal(path.c_str(), static_cast<int>(n), profile, static_cast<int>(n), TRUE) == CSTR_EQUAL &&
        (path.size() == n || path[n] == L'\\'))
        return "%USERPROFILE%" + utf8(path.substr(n));
    return utf8(path);
}

bool picture_name(const std::wstring& name)
{
    const std::size_t dot = name.find_last_of(L'.');
    if (dot == std::wstring::npos)
        return false;
    static const wchar_t* const kKnown[] = {L"jpg", L"jpeg", L"jpe",  L"jfif", L"png",  L"bmp",  L"dib", L"gif",
                                            L"tif", L"tiff", L"webp", L"heic", L"heif", L"avif", L"jxr", L"wdp"};
    return std::any_of(std::begin(kKnown), std::end(kKnown), [&name, dot](const wchar_t* known) {
        return _wcsicmp(name.c_str() + dot + 1, known) == 0;
    });
}

std::wstring folder_for(const std::wstring& setting, const std::wstring& mod_folder)
{
    // As Explorer's "Copy as path" gives one: in quotes.
    std::wstring named = setting;
    named.erase(std::remove(named.begin(), named.end(), L'"'), named.end());
    if (!named.empty()) {
        std::wstring folder = named;
        wchar_t text[2048];
        const DWORD n = ExpandEnvironmentStringsW(named.c_str(), text, static_cast<DWORD>(std::size(text)));
        if (n > 0 && n <= std::size(text))
            folder = text;
        if (PathIsRelativeW(folder.c_str()) && !mod_folder.empty())
            folder = mod_folder + L"\\" + folder;
        while (folder.size() > 3 && (folder.back() == L'\\' || folder.back() == L'/'))
            folder.pop_back();
        return folder;
    }
    std::wstring folder;
    PWSTR pictures = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Pictures, KF_FLAG_DEFAULT, nullptr, &pictures)) && pictures)
        folder = std::wstring(pictures) + L"\\" + kFolderName;
    CoTaskMemFree(pictures);
    return folder;
}

std::string start(const vise_host_api_v1* host, uint64_t base, LogFn log, bool on, const std::wstring& folder, bool own)
{
    auto* const a = new (std::nothrow) Album();
    if (!a)
        return "Imported Photos: off (out of memory)";
    a->host = host;
    a->log = log;
    a->base = base;
    a->on = on;
    a->folder = folder;
    a->own = own;
    g_album.store(a, std::memory_order_release);
    if (!on)
        return "Imported Photos: off (imported_photos)";
    hook(*a);
    a->read_wanted = true;   // from the first tick on
    return a->off.empty() ? "Imported Photos: on, pictures from '" + shown_path(folder) + "'"
                          : "Imported Photos: no album (" + a->off + ")";
}

void set(bool on, const std::wstring& folder, bool own)
{
    Album* const p = g_album.load(std::memory_order_acquire);
    if (!p || (p->on == on && p->folder == folder))
        return;
    Album& a = *p;
    a.on = on;
    a.folder = folder;
    a.own = own;
    hide(a);
    if (a.reader) {
        a.reader->cancel.store(true, std::memory_order_relaxed);
        a.reader.reset();
    }
    drop_next(a);
    stop_watching(a);
    a.mark = 0;
    a.said.clear();
    a.read_wanted = on;
    if (on)
        hook(a);
    say(a, a.off.empty() ? VISE_LOG_INFO : VISE_LOG_WARN,
        !on ? std::string("off")
            : a.off.empty() ? "on, pictures from '" + shown_path(folder) + "'" : "no album (" + a.off + ")");
}

void tick(const vise_gameui_api_v1& api, double dt, bool phone_out, uint64_t ui, uint32_t own_slots)
{
    Album* const p = g_album.load(std::memory_order_acquire);
    if (!p)
        return;
    Album& a = *p;
    a.clock += dt;
    a.api = api;
    if (const char* why = a.fault.load(std::memory_order_acquire))
        switch_off(a, why);
    const bool put_away = a.phone_out && !phone_out;
    if (phone_out != a.phone_out)
        a.next_check = 0.0;
    a.phone_out = phone_out;
    if (!phone_out) {
        a.armed.store(false, std::memory_order_release);
        a.note_kind.store(0, std::memory_order_release);
    }
    const bool on = a.on && a.off.empty();
    // Turned off: its pictures go back once no Gallery shows them.
    if (!on && !phone_out)
        free_held(a);
    free_pictures(a);
    if (!on)
        return;
    if (!a.api.picture_rgba || !a.api.picture_release || !a.api.text_key ||
        a.api.size < offsetof(vise_gameui_api_v1, picture_rgba) + sizeof(a.api.picture_rgba))
        return switch_off(a, "this VISE gives plugins no pictures or names");

    // The folder: read from the first tick on, and again when it changes.
    if (a.read_wanted && !a.reader)
        start_reader(a);
    take_reading(a);
    watch_folder(a, put_away);

    // Its pictures to VISE: the first time once the phone is out (see the top
    // of the file); in place of an album's that may be on the screen, once it
    // is away.
    if (a.have_next && !a.handing && (a.held.empty() ? phone_out || a.handed_once : !phone_out)) {
        a.handing = true;
        a.hand_t0 = now_ms();
        hide(a);
    }
    if (a.handing) {
        hand_over(a, own_slots);
        if (!a.off.empty())
            return;
    }

    if (!phone_out || a.clock < a.next_check)
        return;
    a.next_check = a.clock + 0.25;
    if (!ui)
        return;
    if (!a.types.all()) {
        const Types found = find_types(ui);
        if (!found.all()) {
            if (++a.types_tries >= kTypesTries)
                switch_off(a, "the phone's Gallery is not as this plugin knows it");
            return;
        }
        a.types = found;   // before `armed`: the hook has not read them yet
    }
    a.armed.store(std::atomic_load(&a.shown) != nullptr, std::memory_order_release);
    // The phone's root object, found before the Gallery opens.
    const uint64_t root = a.root.load(std::memory_order_acquire);
    if (!valid_root(a.types, root)) {
        if (root) {
            uint64_t seen = root;
            a.root.compare_exchange_strong(seen, 0, std::memory_order_acq_rel);   // unless the hook found it again
        }
        if (a.clock >= a.next_scan && a.scans.load(std::memory_order_relaxed) < kMostScans / 2) {
            a.next_scan = a.clock + 5.0;
            find_root(a);
        }
    }
}

const File* by_key(uint64_t key)
{
    const Album* const a = g_album.load(std::memory_order_acquire);
    if (!a || !key)
        return nullptr;
    for (const Held& h : a->held) {
        if (h.key == key)
            return &h.file;
    }
    return nullptr;
}

std::optional<File> find(const std::wstring& name)
{
    const Album* const a = g_album.load(std::memory_order_acquire);
    if (!a || a->folder.empty() || name.empty() || name.find_first_of(L"\\/:*?") != std::wstring::npos)
        return std::nullopt;
    File file;
    file.name = name;
    file.path = a->folder + L"\\" + name;
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (!GetFileAttributesExW(file.path.c_str(), GetFileExInfoStandard, &data) ||
        (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        return std::nullopt;
    file.stamp = file_stamp(data.ftCreationTime, data.ftLastWriteTime);
    return file;
}

void give_up(const char* why)
{
    if (Album* const a = g_album.load(std::memory_order_acquire)) {
        if (a->on)
            switch_off(*a, why);
        else
            a->off = why;
    }
}

void stop()
{
    Album* const a = g_album.exchange(nullptr, std::memory_order_acq_rel);
    if (!a)
        return;
    hide(*a);
    if (a->reader)
        a->reader->cancel.store(true, std::memory_order_relaxed);   // its thread keeps its own share
    stop_watching(*a);
    // VISE also takes the hook off by itself at shutdown; the handler as it was
    // stays callable, and this module is pinned. A call already in the detour
    // may still read the album, so it stays when it was hooked.
    if (a->hooked)
        (void)a->host->unregister_hook(a->host->ctx, a->hook);
    else
        delete a;
}

} // namespace imported
