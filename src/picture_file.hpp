// Picture files, read with Windows' own decoders (WIC): which way up they are,
// their pixels as 32-bit colour, and what is wrong with a file Windows can't
// read. For the wallpaper (framedvi.cpp) and the Imported Photos album
// (imported_photos.cpp).
#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <propidl.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace picture_file {

using Microsoft::WRL::ComPtr;

// ------------------------------------------------------- which way up ----
// A phone's or a camera's photo is often stored lying on its side, with a
// note (its EXIF orientation, 1 to 8) of how to turn it.

// The orientation a picture's file gives (1: stored upright).
inline uint16_t orientation(IWICBitmapFrameDecode* frame)
{
    ComPtr<IWICMetadataQueryReader> query;
    if (!frame || FAILED(frame->GetMetadataQueryReader(&query)) || !query)
        return 1;
    // JPEG's EXIF, then TIFF's; WIC's photo policy last.
    static const wchar_t* const kNames[] = {L"/app1/ifd/{ushort=274}", L"/ifd/{ushort=274}",
                                            L"System.Photo.Orientation"};
    for (const wchar_t* name : kNames) {
        PROPVARIANT value;
        PropVariantInit(&value);
        uint32_t o = 0;
        if (SUCCEEDED(query->GetMetadataByName(name, &value))) {
            if (value.vt == VT_UI2)
                o = value.uiVal;
            else if (value.vt == VT_UI4)
                o = value.ulVal;
            else if (value.vt == VT_I2)
                o = static_cast<uint32_t>(value.iVal);
            else if (value.vt == VT_I4)
                o = static_cast<uint32_t>(value.lVal);
        }
        PropVariantClear(&value);
        if (o >= 1 && o <= 8)
            return static_cast<uint16_t>(o);
    }
    return 1;
}

// Whether a picture of that orientation lies on its side in its file (its
// width there is its height upright).
inline bool on_its_side(uint16_t orientation)
{
    return orientation >= 5 && orientation <= 8;
}

struct Area {
    int x = 0, y = 0, w = 0, h = 0;
};

// Where the area `a` of the upright picture (w x h) lies in its file.
inline Area area_in_file(const Area& a, int w, int h, uint16_t orientation)
{
    const int right = w - a.x - a.w, below = h - a.y - a.h;
    switch (orientation) {
    case 2: return {right, a.y, a.w, a.h};
    case 3: return {right, below, a.w, a.h};
    case 4: return {a.x, below, a.w, a.h};
    case 5: return {a.y, a.x, a.h, a.w};
    case 6: return {a.y, right, a.h, a.w};
    case 7: return {below, right, a.h, a.w};
    case 8: return {below, a.x, a.h, a.w};
    default: return a;
    }
}

// Turns tight 32-bit pixels, as they lie in the file, into the upright
// picture of w x h. (In memory: WIC's own turning reads its source out of
// order, and a JPEG read that way is decoded again and again.)
inline void turn_upright(std::vector<uint8_t>& pixels, uint32_t w, uint32_t h, uint16_t orientation)
{
    const std::size_t count = static_cast<std::size_t>(w) * h;
    if (orientation < 2 || orientation > 8 || count == 0 || pixels.size() != count * 4)
        return;
    // Upright pixel x, y is the file's pixel at first + x * across + y * down.
    const std::ptrdiff_t W = w, H = h;
    std::ptrdiff_t first = 0, across = 1, down = W;
    switch (orientation) {
    case 2: first = W - 1, across = -1, down = W; break;
    case 3: first = W * H - 1, across = -1, down = -W; break;
    case 4: first = (H - 1) * W, across = 1, down = -W; break;
    case 5: first = 0, across = H, down = 1; break;
    case 6: first = (W - 1) * H, across = -H, down = 1; break;
    case 7: first = W * H - 1, across = -H, down = -1; break;
    default: first = H - 1, across = H, down = -1; break;   // 8
    }
    std::vector<uint8_t> turned(pixels.size());
    for (std::ptrdiff_t y = 0; y < H; ++y) {
        std::ptrdiff_t from = first + y * down;
        uint8_t* to = turned.data() + static_cast<std::size_t>(y * W) * 4;
        for (std::ptrdiff_t x = 0; x < W; ++x, from += across, to += 4)
            std::memcpy(to, pixels.data() + static_cast<std::size_t>(from) * 4, 4);
    }
    pixels.swap(turned);
}

// ------------------------------------------------------------- colours ----

