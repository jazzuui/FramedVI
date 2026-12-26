// album_test.cpp (2.1.0): drives FramedVI.asi the way VISE does, against a
// made-up game in this process's memory, to test the Imported Photos album
// and the wallpaper window on its pictures. The made-up game: an image with
// the code the plugin checks, calls and hooks (the allocator, the array
// allocator and store are stand-ins behind the real first bytes), a UI binding
// table, a script program's type records and two script heaps holding a phone
// root, an app launcher, a Gallery app, its albums and UiGallery's rows. The
// Gallery's row building is played as the script does it, through the
// plugin's hook, and a picture is opened by writing UiGallery's fields.
// Needs the stand-in vise_core.dll (fake_core.cpp) beside it and the picture
// folders make_pictures.py makes in pictures\ beside this source.
//
//   album_test.exe <FramedVI.asi> <pictures folder> <empty scratch folder>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <timeapi.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "vise.h"

#pragma comment(lib, "winmm.lib")

namespace {

constexpr uint64_t kImageSize = 0xAC00000;
constexpr uint64_t kBindingTable = 0x9E24948;
constexpr uint64_t kResolve = 0x1540FD0;
constexpr uint64_t kLock = 0x4B40;
constexpr uint64_t kUnlock = 0x4D9DAB0;
constexpr uint64_t kLockObject = 0xAAD44E0;
constexpr uint64_t kNewObject = 0x7CD470;
constexpr uint64_t kYoungHeapVar = 0xABCE178;
constexpr uint64_t kOldHeapVar = 0xABCE1E8;
constexpr uint64_t kCardsVar = 0xABCE1F8;
constexpr uint64_t kAppendHandler = 0x44CC7C0;
constexpr uint64_t kNewArray = 0xAEB590;
constexpr uint64_t kArrayStore = 0x3DFDBB0;

std::vector<std::string> g_lines;
vise_tick_fn g_tick = nullptr;
void* g_tick_user = nullptr;
int g_ticks_registered = 0;
uint64_t g_base = 0;
uint32_t g_stamp = 0x6AF783D4;
int g_failures = 0;

// The hook, as VISE keeps it.
vise_status_t g_hook_answer = VISE_OK;
void* g_detour = nullptr;
int g_hooks_live = 0;
int g_handler_calls = 0;
uint64_t g_handler_field = 0;

// VISE's log takes lines from any thread: so does this one.
std::mutex g_log_mutex;
std::atomic<bool> g_quiet{false};   // keep the lines, print none (a busy case)

void VISE_CALL host_log(void*, vise_log_level_t level, vise_str_view_t message)
{
    std::string line(message.data, message.len);
    std::lock_guard<std::mutex> guard(g_log_mutex);
    if (!g_quiet.load())
        std::printf("  log[%d] %s\n", static_cast<int>(level), line.c_str());
    g_lines.push_back(line);
}

vise_status_t VISE_CALL host_register_tick(void*, vise_tick_fn fn, void* user, vise_handle_t* out)
{
    g_tick = fn;
    g_tick_user = user;
    ++g_ticks_registered;
    out->id = 7;
    out->generation = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL host_unregister_tick(void*, vise_handle_t handle)
{
    if (handle.id == 7)
        --g_ticks_registered;
    g_tick = nullptr;
    return VISE_OK;
}

vise_status_t VISE_CALL host_target_image(void*, vise_target_image_info_v1* out)
{
    out->coff_timestamp = g_stamp;
    out->base_address = g_base;
    return VISE_OK;
}

// The game's "array appended" handler as it was: notes the field it was given.
void fake_handler(void* cell)
{
    ++g_handler_calls;
    g_handler_field = (*static_cast<uint64_t* const*>(cell))[0];
}

vise_status_t VISE_CALL host_register_hook(void*, const vise_hook_desc_v1* desc, vise_handle_t* out)
{
    if (g_hook_answer != VISE_OK)
        return g_hook_answer;
    if (!desc || desc->size != sizeof *desc || !desc->detour || desc->target_rva != kAppendHandler ||
        desc->expected_len == 0 || desc->expected_len > VISE_HOOK_MAX_EXPECTED_BYTES)
        return VISE_ERR_INVALID_ARG;
    if (std::memcmp(reinterpret_cast<const void*>(g_base + desc->target_rva), desc->expected, desc->expected_len) != 0)
        return VISE_ERR_NOT_FOUND;
    if (desc->original)
        *desc->original = reinterpret_cast<void*>(&fake_handler);
    g_detour = desc->detour;
    ++g_hooks_live;
    out->id = 9;
    out->generation = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL host_unregister_hook(void*, vise_handle_t handle)
{
    if (handle.id != 9)
        return VISE_ERR_NOT_FOUND;
    --g_hooks_live;
    g_detour = nullptr;
    return VISE_OK;
}

void check(bool ok, const char* what)
{
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failures;
}

bool logged(const std::string& part, size_t from = 0)
{
    std::lock_guard<std::mutex> guard(g_log_mutex);
    for (size_t i = from; i < g_lines.size(); ++i)
        if (g_lines[i].find(part) != std::string::npos)
            return true;
    return false;
}

int count_logged(const std::string& part, size_t from = 0)
{
    std::lock_guard<std::mutex> guard(g_log_mutex);
    int n = 0;
    for (size_t i = from; i < g_lines.size(); ++i)
        if (g_lines[i].find(part) != std::string::npos)
            ++n;
    return n;
}

std::string hex8(uint32_t v)
{
    char text[16];
    std::snprintf(text, sizeof text, "0x%08X", v);
    return text;
}

uint8_t* commit(uint64_t at, size_t size, DWORD protect = PAGE_READWRITE)
{
    return static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(at), size, MEM_COMMIT, protect));
}

template <typename T>
void put(uint64_t at, T v)
{
    std::memcpy(reinterpret_cast<void*>(at), &v, sizeof v);
}

template <typename T>
T get(uint64_t at)
{
    T v{};
    std::memcpy(&v, reinterpret_cast<const void*>(at), sizeof v);
    return v;
}

void put_bytes(uint64_t at, std::initializer_list<uint8_t> bytes)
{
    uint64_t p = at;
    for (auto b : bytes)
        put<uint8_t>(p++, b);
}

// A bump allocator over a fake heap.
struct Heap {
    uint64_t start = 0, next = 0, end = 0;
    uint64_t alloc(uint64_t size)
    {
        const uint64_t at = next;
        next += (size + 15) & ~15ull;
        if (next > end)
            std::abort();
        std::memset(reinterpret_cast<void*>(at), 0, size);
        return at;
    }
};

struct World {
    uint64_t program = 0, records = 0;
    uint64_t rec[16] = {};
    uint64_t ui = 0, root = 0, launcher = 0, app = 0, stale_app = 0, albums = 0, shown = 0, rows = 0;
    uint64_t cards = 0;
    Heap old_heap, young_heap;
};

World* g_world = nullptr;

enum { R_OTHER, R_UI, R_APP, R_ROOT, R_LAUNCHER, R_LAUNCHERS, R_ALBUM, R_ALBUMS, R_ROW, R_GRID, R_WRAPPER,
       R_INTS, R_LIST, R_CAMERA, R_COUNT };
const uint64_t kHashes[R_COUNT] = {
    0x1111111111111111ull, 0xA8E28CA86E9222B0ull, 0x6BB14B6D7AE26E1Dull, 0xFAB3AEE18697CDE1ull,
    0xE96EB4E124C369B6ull, 0xAAA47F42B5E71A27ull, 0x8E09A768A1D28B3Full, 0x250C7E2A48B1B726ull,
    0x23CB756276F2F1DFull, 0xE5FEDCC161B02301ull, 0xF01BB5A624D7087Aull, 0x3BA1AFA1D0F4F1E6ull,
    0x2222222222222222ull, 0x3333333333333333ull};

uint64_t object(Heap& heap, World& w, int type, uint64_t size, uint8_t gc_bits = 0)
{
    const uint64_t at = heap.alloc(size);
    put<uint64_t>(at, w.rec[type] | (static_cast<uint64_t>(gc_bits) << 56));
    return at;
}

// A list with its array, as the script makes them (length = room = capacity):
// `values` are 8-byte words, or 4-byte ints when stride is 4.
uint64_t list(Heap& heap, World& w, int list_type, int element_type, uint32_t stride,
              const std::vector<uint64_t>& values, uint32_t capacity = 0)
{
    const uint32_t cap = std::max<uint32_t>(capacity, static_cast<uint32_t>(values.size()));
    const uint64_t array = heap.alloc(0x28 + stride * (cap + 1));
    put<uint64_t>(array, w.rec[R_OTHER]);
    put<uint32_t>(array + 0x08, cap);
    put<uint32_t>(array + 0x0C, cap);
    put<uint32_t>(array + 0x10, stride);
    put<uint64_t>(array + 0x20, w.rec[element_type]);
    for (size_t i = 0; i < values.size(); ++i) {
        if (stride == 4)
            put<int32_t>(array + 0x28 + 4 * i, static_cast<int32_t>(values[i]));
        else
            put<uint64_t>(array + 0x28 + 8 * i, values[i]);
    }
    const uint64_t l = object(heap, w, list_type, 0x20);
    put<uint64_t>(l + 0x08, array);
    put<int32_t>(l + 0x10, static_cast<int32_t>(values.size()));
    put<int32_t>(l + 0x14, 3);
    return l;
}

// --------------------------------------------- the game's allocator, faked --
int g_allocs = 0;          // allocations made
int g_move_at = 0;         // the collector moves the album list (and promotes a parked album) at this one
int g_stores = 0;
uint64_t g_promoted = 0;   // where the parked album went

// The collector, as far as the plugin can tell: the album list and its array
// move to the old heap, a parked album past the count is promoted, and the
// old places are scribbled over.
void collect(World& w)
{
    const uint64_t old_list = get<uint64_t>(w.app + 0x88), old_array = get<uint64_t>(old_list + 0x08);
    const uint32_t room = get<uint32_t>(old_array + 0x0C);
    const uint64_t array_bytes = 0x28 + 8ull * (room + 1);
    const uint64_t new_array = w.old_heap.alloc(array_bytes), new_list = w.old_heap.alloc(0x20);
    std::memcpy(reinterpret_cast<void*>(new_array), reinterpret_cast<void*>(old_array), array_bytes);
    std::memcpy(reinterpret_cast<void*>(new_list), reinterpret_cast<void*>(old_list), 0x20);
    put<uint64_t>(new_list + 0x08, new_array);
    put<uint64_t>(w.app + 0x88, new_list);
    const int32_t count = get<int32_t>(new_list + 0x10);
    const uint64_t parked = static_cast<uint32_t>(count) < room ? get<uint64_t>(new_array + 0x28 + 8ull * count) : 0;
    if (parked) {
        g_promoted = w.old_heap.alloc(0x38);
        std::memcpy(reinterpret_cast<void*>(g_promoted), reinterpret_cast<void*>(parked), 0x38);
        put<uint64_t>(new_array + 0x28 + 8ull * count, g_promoted);
        std::memset(reinterpret_cast<void*>(parked), 0xCD, 0x38);
    }
    std::memset(reinterpret_cast<void*>(old_list), 0xCD, 0x20);
    std::memset(reinterpret_cast<void*>(old_array), 0xCD, array_bytes);
}

void allocating()
{
    if (++g_allocs == g_move_at && g_world)
        collect(*g_world);
}

bool g_new_nothing = false;   // the allocator gives nothing

void fake_new(void** out, void* klass)
{
    allocating();
    if (g_new_nothing) {
        *out = nullptr;
        return;
    }
    const uint64_t k = reinterpret_cast<uint64_t>(klass);
    const uint64_t size = k == g_world->rec[R_ALBUM] ? 0x38 : k == g_world->rec[R_LIST] ? 0x20 : 0x40;
    const uint64_t at = g_world->young_heap.alloc(size);
    put<uint64_t>(at, k);
    *out = reinterpret_cast<void*>(at);
}

void* fake_alloc_array(void* klass, uint32_t room)
{
    allocating();
    const uint64_t at = g_world->young_heap.alloc(0x28 + 8ull * (room + 1));
    put<uint64_t>(at, g_world->rec[R_OTHER]);
    put<uint32_t>(at + 0x0C, room);
    put<uint32_t>(at + 0x10, 8);
    put<uint64_t>(at + 0x20, reinterpret_cast<uint64_t>(klass));
    return reinterpret_cast<void*>(at);
}

void fake_array_store(void* array, uint32_t index, void* value)
{
    ++g_stores;
    put<uint64_t>(reinterpret_cast<uint64_t>(array) + 0x28 + 8ull * index, reinterpret_cast<uint64_t>(value));
}

// mov rax, imm64; jmp rax
void put_jump(uint64_t at, const void* to)
{
    put_bytes(at, {0x48, 0xB8});
    put<uint64_t>(at + 2, reinterpret_cast<uint64_t>(to));
    put_bytes(at + 10, {0xFF, 0xE0});
}

void build_image()
{
    g_base = reinterpret_cast<uint64_t>(VirtualAlloc(nullptr, kImageSize, MEM_RESERVE, PAGE_NOACCESS));
    const uint64_t b = g_base;
    // the UI lock: the real code's first bytes, then returns
    commit(b + kLock, 64, PAGE_EXECUTE_READWRITE);
    put_bytes(b + kLock, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x5B, 0x5D, 0x5F, 0x5E, 0x41, 0x5E, 0x41,
                          0x5F, 0xC3});
    // the unlock: mov rax,[rcx]; dec dword [rcx+0x10]; jnz +0x2A; ... ret
    commit(b + kUnlock, 128, PAGE_EXECUTE_READWRITE);
    std::memset(reinterpret_cast<void*>(b + kUnlock), 0xC3, 128);
    put_bytes(b + kUnlock, {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A});
    commit(b + kLockObject, 64);
    // the allocator: its real first 18 bytes (push rsi/rdi/rbx; sub rsp,30h;
    // lea rbx,[rsp+28h]; mov rsi,rcx; mov rdi,rdx), then the stand-in:
    // mov rcx,rsi; mov rdx,rdi; mov rax,fake_new; call rax; add rsp,30h; pop rbx/rdi/rsi; ret
    commit(b + kNewObject, 0x100, PAGE_EXECUTE_READWRITE);
    put_bytes(b + kNewObject, {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8D, 0x5C, 0x24, 0x28, 0x48, 0x89,
                               0xCE, 0x48, 0x89, 0xD7, 0x48, 0x89, 0xF1, 0x48, 0x89, 0xFA, 0x48, 0xB8});
    put<uint64_t>(b + kNewObject + 26, reinterpret_cast<uint64_t>(&fake_new));
    put_bytes(b + kNewObject + 34, {0xFF, 0xD0, 0x48, 0x83, 0xC4, 0x30, 0x5B, 0x5F, 0x5E, 0xC3});
    // and its heap test, pointing at the two heap words
    const uint64_t gc = b + kNewObject + 0x40;
    put_bytes(gc, {0x48, 0x8B, 0x05, 0, 0, 0, 0, 0x48, 0x89, 0x1E, 0x48, 0x8D, 0x88, 0xFF, 0xFF, 0x1F, 0x00,
                   0x48, 0x39, 0xD8, 0x0F, 0x96, 0xC0, 0x48, 0x39, 0xD9, 0x0F, 0x93, 0xC1, 0x20, 0xC1, 0x80,
                   0xF9, 0x01, 0x75, 0x10, 0x48, 0x2B, 0x35, 0, 0, 0, 0});
    put<int32_t>(gc + 3, static_cast<int32_t>((b + kYoungHeapVar) - (gc + 7)));
    put<int32_t>(gc + 39, static_cast<int32_t>((b + kOldHeapVar) - (gc + 43)));
    commit(b + kYoungHeapVar, 0x100);
    // the array allocator: its real 16 bytes up to the call, the call to a
    // stand-in, then mov [rax+8],esi (the length); add rsp,20h; pop rsi; ret
    commit(b + kNewArray, 0x100, PAGE_EXECUTE_READWRITE);
    put_bytes(b + kNewArray, {0x56, 0x48, 0x83, 0xEC, 0x20, 0x85, 0xD2, 0x89, 0xCE, 0x0F, 0x44, 0xD1, 0x4C, 0x89,
                              0xC1, 0xE8, 0x2C, 0x00, 0x00, 0x00, 0x89, 0x70, 0x08, 0x48, 0x83, 0xC4, 0x20, 0x5E, 0xC3});
    put_jump(b + kNewArray + 0x40, reinterpret_cast<const void*>(&fake_alloc_array));
    // the array store: its real 17 bytes (it reads the element type's flags), then the stand-in on both paths
    commit(b + kArrayStore, 0x100, PAGE_EXECUTE_READWRITE);
    put_bytes(b + kArrayStore, {0x4C, 0x8B, 0x49, 0x20, 0x48, 0x89, 0xC8, 0x45, 0x8B, 0x51, 0x6C, 0x41, 0xF6, 0xC2,
                                0x1C, 0x74, 0x50});
    put_jump(b + kArrayStore + 0x11, reinterpret_cast<const void*>(&fake_array_store));
    put_jump(b + kArrayStore + 0x61, reinterpret_cast<const void*>(&fake_array_store));
    // the "array appended" handler, as in the game (never run here: the host hooks it)
    commit(b + kAppendHandler, 0x100, PAGE_EXECUTE_READWRITE);
    put_bytes(b + kAppendHandler,
              {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE, 0x78, 0x28, 0x48, 0x8D,
               0x3D, 0x0A, 0x7D, 0x60, 0x06, 0x48, 0x89, 0xF9, 0xE8, 0x62, 0x83, 0xB3, 0xFB, 0x48, 0x8B, 0x06, 0x48,
               0x8B, 0x08, 0xE8, 0x27, 0x4B, 0x00, 0x00, 0x48, 0x89, 0xF9, 0x48, 0x83, 0xC4, 0x28, 0x5F, 0x5E, 0xE9,
               0xB9, 0x12, 0x8D, 0x00, 0x48, 0x8B, 0x06, 0x48, 0xB9, 0xBE, 0x15, 0x7B, 0xB4, 0x5C, 0xD6, 0xA2, 0xBD,
               0x48, 0x89, 0x08, 0xEB, 0xC6});
}

