// The Imported Photos album (2.1.0): FramedVI's own album in the phone's
// Gallery, holding pictures of a folder on the PC. See imported_photos.cpp
// for how it works.
//
// FramedVI (framedvi.cpp) starts it, calls tick() at each of its ticks, and
// asks by_key() which file a picture open in the Gallery is; the wallpaper
// window then works on that file as on a photo of the Camera app.
#pragma once

#include <vise.h>
#include <vise/game_ui.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace imported {

// The most pictures the album holds: the newest of the folder. (VISE keeps
// 64 pictures for all mods, from VISE 0.9.5.)
constexpr uint32_t kMostPictures = 48;

// A picture file of the folder.
struct File {
    std::wstring name;       // its file name
    std::wstring path;
    uint64_t stamp = 0;      // when it came into the folder or was last written, the later one (100 ns ticks since 1601)
    uint32_t width = 0;      // its size, upright (0: not known)
    uint32_t height = 0;
};

using LogFn = void (*)(vise_log_level_t level, const std::string& text);

// The folder that `setting` (imported_folder) names: a relative path is taken
// from `mod_folder`, %NAMES% are the environment's, and quotes go. An empty
// one: "Imported Photos" in the player's Pictures folder. Gives back nothing
// when Windows doesn't say where that is.
std::wstring folder_for(const std::wstring& setting, const std::wstring& mod_folder);

// Whether `name` ends as a picture file does (.jpg, .png, .gif, .webp ...).
bool picture_name(const std::wstring& name);

// `path` for the log, with the player's own folder as %USERPROFILE%.
std::string shown_path(const std::wstring& path);

// Once, at the plugin's start. `base`: the game's image, checked to be the
// build FramedVI knows (0: it is not, and there is no album). `own`: `folder`
// is the player's Pictures\Imported Photos, made when it is not there.
// Returns what the log says of it.
std::string start(const vise_host_api_v1* host, uint64_t base, LogFn log, bool on, const std::wstring& folder,
                  bool own);

// The settings changed while the game runs (the tick's thread).
void set(bool on, const std::wstring& folder, bool own);

// At every tick. `ui`: the Gallery's UI object while the phone is out (0: not
// there); `own_slots`: the pictures FramedVI itself may still ask VISE for,
// kept free as other mods' room is.
void tick(const vise_gameui_api_v1& api, double dt, bool phone_out, uint64_t ui, uint32_t own_slots);

// The file of the album's picture with this key of VISE's (null: not one of
// the album's). The tick's thread; good until its next tick.
const File* by_key(uint64_t key);

// A picture file of the folder by its name (none: not there now).
std::optional<File> find(const std::wstring& name);

// FramedVI can't read the Gallery any more in this run: no album either.
void give_up(const char* why);

void stop();

} // namespace imported