// `source` as 32-bit colour, whatever its file holds: RGBA, or BGRA
// (`swapped`) where Windows has no direct way to RGBA. `premultiplied`:
// each colour times its alpha, which is the picture over black.
inline HRESULT as_32bit(IWICImagingFactory* factory, IWICBitmapSource* source, bool premultiplied,
                        ComPtr<IWICBitmapSource>& out, bool& swapped)
{
    HRESULT hr = E_FAIL;
    for (const bool bgra : {false, true}) {
        ComPtr<IWICFormatConverter> converter;
        hr = factory->CreateFormatConverter(&converter);
        if (FAILED(hr))
            return hr;
        const WICPixelFormatGUID& format =
            premultiplied ? (bgra ? GUID_WICPixelFormat32bppPBGRA : GUID_WICPixelFormat32bppPRGBA)
                          : (bgra ? GUID_WICPixelFormat32bppBGRA : GUID_WICPixelFormat32bppRGBA);
        hr = converter->Initialize(source, format, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
        if (SUCCEEDED(hr)) {
            out = converter;
            swapped = bgra;
            return hr;
        }
    }
    return hr;
}

// Red and blue of tight 32-bit pixels swapped.
inline void swap_red_blue(std::vector<uint8_t>& pixels)
{
    for (std::size_t i = 0; i + 3 < pixels.size(); i += 4)
        std::swap(pixels[i], pixels[i + 2]);
}

// ------------------------------------------------- files it can't read ----

// What a file no decoder takes really is, from its first bytes: a video or
// a web page is often saved under a picture's name (a "GIF" from the web may
// be an MP4), and some kinds of picture need a decoder from the Microsoft
// Store. Null: not known.
inline const char* what_it_is(const std::wstring& path)
{
    const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                    nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return nullptr;
    char head[256] = {};
    DWORD got = 0;
    const BOOL read = ReadFile(file, head, sizeof head - 1, &got, nullptr);
    CloseHandle(file);
    if (!read || got < 12)
        return nullptr;
    if (std::memcmp(head + 4, "ftyp", 4) == 0) {
        const std::string brand(head + 8, 4);
        if (brand == "avif" || brand == "avis")
            return "an AVIF picture, and Windows has no decoder for it (the Microsoft Store's AV1 Video Extension adds one)";
        if (brand == "heic" || brand == "heix" || brand == "hevc" || brand == "hevx" || brand == "heim" ||
            brand == "heis" || brand == "mif1" || brand == "msf1")
            return "a HEIF picture, and Windows has no decoder for it (the Microsoft Store's HEIF Image Extensions add one)";
        return "a video (MP4), not a picture";
    }
    if (std::memcmp(head, "RIFF", 4) == 0 && std::memcmp(head + 8, "WEBP", 4) == 0)
        return "a WebP picture, and Windows has no decoder for it (the Microsoft Store's WebP Image Extensions add one)";
    if (std::memcmp(head, "\x1A\x45\xDF\xA3", 4) == 0)
        return "a video (WebM), not a picture";
    std::string text(head, got);
    for (char& c : text)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (text.find("<html") != std::string::npos || text.find("<!doctype html") != std::string::npos)
        return "a web page, not a picture";
    return nullptr;
}

// Why Windows could not read the picture file `path`, said plainly.
inline std::string why(HRESULT hr, const std::wstring& path)
{
    if (hr == WINCODEC_ERR_COMPONENTNOTFOUND) {
        if (const char* kind = what_it_is(path))
            return kind;
    }
    const char* what = nullptr;
    switch (hr) {
    // No decoder knows its first bytes, or one does and stops at the rest.
    case WINCODEC_ERR_COMPONENTNOTFOUND:
    case WINCODEC_ERR_UNKNOWNIMAGEFORMAT:
    case WINCODEC_ERR_BADHEADER:
    case WINCODEC_ERR_BADIMAGE:
    case WINCODEC_ERR_BADSTREAMDATA: what = "the file is damaged or not a picture"; break;
    case E_OUTOFMEMORY: what = "out of memory"; break;
    case HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND):
    case HRESULT_FROM_WIN32(ERROR_PATH_NOT_FOUND): what = "the file is not there"; break;
    case HRESULT_FROM_WIN32(ERROR_ACCESS_DENIED): what = "no access to the file"; break;
    case HRESULT_FROM_WIN32(ERROR_SHARING_VIOLATION): what = "the file is in use"; break;
    default: break;
    }
    char code[16];
    std::snprintf(code, sizeof code, "0x%08lX", static_cast<unsigned long>(hr));
    return std::string(what ? what : "Windows could not read it") + ", " + code;
}

} // namespace picture_file