// A fresh album list as the Gallery makes it at each open: My Photos (5
// camera photos), two built-ins (4 and 2 pictures), with room for one more.
uint64_t album_list(World& w, uint32_t capacity = 4)
{
    Heap& h = w.young_heap;
    const uint32_t labels[3] = {0x7CE929F1, 0x8D639AFC, 0x12345678};
    std::vector<uint64_t> albums;
    for (int i = 0; i < 3; ++i) {
        const uint64_t a = object(h, w, R_ALBUM, 0x38);
        put<int32_t>(a + 0x08, i);
        put<uint64_t>(a + 0x10, i == 0 ? list(h, w, R_LIST, R_CAMERA, 4, {11, 12, 13, 14, 15}) : 0);
        put<uint64_t>(a + 0x18, i == 0 ? 0
                                       : list(h, w, R_LIST, R_OTHER, 8,
                                              i == 1 ? std::vector<uint64_t>{0xA1, 0xA2, 0xA3, 0xA4}
                                                     : std::vector<uint64_t>{0xB1, 0xB2}));
        put<uint32_t>(a + 0x20, labels[i]);
        put<uint32_t>(a + 0x24, i == 0 ? 0x80B3F8B3 : 0);
        put<uint64_t>(a + 0x28, i == 0 ? 0x10CB7933FC4C7539ull : 0);
        put<uint64_t>(a + 0x30, i == 1 ? 0xA1 : i == 2 ? 0xB1 : 0);
        albums.push_back(a);
    }
    return list(h, w, R_ALBUMS, R_ALBUM, 8, albums, capacity);
}

