// The game's memory, read and written guarded: an address that can't be read
// (or written) answers false, and the game goes on.
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace game {

inline bool plausible(uint64_t a)
{
    return a >= 0x10000 && a < 0x0000800000000000ull;
}

inline bool rd(uint64_t a, void* to, std::size_t n)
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

// The value there (0 when it can't be read).
template <typename T>
T rv(uint64_t a)
{
    T v{};
    rd(a, v);
    return v;
}

inline bool wr(uint64_t a, const void* from, std::size_t n)
{
    if (!plausible(a))
        return false;
    __try {
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(a)), from, n);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

template <typename T>
bool wr(uint64_t a, T v)
{
    return wr(a, &v, sizeof v);
}

} // namespace game