void build_world(World& w)
{
    const uint64_t b = g_base;
    // the script program and its type records
    w.program = reinterpret_cast<uint64_t>(VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    w.records = w.program + 0x1000;
    put<uint32_t>(w.program + 0x10, 0x0E8E47D1);
    put<uint64_t>(w.program + 0x30, w.records);
    for (int i = 0; i < R_COUNT; ++i) {
        w.rec[i] = w.records + 0x88ull * i;
        put<uint64_t>(w.rec[i] + 0x10, kHashes[i]);
        put<uint32_t>(w.rec[i] + 0x1C, static_cast<uint32_t>(i));
        put<uint64_t>(w.rec[i] + 0x50, w.program);
    }
    put<uint32_t>(w.records + 0x88ull * R_COUNT + 0x1C, 0xFFFFFFFF);  // the table ends

    // two heaps and the old heap's cards
    const uint64_t old_mem = reinterpret_cast<uint64_t>(
        VirtualAlloc(nullptr, 0x400000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    const uint64_t young_mem = reinterpret_cast<uint64_t>(
        VirtualAlloc(nullptr, 0x200000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    w.old_heap = {old_mem + 0x100, old_mem + 0x100, old_mem + 0x400000};
    w.young_heap = {young_mem, young_mem, young_mem + 0x200000};
    put<uint64_t>(b + kYoungHeapVar, young_mem);
    put<uint64_t>(b + kOldHeapVar, old_mem + 0x100);  // the probe walks from the allocation's start
    w.cards = reinterpret_cast<uint64_t>(VirtualAlloc(nullptr, 0x10000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    put<uint64_t>(b + kCardsVar, w.cards);

    Heap& h = w.old_heap;
    // UiGallery: screen +0x10, rows +0x38, grid +0x40
    w.ui = object(h, w, R_UI, 0xB0, 0x40);
    put<uint32_t>(w.ui + 0x10, 0x2BFC2A99);
    std::vector<uint64_t> wrappers;
    const uint32_t labels[3] = {0x7CE929F1, 0x8D639AFC, 0x12345678};
    for (int i = 0; i < 3; ++i) {
        const uint64_t row = object(h, w, R_ROW, 0x30);
        put<uint32_t>(row + 0x08, static_cast<uint32_t>(i));
        put<uint32_t>(row + 0x0C, 0x54AA60E9);
        put<uint32_t>(row + 0x10, i == 0 ? 0xAABBCCDD : 0);
        put<uint64_t>(row + 0x18, i == 0 ? 0x1122334455667788ull : 0);
        put<uint64_t>(row + 0x20, i == 0 ? 0 : 0x4139DEC467B6636Bull + i);
        put<uint32_t>(row + 0x28, labels[i]);
        const uint64_t wrapper = object(h, w, R_WRAPPER, 0x18);
        put<uint64_t>(wrapper + 0x08, row);
        put<uint32_t>(wrapper + 0x10, 0x9F1C2B3A);
        wrappers.push_back(wrapper);
    }
    w.rows = list(h, w, R_LIST, R_WRAPPER, 8, wrappers, 8);
    put<uint64_t>(w.ui + 0x38, w.rows);
    put<uint64_t>(w.ui + 0x40, list(h, w, R_LIST, R_WRAPPER, 8, {}, 4));

    w.albums = album_list(w);
    w.shown = list(h, w, R_INTS, R_OTHER, 4, {0, 1, 2}, 8);

    // the Gallery app, an older one left for the collector, the launcher and the root
    w.app = object(h, w, R_APP, 0xE8);
    put<uint64_t>(w.app + 0x68, w.ui);
    put<uint64_t>(w.app + 0x88, w.albums);
    put<uint64_t>(w.app + 0x90, w.shown);
    put<int32_t>(w.app + 0x98, -1);
    put<int32_t>(w.app + 0x9C, 0);
    put<uint32_t>(w.app + 0xAC, 0x2BFC2A99);
    w.stale_app = object(w.young_heap, w, R_APP, 0xE8);
    put<uint64_t>(w.stale_app + 0x68, 0x1234560);
    w.launcher = object(h, w, R_LAUNCHER, 0x170);
    put<uint64_t>(w.launcher + 0x148, w.app);
    put<uint32_t>(w.launcher + 0x150, 2);
    put<uint32_t>(w.launcher + 0x154, 0x1A7E17BC);
    // a word that looks like a root's header but is not one
    const uint64_t decoy = w.young_heap.alloc(0x200);
    put<uint64_t>(decoy, w.rec[R_ROOT]);
    w.root = object(h, w, R_ROOT, 0x1E0);
    put<uint64_t>(w.root + 0x18, w.launcher);
    put<uint64_t>(w.root + 0x1C0, list(h, w, R_LAUNCHERS, R_LAUNCHER, 8, {w.launcher}));

    // the UI binding table: one group, UiGallery's entry in slot 3
    commit(b + kBindingTable, 0x20);
    const uint64_t storage = reinterpret_cast<uint64_t>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    const uint64_t binding = reinterpret_cast<uint64_t>(VirtualAlloc(nullptr, 0x1000, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    put<uint32_t>(b + kBindingTable, 1);
    put<uint64_t>(b + kBindingTable + 8, storage);
    std::memset(reinterpret_cast<void*>(storage), 0x80, 16);
    put<uint8_t>(storage + 3, 0x12);
    put<uint32_t>(storage + 0x10 + 0x18 * 3, 0x6E47F8C0);
    put<uint64_t>(storage + 0x10 + 0x18 * 3 + 8, binding);
    put<uint32_t>(binding + 0x4C0, 0x80000012);
    put<uint32_t>(binding + 0x4C8, 0xC3DE74CA);
    // the handle resolver: the real code's first bytes, then returns UiGallery
    commit(b + kResolve, 64, PAGE_EXECUTE_READWRITE);
    put_bytes(b + kResolve, {0x56, 0x48, 0x83, 0xEC, 0x30, 0x85, 0xC9, 0x0F, 0x84, 0, 0, 0, 0, 0x48, 0xB8});
    put<uint64_t>(b + kResolve + 15, w.ui);
    put_bytes(b + kResolve + 23, {0x48, 0x83, 0xC4, 0x30, 0x5E, 0xC3});
}

// The script's call of the native: a cell whose first word points at the arguments.
struct Cell {
    uint64_t* args;
    uint64_t unused;
    int32_t count;
};

void appended(uint64_t field)
{
    uint64_t args[1] = {field};
    Cell cell{args, 0, 1};
    if (g_detour)
        reinterpret_cast<void (*)(void*)>(g_detour)(&cell);
    else
        fake_handler(&cell);
}

// The Gallery building its rows (func_1F2202): empties UiGallery's rows and
// the shown list, then for each album (the count read again on each pass)
// adds its place and a row made from it, and tells the UI.
void build_rows(World& w)
{
    const uint64_t rows = get<uint64_t>(w.ui + 0x38), shown = get<uint64_t>(w.app + 0x90);
    put<int32_t>(rows + 0x10, 0);
    put<int32_t>(shown + 0x10, 0);
    for (int32_t i = 0; i < get<int32_t>(get<uint64_t>(w.app + 0x88) + 0x10); ++i) {
        const uint64_t albums = get<uint64_t>(w.app + 0x88);
        const uint64_t album = get<uint64_t>(get<uint64_t>(albums + 0x08) + 0x28 + 8ull * i);
        const int32_t places = get<int32_t>(shown + 0x10);
        put<int32_t>(get<uint64_t>(shown + 0x08) + 0x28 + 4ull * places, i);
        put<int32_t>(shown + 0x10, places + 1);
        const uint64_t row = object(w.young_heap, w, R_ROW, 0x30);
        put<int32_t>(row + 0x08, get<int32_t>(album + 0x08));
        put<uint32_t>(row + 0x0C, 0x54AA60E9);
        put<uint32_t>(row + 0x10, get<uint32_t>(album + 0x24));
        put<uint64_t>(row + 0x18, get<uint64_t>(album + 0x28));
        put<uint64_t>(row + 0x20, get<uint64_t>(album + 0x30));
        put<uint32_t>(row + 0x28, get<uint32_t>(album + 0x20));
        const uint64_t wrapper = object(w.young_heap, w, R_WRAPPER, 0x18);
        put<uint64_t>(wrapper + 0x08, row);
        put<uint32_t>(wrapper + 0x10, 0x54AA60E9);
        const int32_t n = get<int32_t>(rows + 0x10);
        put<uint64_t>(get<uint64_t>(rows + 0x08) + 0x28 + 8ull * n, wrapper);
        put<int32_t>(rows + 0x10, n + 1);
        appended(w.ui + 0x38);
    }
}

int32_t album_count(const World& w)
{
    return get<int32_t>(get<uint64_t>(w.app + 0x88) + 0x10);
}

uint64_t album_of(const World& w, int32_t i)
{
    return get<uint64_t>(get<uint64_t>(get<uint64_t>(w.app + 0x88) + 0x08) + 0x28 + 8ull * i);
}

using Init = vise_status_t(VISE_CALL*)(const vise_host_api_v1*, vise_plugin_info_v1*);
using Shutdown = void(VISE_CALL*)(const vise_host_api_v1*);

// The keyboard and the overlay, as VISE hands them to a plugin.
vise_key_fn g_key = nullptr;
void* g_key_user = nullptr;
vise_hud_fn g_hud = nullptr;
void* g_hud_user = nullptr;

vise_status_t VISE_CALL host_register_key(void*, vise_key_fn fn, void* user, vise_handle_t* out)
{
    g_key = fn;
    g_key_user = user;
    out->id = 11;
    out->generation = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL host_unregister_key(void*, vise_handle_t)
{
    g_key = nullptr;
    return VISE_OK;
}

vise_status_t VISE_CALL host_register_hud(void*, vise_hud_fn fn, void* user, vise_handle_t* out)
{
    g_hud = fn;
    g_hud_user = user;
    out->id = 12;
    out->generation = 1;
    return VISE_OK;
}

vise_status_t VISE_CALL host_unregister_hud(void*, vise_handle_t)
{
    g_hud = nullptr;
    return VISE_OK;
}

std::vector<std::string> g_texts;   // drawn in the last frame

void VISE_CALL no_rect(void*, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL no_outline(void*, float, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL no_line(void*, float, float, float, float, float, float, float, float, float) {}
void VISE_CALL keep_text(void*, float, float, vise_str_view_t text, float, int32_t, float, float, float, float, int32_t)
{
    g_texts.emplace_back(text.data, text.len);
}
void VISE_CALL measure(void*, vise_str_view_t text, float size, int32_t, float* w, float* h)
{
    *w = size * 0.5f * static_cast<float>(text.len);
    *h = size * 1.2f;
}

void frame()
{
    if (!g_hud)
        return;
    vise_draw_api_v1 draw{};
    draw.size = sizeof draw;
    draw.viewport_width = 1920.0f;
    draw.viewport_height = 1080.0f;
    draw.draw_rect = &no_rect;
    draw.draw_rect_outline = &no_outline;
    draw.draw_line = &no_line;
    draw.draw_text_px = &keep_text;
    draw.measure_text_px = &measure;
    g_texts.clear();
    g_hud(g_hud_user, &draw);
}

bool drawn(const std::string& text)
{
    return std::find(g_texts.begin(), g_texts.end(), text) != g_texts.end();
}

void press(uint32_t vk)
{
    if (g_key)
        g_key(g_key_user, vk, 1, 0);
}

vise_host_api_v1 make_host()
{
    vise_host_api_v1 host{};
    host.size = sizeof host;
    host.abi_major = VISE_ABI_MAJOR;
    host.abi_minor = VISE_ABI_MINOR;
    host.ctx = &host;
    host.log = &host_log;
    host.register_tick = &host_register_tick;
    host.unregister_tick = &host_unregister_tick;
    host.target_image = &host_target_image;
    host.register_hook = &host_register_hook;
    host.unregister_hook = &host_unregister_hook;
    host.register_key = &host_register_key;
    host.unregister_key = &host_unregister_key;
    host.register_hud = &host_register_hud;
    host.unregister_hud = &host_unregister_hud;
    return host;
}

// The game goes on for `seconds` at 50 frames a second.
constexpr double kFrame = 0.02;
void play(double seconds)
{
    for (double t = 0; t < seconds; t += kFrame) {
        if (g_tick)
            g_tick(g_tick_user, kFrame);
        frame();
    }
}

// The same in real time (the plugin reads files on threads of its own), until
// `done` or `ms` have passed. Gives back the seconds played, -1 if never.
double play_until(const std::function<bool()>& done, int ms = 15000)
{
    const DWORD t0 = timeGetTime();
    for (double t = 0;; t += kFrame) {
        if (done())
            return t;
        if (timeGetTime() - t0 > static_cast<DWORD>(ms))
            return -1;
        play(kFrame / 2);
        Sleep(1);
    }
}

bool wait_logged(const std::string& part, size_t from = 0, int ms = 15000)
{
    return play_until([&] { return logged(part, from); }, ms) >= 0;
}

size_t line_count()
{
    std::lock_guard<std::mutex> guard(g_log_mutex);
    return g_lines.size();
}

// ------------------------------------------------- the stand-in VISE's end --
HMODULE g_core = nullptr;
template <typename T>
T core(const char* name)
{
    const auto fn = reinterpret_cast<T>(GetProcAddress(g_core, name));
    if (!fn) {
        std::printf("FAIL the stand-in vise_core.dll has no %s\n", name);
        std::exit(1);
    }
    return fn;
}

uint64_t key_for(const std::string& name) { return core<uint64_t (*)(const char*)>("fake_key_for")(name.c_str()); }
uint64_t pic(int n) { return key_for("framedvi_photo_" + std::to_string(n)); }
void phone(bool out) { core<void (*)(int)>("fake_open")(out ? 1 : 0); }
int live() { return core<int (*)()>("fake_live")(); }
uint64_t wallpaper() { return core<uint64_t (*)()>("fake_wallpaper")(); }
int wallpaper_sets() { return core<int (*)()>("fake_wallpaper_sets")(); }
std::string last_tip() { return core<const char* (*)()>("fake_last_tip")(); }

bool size_is(uint64_t key, uint32_t w, uint32_t h)
{
    uint32_t pw = 0, ph = 0;
    if (!core<int (*)(uint64_t, uint32_t*, uint32_t*)>("fake_size")(key, &pw, &ph)) {
        std::printf("  (no picture 0x%016llX)\n", static_cast<unsigned long long>(key));
        return false;
    }
    if (pw != w || ph != h)
        std::printf("  (picture 0x%016llX is %ux%u, not %ux%u)\n", static_cast<unsigned long long>(key), pw, ph, w, h);
    return pw == w && ph == h;
}

// A picture as 0xRRGGBBAA at x, y: of VISE's, or the window's canvas (key 0).
uint32_t pixel(uint64_t key, uint32_t x, uint32_t y)
{
    return key ? core<uint32_t (*)(uint64_t, uint32_t, uint32_t)>("fake_pixel")(key, x, y)
               : core<uint32_t (*)(uint32_t, uint32_t)>("fake_canvas_pixel")(x, y);
}

bool colour_is(uint64_t key, uint32_t x, uint32_t y, int r, int g, int b, int tolerance = 24, int a = 255)
{
    const uint32_t v = pixel(key, x, y);
    const int pr = v >> 24, pg = (v >> 16) & 0xFF, pb = (v >> 8) & 0xFF, pa = v & 0xFF;
    const bool ok = std::abs(pr - r) <= tolerance && std::abs(pg - g) <= tolerance && std::abs(pb - b) <= tolerance &&
                    std::abs(pa - a) <= 2;
    if (!ok)
        std::printf("  (pixel %u,%u of 0x%016llX is %d,%d,%d,%d, not %d,%d,%d,%d)\n", x, y,
                    static_cast<unsigned long long>(key), pr, pg, pb, pa, r, g, b, a);
    return ok;
}

// Red, green, blue and yellow quarters, from the top left (make_pictures.py).
bool quarters_are(uint64_t key, uint32_t w, uint32_t h, int tolerance = 30)
{
    return colour_is(key, w / 4, h / 4, 220, 40, 40, tolerance) &&
           colour_is(key, w * 3 / 4, h / 4, 40, 200, 60, tolerance) &&
           colour_is(key, w / 4, h * 3 / 4, 40, 60, 220, tolerance) &&
           colour_is(key, w * 3 / 4, h * 3 / 4, 230, 210, 40, tolerance);
}

// ------------------------------------------------------------- the folders --
std::string g_pictures, g_scratch;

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

std::wstring wide(const std::string& text)
{
    const int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), out.data(), n);
    return out;
}

// The file came into its folder `came` minutes ago, and was last written
// `written` minutes ago (as came, unless given).
void set_age(const std::string& path, double came, double written = -1)
{
    static const FILETIME now = [] {   // one now for all, so equal ages are equal times
        FILETIME t{};
        GetSystemTimeAsFileTime(&t);
        return t;
    }();
    const auto at = [](double minutes) {
        ULARGE_INTEGER t;
        t.LowPart = now.dwLowDateTime;
        t.HighPart = now.dwHighDateTime;
        t.QuadPart -= static_cast<uint64_t>(minutes * 60.0 * 1e7);
        return FILETIME{t.LowPart, t.HighPart};
    };
    const HANDLE file = CreateFileW(wide(path).c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    const FILETIME c = at(came), w = at(written < 0 ? came : written);
    if (file == INVALID_HANDLE_VALUE || !SetFileTime(file, &c, nullptr, &w))
        std::printf("  (the time of %s was not set)\n", path.c_str());
    CloseHandle(file);
}

// These files of a folder, the first the newest.
void newest_first(const std::string& folder, const std::vector<std::string>& names)
{
    for (size_t i = 0; i < names.size(); ++i)
        set_age(folder + "\\" + names[i], 10.0 + static_cast<double>(i));
}

std::string ini_path() { return g_scratch + "\\mods\\FramedVI\\FramedVI.ini"; }
std::string state_path() { return g_scratch + "\\mods\\FramedVI\\state.ini"; }

void write_ini(const std::string& folder, bool on)
{
    write_text(ini_path(), std::string("tips=1\r\nimported_photos=") + (on ? "1" : "0") + "\r\nimported_folder=" + folder +
                               "\r\n");
}

// A camera photo as the game keeps it (see fake_host.cpp).
std::string gallery_file(const std::string& jpeg, uint64_t uid, uint32_t width, uint32_t height)
{
    const uint32_t table = 0x170, jpeg_at = table + 16;
    const uint32_t capacity = std::max<uint32_t>(0x4cccc, static_cast<uint32_t>(jpeg.size()) + 64);
    const uint32_t json_at = jpeg_at + 12 + capacity;
    std::string b(json_at + 8 + 0xC00, '\0');
    const auto put_at = [&](uint32_t at, const void* data, size_t n) { std::memcpy(&b[at], data, n); };
    const auto put32 = [&](uint32_t at, uint32_t value) { put_at(at, &value, sizeof value); };
    put_at(0, "ASAV", 4);
    put32(0x14, table);
    put_at(jpeg_at, "JPEG", 4);
    put32(jpeg_at + 4, capacity);
    put32(jpeg_at + 8, static_cast<uint32_t>(jpeg.size()));
    put_at(jpeg_at + 12, jpeg.data(), jpeg.size());
    char text[200];
    const int n = std::snprintf(text, sizeof text, "{\"uid\":%llu,\"creat\":1797496709,\"width\":%u,\"height\":%u}",
                                static_cast<unsigned long long>(uid), width, height);
    put_at(json_at, "JSON", 4);
    put32(json_at + 4, 0xC00);
    put_at(json_at + 8, text, static_cast<size_t>(n));
    return b;
}

// ------------------------------------------------------------- the Gallery --
// One picture open in it: a photo by its hash, another by its key.
void open_picture(World& w, uint64_t key, uint32_t hash = 0)
{
    put<uint32_t>(w.ui + 0x10, 0x82E1A59B);
    put<uint32_t>(w.ui + 0x48, 1);
    put<uint32_t>(w.ui + 0x4C, 3);
    put<uint32_t>(w.ui + 0x50, hash);
    put<uint64_t>(w.ui + 0x60, key);
}

void close_picture(World& w)
{
    put<uint32_t>(w.ui + 0x10, 0x2BFC2A99);
    put<uint32_t>(w.ui + 0x50, 0);
    put<uint64_t>(w.ui + 0x60, 0);
}

// Our album's picture keys, when the album list has one of ours.
std::vector<uint64_t> album_keys(const World& w, uint32_t label)
{
    std::vector<uint64_t> keys;
    for (int32_t i = 0; i < album_count(w); ++i) {
        const uint64_t a = album_of(w, i);
        if (get<uint32_t>(a + 0x20) != label)
            continue;
        const uint64_t l = get<uint64_t>(a + 0x18), array = get<uint64_t>(l + 0x08);
        for (int32_t k = 0; k < get<int32_t>(l + 0x10); ++k)
            keys.push_back(get<uint64_t>(array + 0x28 + 8ull * k));
    }
    return keys;
}

// The Gallery opened: a new album list, and its rows built.
std::vector<uint64_t> open_gallery(World& w, uint32_t label, uint32_t room = 4)
{
    put<uint64_t>(w.app + 0x88, album_list(w, room));
    build_rows(w);
    return album_keys(w, label);
}

const uint8_t* joaat_text(const char* t) { return reinterpret_cast<const uint8_t*>(t); }
uint32_t joaat(const std::string& text)
{
    uint32_t h = 0;
    for (const uint8_t* c = joaat_text(text.c_str()); *c; ++c) {
        h += *c;
        h += h << 10;
        h ^= h >> 6;
    }
    h += h << 3;
    h ^= h >> 11;
    h += h << 15;
    return h;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 4) {
        std::printf("usage: album_test <FramedVI.asi> <pictures folder> <empty scratch folder>\n");
        return 2;
    }
    timeBeginPeriod(1);
    g_pictures = argv[2];
    g_scratch = argv[3];
    const std::string storage = g_scratch + "\\data\\7952987A\\storage";
    for (const std::string& dir : {g_scratch, g_scratch + "\\mods", g_scratch + "\\mods\\FramedVI", g_scratch + "\\data",
                                   g_scratch + "\\data\\7952987A", storage, g_scratch + "\\live"})
        CreateDirectoryA(dir.c_str(), nullptr);
    SetEnvironmentVariableA("LARP_MODS_DIR", (g_scratch + "\\mods").c_str());
    SetEnvironmentVariableA("LARP_DATA_DIR", (g_scratch + "\\data").c_str());
    const std::string album = g_pictures + "\\album", formats = g_pictures + "\\formats", orient = g_pictures + "\\orient",
                      many = g_pictures + "\\many", live_folder = g_scratch + "\\live";
    if (GetFileAttributesA(album.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::printf("FAIL no picture folders: run make_pictures.py first\n");
        return 1;
    }
    newest_first(album, {"01 landscape.jpg", "02 kuva \xC3\xA4.png", "03 rotated.jpg", "broken.jpg"});
    newest_first(orient, {"o1.jpg", "o2.jpg", "o3.jpg", "o4.jpg", "o5.jpg", "o6.jpg", "o7.jpg", "o8.jpg", "p phone.jpg"});
    std::vector<std::string> p_names;
    for (int i = 1; i <= 60; ++i)
        p_names.push_back("p" + std::to_string(i) + ".png");
    newest_first(many, p_names);

    g_core = LoadLibraryA("vise_core.dll");
    HMODULE plugin = LoadLibraryA(argv[1]);
    const auto init = plugin ? reinterpret_cast<Init>(GetProcAddress(plugin, "vise_plugin_init")) : nullptr;
    const auto shutdown = plugin ? reinterpret_cast<Shutdown>(GetProcAddress(plugin, "vise_plugin_shutdown")) : nullptr;
    if (!g_core || !init || !shutdown) {
        std::printf("FAIL could not load vise_core.dll and the plugin\n");
        return 1;
    }
    const auto room = core<void (*)(int)>("fake_room");
    const auto clear_pictures = core<void (*)()>("fake_clear_pictures");
    const auto fill_others = core<int (*)(int)>("fake_fill_others");
    const auto busy_rgba = core<void (*)(int)>("fake_busy_rgba");
    const auto rgba_calls = core<int (*)()>("fake_rgba_calls");
    const uint32_t label = core<uint32_t (*)(const char*)>("fake_text_hash")("Imported Photos");
    build_image();
    World w;
    build_world(w);
    g_world = &w;

    vise_host_api_v1 host{};
    // A start of the game: these settings and state, the phone away.
    const auto start = [&](const std::string& folder, const std::string& state = {}, bool on = true) {
        std::printf("\n");
        {
            std::lock_guard<std::mutex> guard(g_log_mutex);
            g_lines.clear();
        }
        clear_pictures();
        close_picture(w);
        phone(false);
        write_ini(folder, on);
        write_text(state_path(), state);
        host = make_host();
        vise_plugin_info_v1 info{};
        return init(&host, &info) == VISE_OK;
    };
    const auto stop = [&] { shutdown(&host); };
    // The phone out until the album's pictures are VISE's.
    const auto ready = [&](int pictures, size_t from = 0) {
        phone(true);
        const bool ok = wait_logged(": " + std::to_string(pictures) + " picture(s) ready for the phone's Gallery", from);
        play(0.3);
        return ok;
    };

    // 1. Another build of the game, and code it does not know: no album.
    {
        std::printf("-- 1. another build\n");
        g_stamp = 0x12345678;
        check(start(album), "init answers ok");
        check(logged("Imported Photos: no album (the game is not the build this plugin knows)") && g_hooks_live == 0,
              "says why there is no album, and hooks nothing");
        phone(true);
        play(1);
        check(!logged("read in") && live() == 0, "reads no folder");
        stop();
        g_stamp = 0x6AF783D4;
        put<uint8_t>(g_base + kNewObject + 0x40 + 10, 0x90);
        start(album);
        check(logged("no album (the script heap's test is not the code this plugin knows)") && g_hooks_live == 0,
              "the heap test changed: no album");
        stop();
        put<uint8_t>(g_base + kNewObject + 0x40 + 10, 0x48);
        put<uint8_t>(g_base + kAppendHandler + 0x24, 0x90);
        start(album);
        check(logged("no album (the game's \"array appended\" handler is not the code this plugin knows)") &&
                  g_hooks_live == 0,
              "the handler changed: no album");
        stop();
        put<uint8_t>(g_base + kAppendHandler + 0x24, 0xE8);
        g_hook_answer = VISE_ERR_ALREADY_REGISTERED;
        start(album);
        check(logged("no album (VISE did not hook the game's \"array appended\" handler (another plugin has it))"),
              "the hook refused: no album, and why");
        stop();
        g_hook_answer = VISE_OK;
    }

    // 2. The folder read, its pictures handed over, the album added.
    {
        std::printf("-- 2. the album\n");
        check(start(album) && g_hooks_live == 1, "init ok, the handler hooked");
        check(logged("[FramedVI] Imported Photos: on, pictures from '"), "says it is on, and where the pictures are");
        check(wait_logged("album: 3 picture(s) read in "), "reads the folder with the phone still away");
        check(logged("; left out: broken.jpg (the file is damaged or not a picture, 0x") && logged("; 1 other file(s) there") &&
                  !logged("01 landscape") && !logged("desktop.ini") && !logged("05 inner"),
              "names what it left out and why, and not the pictures it read");
        play(1);
        check(live() == 0, "nothing for VISE before the phone comes out");
        phone(true);
        int most = 0, before = live();
        play_until([&] {
            // (Once all are in, tiny pictures are tried for room.)
            const bool in = logged("3 picture(s) ready for the phone's Gallery");
            most = in ? most : std::max(most, live() - before);
            before = live();
            return in;
        });
        check(logged("3 picture(s) ready for the phone's Gallery (handed to VISE in ") && most <= 1, "then all three, one a tick");
        check(size_is(pic(1), 1024, 576) && size_is(pic(2), 600, 900) && size_is(pic(3), 768, 1024),
              "1024x576, 600x900 and 768x1024 (the turned one standing up)");
        check(quarters_are(pic(1), 1024, 576) && quarters_are(pic(2), 600, 900, 2) && quarters_are(pic(3), 768, 1024),
              "their colours in the right places");
        play(1.5);
        check(live() == 3, "the tiny pictures it tried for room are gone again");
        const int calls = g_handler_calls, stores = g_stores;
        const auto keys = open_gallery(w, label);
        check(g_handler_calls - calls == 4 && g_handler_field == w.ui + 0x38, "the game's handler runs for every row, ours too");
        check(album_count(w) == 4 && keys == std::vector<uint64_t>{pic(1), pic(2), pic(3)}, "the album, last, with its three pictures");
        const uint64_t ours = album_of(w, 3);
        check(get<uint64_t>(ours) == w.rec[R_ALBUM] && get<int32_t>(ours + 0x08) == 3 && get<uint64_t>(ours + 0x10) == 0 &&
                  get<uint32_t>(ours + 0x24) == 0 && get<uint64_t>(ours + 0x28) == 0 && get<uint64_t>(ours + 0x30) == pic(1),
              "an album: index 3, no camera photos, the first picture its cover");
        const uint64_t list_at = get<uint64_t>(ours + 0x18), array = get<uint64_t>(list_at + 0x08);
        check(get<uint64_t>(list_at) == w.rec[R_LIST] && get<uint32_t>(array + 0x08) == 3 && get<uint32_t>(array + 0x10) == 8 &&
                  get<uint64_t>(array + 0x20) == w.rec[R_OTHER] && g_stores - stores == 1,
              "its list and array of a built-in album's types, put in through the game's array store");
        const uint64_t rows = get<uint64_t>(w.ui + 0x38);
        const uint64_t row = get<uint64_t>(get<uint64_t>(get<uint64_t>(rows + 0x08) + 0x28 + 8 * 3) + 0x08);
        check(get<int32_t>(rows + 0x10) == 4 && get<uint32_t>(row + 0x28) == label && get<uint64_t>(row + 0x20) == pic(1),
              "the Gallery made its row");
        check(logged("the album is in the phone's Gallery: 3 picture(s), after 3 other album(s)") && logged("time 1 in this run"),
              "says so");
        build_rows(w);
        check(album_count(w) == 4, "the rows built again: no second album");
        check(open_gallery(w, label).size() == 3 && logged("time 2 in this run"), "the Gallery opened again: added again");

        for (int at = 1; at <= 3; ++at) {
            put<uint64_t>(w.app + 0x88, album_list(w));
            std::memset(reinterpret_cast<void*>(w.cards), 0, 0x10000);
            g_promoted = 0;
            g_move_at = g_allocs + at;
            build_rows(w);
            g_move_at = 0;
            const uint64_t a = album_of(w, 3);
            const std::string what = "the collector moves things at allocation " + std::to_string(at) + ": still added";
            check(album_keys(w, label).size() == 3 && get<int32_t>(a + 0x08) == 3 && (at < 2 || a == g_promoted), what.c_str());
            if (at == 2)
                check(get<uint8_t>(w.cards + ((g_promoted + 0x18 - get<uint64_t>(g_base + kOldHeapVar)) >> 9)) == 1,
                      "and the card of the old album that points at a young list is marked");
        }
        put<uint64_t>(w.app + 0x88, album_list(w));
        appended(w.ui + 0x40);
        appended(w.app + 0x88);
        check(album_count(w) == 3, "nothing for other lists");
        std::thread([&] { build_rows(w); }).join();
        check(album_keys(w, label).size() == 3, "from another thread too");
        {
            std::atomic<bool> done{false};
            std::atomic<int> ticks{0};
            g_quiet = true;
            std::thread ticker([&] {
                while (!done.load()) {
                    g_tick(g_tick_user, 0.3);
                    ++ticks;
                }
            });
            int added = 0;
            for (int i = 0; i < 200; ++i)
                added += open_gallery(w, label).size() == 3 ? 1 : 0;
            done = true;
            ticker.join();
            g_quiet = false;
            check(added == 200 && ticks.load() > 0 && !logged("was not added") && !logged("no album in the rest"),
                  "200 times with the tick running at once on another thread");
        }
        check(open_gallery(w, label, 3).empty() && logged("the album was not added: the Gallery's album list is full (3)"),
              "a full list: left as it is");
        put<uint32_t>(w.rec[R_ALBUM] + 0x6C, 0x4000);
        check(open_gallery(w, label).empty() && logged("the album was not added: the game makes its albums"), "albums made otherwise: none added");
        put<uint32_t>(w.rec[R_ALBUM] + 0x6C, 0);
        // The phone's root object moved by the collector.
        const uint64_t moved = w.old_heap.alloc(0x1E0);
        std::memcpy(reinterpret_cast<void*>(moved), reinterpret_cast<void*>(w.root), 0x1E0);
        put<uint64_t>(w.root, 0);
        check(open_gallery(w, label).size() == 3, "the phone's root object moved: found again, the album added");
        put<uint64_t>(moved, 0);
        put<uint64_t>(w.root, w.rec[R_ROOT]);
        put<uint32_t>(w.launcher + 0x154, 0xDE4C1007);
        check(open_gallery(w, label).empty(), "another app's list: nothing");
        put<uint32_t>(w.launcher + 0x154, 0x1A7E17BC);
        phone(false);
        play(0.5);
        check(open_gallery(w, label).empty(), "the phone away: nothing");
        phone(true);
        play(0.5);
        g_new_nothing = true;
        const bool none = open_gallery(w, label).empty();
        g_new_nothing = false;
        play(0.5);
        check(none && logged("no album in the rest of this run: the game's allocator faulted"), "the allocator gives nothing: off for the run");
        check(open_gallery(w, label).empty(), "and nothing is written any more");
        phone(false);
        play(3);
        check(live() == 0, "its pictures go back to VISE");
        stop();
        check(g_hooks_live == 0 && g_ticks_registered == 0, "shutdown takes the hook and the tick off");
    }

    // 3. A picture of the album open: the window works on it.
    const std::string jpeg = read_text(album + "\\01 landscape.jpg");
    write_text(storage + "\\GA812_5001", gallery_file(jpeg, 5001, 1920, 1080));
    {
        std::printf("-- 3. the wallpaper window on its pictures\n");
        start(album);
        check(wait_logged("3 picture(s) read") && ready(3) && open_gallery(w, label).size() == 3, "the album is there");
        open_picture(w, 0x4139DEC467B6636Bull);   // one of the game's own
        play(0.4);
        press('P');
        play(0.4);
        check(!drawn("Set as wallpaper...") && !logged("wallpaper window: photo"), "one of the game's pictures: not offered");
        open_picture(w, pic(1));
        play(0.4);
        check(drawn("Set as wallpaper...") && drawn("P"), "one of the album's: offered");
        press('P');
        play(0.1);
        check(logged("wallpaper window: photo imported:01 landscape.jpg (opened with P)"), "P opens the window on its file");
        uint32_t cw = 0, ch = 0;
        const auto canvas_size = core<int (*)(uint32_t*, uint32_t*)>("fake_canvas_size");
        check(play_until([&] { return canvas_size(&cw, &ch) != 0; }) >= 0 && cw == 1024 && ch == 576 && quarters_are(0, cw, ch),
              "the picture in the window: all of it, 1024x576");
        play(0.1);
        check(drawn("Wallpaper") && drawn("01 landscape.jpg"), "and its file's name");
        const int sets = wallpaper_sets();
        press(VK_SPACE);
        check(play_until([&] { return wallpaper_sets() > sets; }) >= 0 && wallpaper() == key_for("framedvi_a"), "Space sets it");
        check(size_is(key_for("framedvi_a"), 691, 1080) && quarters_are(key_for("framedvi_a"), 691, 1080),
              "cut from the file itself: 691x1080 of 1920x1080, its middle");
        check(read_text(state_path()).find("current=imported:01 landscape.jpg\r\n") != std::string::npos &&
                  last_tip() == "Wallpaper: 01 landscape.jpg",
              "state.ini keeps it, and the tip names it");
        play(0.2);
        check(core<int (*)()>("fake_canvases")() == 0, "the window is closed");
        // The window goes with its picture.
        press('P');
        play(0.1);
        open_picture(w, pic(2));
        play(0.5);
        check(logged("wallpaper window closed (its photo is no longer open)"), "another picture opened: the window closes");
        const size_t second = line_count();
        press('P');
        play(0.1);
        check(logged("photo imported:02 kuva \xC3\xA4.png (opened", second), "and P opens it on that one");
        press(VK_ESCAPE);
        play(0.1);
        check(logged("wallpaper window closed (cancelled)", second), "Esc closes it");
        // A photo of the Camera app still works, in the same Gallery.
        const size_t camera_at = line_count();
        open_picture(w, 0, joaat("gallery_app_5001"));
        play(0.4);
        press('P');
        play(0.1);
        check(logged("wallpaper window: photo camera:5001 (opened", camera_at), "a camera photo: as before");
        press(VK_SPACE);
        check(play_until([&] { return wallpaper() == key_for("framedvi_b"); }) >= 0, "and set");
        // The picture's file gone since the folder was read.
        stop();
        CopyFileA((many + "\\p1.png").c_str(), (live_folder + "\\gone soon.png").c_str(), FALSE);
        start(live_folder);
        check(wait_logged("1 picture(s) read") && ready(1), "a folder with one picture");
        DeleteFileA((live_folder + "\\gone soon.png").c_str());
        open_picture(w, pic(1));
        play(0.4);
        press('P');
        check(wait_logged("the wallpaper window could not read 'imported:gone soon.png': the file is not there, 0x"),
              "its file deleted meanwhile: the window says it can't be read");
        play(0.1);
        check(drawn("This photo could not be read"), "in its place in the window");
        press(VK_ESCAPE);
        play(0.1);
        stop();
    }

    // 4. The last run's picture, from its file; every way up, every corner.
    {
        std::printf("-- 4. set again at the next start\n");
        struct Corner {
            const char* file;
            double x, y;
            int r, g, b;
        } corners[] = {{"o6.jpg", -1, -1, 220, 40, 40}, {"o6.jpg", 1, -1, 40, 200, 60}, {"o6.jpg", -1, 1, 40, 60, 220},
                       {"o6.jpg", 1, 1, 230, 210, 40},  {"o5.jpg", 1, -1, 40, 200, 60}, {"o7.jpg", -1, 1, 40, 60, 220},
                       {"o8.jpg", 1, -1, 40, 200, 60},  {"o3.jpg", -1, 1, 40, 60, 220}, {"p phone.jpg", 1, 1, 230, 210, 40}};
        for (const Corner& c : corners) {
            char state[200];
            std::snprintf(state, sizeof state, "current=imported:%s\r\nzoom=3.000\r\nx=%.3f\r\ny=%.3f\r\n", c.file, c.x, c.y);
            start(orient, state);
            const int sets = wallpaper_sets();
            phone(true);
            const std::string what = std::string(c.file) + ", a corner of it: the right one";
            const bool set = play_until([&] { return wallpaper_sets() > sets; }) >= 0;
            const uint64_t key = key_for("framedvi_a");
            const bool phone_photo = c.file[0] == 'p';
            const uint32_t pw = phone_photo ? 819 : 128, ph = phone_photo ? 1280 : 200;
            check(set && wallpaper() == key && size_is(key, pw, ph) && colour_is(key, 5, 5, c.r, c.g, c.b, 30) &&
                      colour_is(key, pw - 5, ph - 5, c.r, c.g, c.b, 30) && logged(", set again from the last run"),
                  what.c_str());
            stop();
        }
        start(orient, "current=imported:not there.jpg\r\n");
        phone(true);
        play(1);
        check(logged("'imported:not there.jpg' is gone; the phone keeps its own wallpaper"), "a file that is gone: the phone's own");
        stop();
        start(orient, "current=imported:o1.jpg\r\n", false);
        const int sets = wallpaper_sets();
        phone(true);
        check(play_until([&] { return wallpaper_sets() > sets; }) >= 0 && logged("Imported Photos: off (imported_photos)"),
              "the album off: a wallpaper set from it stays");
        stop();
    }

    // 5. Every kind of picture file, as thumbnail and as wallpaper.
    {
        std::printf("-- 5. every kind of picture\n");
        const std::vector<std::string> all = {"a.bmp", "b.gif", "c.tif", "d.webp", "e alpha.png", "f 16bit.png", "g gray.jpg",
                                              "h cmyk.jpg", "i huge.jpg", "j tiny.png", "k panorama.png", "l tall.png",
                                              "m video.gif", "n page.jpg"};
        newest_first(formats, all);
        start(formats);
        wait_logged(" picture(s) read in ");
        const bool webp = !logged("d.webp (");
        std::printf("  (WebP: %s)\n", webp ? "Windows has its decoder" : "no decoder here");
        check(logged("m video.gif (a video (MP4), not a picture)") && logged("n page.jpg (a web page, not a picture)"),
              "says which files are a video or a web page under a picture's name");
        const int count = webp ? 12 : 11;
        check(ready(count) && open_gallery(w, label).size() == static_cast<size_t>(count), "all the others are in the album");
        int n = 0;
        for (const std::string& name : all) {
            if (name[0] >= 'm' || (name[0] == 'd' && !webp))
                continue;
            ++n;
            uint32_t tw = 0, th = 0;
            core<int (*)(uint64_t, uint32_t*, uint32_t*)>("fake_size")(pic(n), &tw, &th);
            open_picture(w, pic(n));
            play(0.4);
            const int sets = wallpaper_sets();
            press('P');
            play(0.1);
            press(VK_SPACE);
            const bool set = play_until([&] { return wallpaper_sets() > sets; }) >= 0;
            uint32_t ww = 0, wh = 0;
            core<int (*)(uint64_t, uint32_t*, uint32_t*)>("fake_size")(wallpaper(), &ww, &wh);
            // The middle of both a little to the left and up: the same colour.
            const uint32_t a = pixel(pic(n), tw / 2 - (tw > 8 ? 2 : 0), th / 2 - (th > 8 ? 2 : 0));
            const uint32_t b = pixel(wallpaper(), ww / 2 - (ww > 8 ? 2 : 0), wh / 2 - (wh > 8 ? 2 : 0));
            int off = 0;
            for (int s = 8; s <= 24; s += 8)
                off = std::max(off, std::abs(static_cast<int>((a >> s) & 0xFF) - static_cast<int>((b >> s) & 0xFF)));
            std::printf("  (%s: %ux%u in the album, %ux%u as wallpaper, colours %08X %08X)\n", name.c_str(), tw, th, ww, wh, a, b);
            const std::string what = name + ": the same picture as wallpaper, solid";
            check(set && tw && ww && off <= 40 && (b & 0xFF) == 255, what.c_str());
            if (name[0] == 'e')
                check((pixel(pic(n), 5, 5) & 0xFF) == 0 && colour_is(wallpaper(), 3, 3, 0, 0, 0, 2),
                      "see-through in the album, black in the wallpaper");
        }
        stop();
        std::printf("-- the eight ways up\n");
        start(orient);
        check(wait_logged("9 picture(s) read") && ready(9), "nine pictures");
        for (int o = 1; o <= 9; ++o) {
            const uint32_t tw = o < 9 ? 400 : 768, th = o < 9 ? 200 : 1024;
            open_picture(w, pic(o));
            play(0.4);
            const int sets = wallpaper_sets();
            press('P');
            uint32_t cw = 0, ch = 0;
            const auto canvas_size = core<int (*)(uint32_t*, uint32_t*)>("fake_canvas_size");
            const bool shown = play_until([&] { return canvas_size(&cw, &ch) != 0; }) >= 0 && quarters_are(0, cw, ch);
            press(VK_SPACE);
            const bool set = play_until([&] { return wallpaper_sets() > sets; }) >= 0;
            play(0.1);
            const std::string what = "orientation " + std::to_string(o) + (o == 9 ? " (a phone's 12 megapixels)" : "") +
                                     ": upright in the album, in the window and as wallpaper";
            check(size_is(pic(o), tw, th) && quarters_are(pic(o), tw, th) && shown && set &&
                      size_is(wallpaper(), o < 9 ? 128 : 819, o < 9 ? 200 : 1280) &&
                      quarters_are(wallpaper(), o < 9 ? 128 : 819, o < 9 ? 200 : 1280),
                  what.c_str());
        }
        stop();
    }

    // 6. More pictures than the album holds: the newest; VISE's room.
    {
        std::printf("-- 6. more pictures than it holds\n");
        room(64);
        start(many);
        fill_others(6);
        check(wait_logged("48 picture(s) read in ") && logged(", the newest of 60 (the album holds 48)"), "the 48 newest of 60");
        phone(true);
        const double took = play_until([&] { return logged("48 picture(s) ready"); });
        std::printf("  (48 pictures in %.2f s of play)\n", took);
        check(took >= 0 && took < 2.5, "handed over within 2.5 s of play");
        play(0.3);
        const auto keys = open_gallery(w, label);
        check(keys.size() == 48 && keys.front() == pic(1) && keys.back() == pic(48) && colour_is(pic(1), 10, 10, 4, 100, 251, 1) &&
                  colour_is(pic(2), 10, 10, 8, 100, 247, 1) && colour_is(pic(48), 10, 10, 192, 100, 63, 1),
              "newest first");
        stop();
        // Copied in together, in any order and a few seconds apart: as Explorer sorts their names.
        for (size_t i = 0; i < p_names.size(); ++i)
            set_age(many + "\\" + p_names[(i * 37) % p_names.size()], 100 - static_cast<double>(i) * 0.05);
        // One copied in now, written long ago: the newest.
        set_age(many + "\\p55.png", 1, 500000);
        start(many);
        wait_logged("48 picture(s) read in ");
        fill_others(10);
        check(ready(47) && logged("; VISE has no room for the other 1 (every mod's pictures share it)"),
              "10 pictures of other mods: 47, so 7 places stay free (4 for others, 3 for FramedVI's own)");
        play(1.5);
        check(live() == 57 && colour_is(pic(1), 10, 10, 220, 100, 35, 1) && colour_is(pic(2), 10, 10, 4, 100, 251, 1) &&
                  colour_is(pic(3), 10, 10, 8, 100, 247, 1) && colour_is(pic(11), 10, 10, 40, 100, 215, 1),
              "one copied in just now first, then p1, p2, ..., p10 (they came together)");
        stop();
        newest_first(many, p_names);
        room(16);
        start(many);
        fill_others(10);
        phone(true);
        check(wait_logged("no album: VISE has no room for its pictures (every mod's share it)"), "VISE 0.9.1's 16 places, 10 taken: no album");
        play(1.5);
        check(live() == 10 && open_gallery(w, label).empty(), "and the 6 others stay free");
        stop();
        start(many);
        fill_others(5);
        wait_logged("48 picture(s) read in ");
        check(ready(4) && open_gallery(w, label).size() == 4, "5 taken: 4 pictures");
        stop();
        room(-1);
        start(album);
        wait_logged("3 picture(s) read");
        busy_rgba(20);
        phone(true);
        const double waited = play_until([&] { return logged("3 picture(s) ready"); });
        std::printf("  (in after %.2f s of play)\n", waited);
        check(waited > 9 && waited < 12, "VISE not ready for 10 s: asked twice a second, then handed over");
        busy_rgba(0);
        stop();
    }

    // 7. The folder changes while the game runs.
    {
        std::printf("-- 7. pictures come and go\n");
        const auto put_in = [&](int n, double minutes) {
            const std::string to = live_folder + "\\p" + std::to_string(n) + ".png";
            CopyFileA((many + "\\p" + std::to_string(n) + ".png").c_str(), to.c_str(), FALSE);
            set_age(to, minutes);
        };
        const auto take_out = [&](int n) { DeleteFileA((live_folder + "\\p" + std::to_string(n) + ".png").c_str()); };
        put_in(1, 30);
        put_in(2, 31);
        put_in(3, 32);
        start(live_folder);
        check(wait_logged("3 picture(s) read") && ready(3) && open_gallery(w, label).size() == 3, "three pictures");
        size_t at = line_count();
        put_in(4, 1);
        const int calls = rgba_calls();
        for (int i = 0; i < 100; ++i) {
            play(0.05);
            Sleep(1);
        }
        check(!logged("read in", at) && rgba_calls() == calls, "one more while the phone is out: nothing moves under the player");
        phone(false);
        check(wait_logged("4 picture(s) read in", at) && wait_logged("4 picture(s) ready", at), "the phone away: read again and handed over");
        phone(true);
        play(0.3);
        auto keys = open_gallery(w, label);
        check(keys.size() == 4 && colour_is(keys[0], 10, 10, 16, 100, 239, 1) && colour_is(keys[1], 10, 10, 4, 100, 251, 1),
              "the new picture is first");
        open_picture(w, keys[0]);
        play(0.4);
        press('P');
        play(0.1);
        check(logged("wallpaper window: photo imported:p4.png", at), "and the window opens on its file");
        press(VK_ESCAPE);
        play(0.1);
        close_picture(w);
        at = line_count();
        take_out(4);
        take_out(1);
        phone(false);
        check(wait_logged("2 picture(s) read in", at) && wait_logged("2 picture(s) ready", at), "two deleted: two left");
        play(3);
        phone(true);
        play(0.3);
        keys = open_gallery(w, label);
        check(keys.size() == 2 && live() == 2 && colour_is(keys[0], 10, 10, 8, 100, 247, 1), "in the album and in VISE");
        at = line_count();
        for (int i = 0; i < 3; ++i) {
            phone(false);
            play(3);
            Sleep(20);
            phone(true);
            play(1);
        }
        check(!logged("read in", at), "nothing changed: not read again");
        take_out(2);
        take_out(3);
        phone(false);
        check(wait_logged("no album: ", at) && logged("0 picture(s) read", at), "all deleted: no album");
        play(3);
        phone(true);
        play(0.3);
        check(open_gallery(w, label).empty() && live() == 0, "nor pictures in VISE");
        at = line_count();
        put_in(5, 1);
        phone(false);
        check(wait_logged("1 picture(s) ready", at), "one put in again: read, and ready");
        phone(true);
        play(0.3);
        check(open_gallery(w, label).size() == 1, "and the album is back");
        stop();
        take_out(5);
        // A folder that is not there, and then is.
        const std::string later = g_scratch + "\\later";
        start(later);
        check(wait_logged("no album: ") && logged("later: the folder is not there"), "a folder that is not there: says so");
        check(GetFileAttributesA(later.c_str()) == INVALID_FILE_ATTRIBUTES, "and does not make one the settings name");
        for (int i = 0; i < 3; ++i) {
            phone(true);
            play(0.5);
            phone(false);
            play(0.5);
            Sleep(30);
        }
        play(0.5);
        check(count_logged("the folder is not there") == 1, "said once");
        CreateDirectoryA(later.c_str(), nullptr);
        CopyFileA((many + "\\p7.png").c_str(), (later + "\\p7.png").c_str(), FALSE);
        phone(true);
        play(0.5);
        phone(false);
        check(wait_logged("1 picture(s) read"), "made since: found when the phone is put away");
        check(ready(1) && open_gallery(w, label).size() == 1, "and the album is there");
        stop();
        DeleteFileA((later + "\\p7.png").c_str());
        RemoveDirectoryA(later.c_str());
    }

    // 8. The album switched off and on while the game runs.
    {
        std::printf("-- 8. off and on\n");
        start(album);
        wait_logged("3 picture(s) read");
        ready(3);
        const auto write_again = [&](const std::string& folder, bool on) {
            Sleep(30);   // another time of the file
            write_ini(folder, on);
        };
        size_t at = line_count();
        write_again(album, false);
        check(wait_logged("Imported Photos: off", at) && open_gallery(w, label).empty(), "switched off: no album from then on");
        check(live() == 3, "its pictures stay while the phone is out");
        phone(false);
        play(3);
        check(live() == 0 && logged("3 picture(s) given back to VISE", at), "and go back once it is away");
        at = line_count();
        write_again(album, true);
        check(wait_logged("Imported Photos: on, pictures from", at) && wait_logged("3 picture(s) read", at), "on again: the folder read again");
        check(ready(3, at) && open_gallery(w, label).size() == 3, "and the album is back");
        at = line_count();
        write_again(orient, true);
        check(wait_logged("orient: 9 picture(s) read", at), "another folder: read");
        phone(false);
        check(wait_logged("9 picture(s) ready", at), "handed over once the phone is away");
        phone(true);
        play(0.3);
        check(open_gallery(w, label).size() == 9, "nine pictures now");
        stop();
        start(album, {}, false);
        phone(true);
        play(1);
        check(g_hooks_live == 0 && !logged("read in") && live() == 0 && open_gallery(w, label).empty(),
              "off at the start: nothing hooked, read or added");
        at = line_count();
        write_again(album, true);
        check(wait_logged("3 picture(s) read", at) && g_hooks_live == 1, "switched on while the game runs: hooked, and read");
        check(ready(3, at) && open_gallery(w, label).size() == 3, "and the album is there");
        stop();
        check(g_hooks_live == 0, "shutdown takes the hook off");
    }

    // 9. The game faults under the plugin's reading of the Gallery.
    {
        std::printf("-- 9. a fault\n");
        start(album);
        wait_logged("3 picture(s) read");
        ready(3);
        put_bytes(g_base + kResolve + 13, {0x0F, 0x0B});   // the resolver runs into an illegal instruction
        play(0.5);
        check(logged("a call into the game faulted while reading the Gallery app; setting from the Gallery is off") &&
                  logged("Imported Photos: no album in the rest of this run: a call into the game faulted"),
              "a fault while reading the Gallery: it and the album are off");
        check(open_gallery(w, label).empty(), "nothing is added any more");
        put_bytes(g_base + kResolve + 13, {0x48, 0xB8});
        stop();
    }

    std::printf("\n%s (%d failed)\n", g_failures ? "FAILED" : "all passed", g_failures);
    timeEndPeriod(1);
    return g_failures ? 1 : 0;
}
