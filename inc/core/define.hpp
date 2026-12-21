// Copyright (C) 2026 Dave Moore
//
// This file is part of Sorcery.
//
// Sorcery is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 2 of the License, or (at your option) any later
// version.
//
// Sorcery is distributed in the hope that it will be useful, but WITHOUT ANY
// WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR
// A PARTICULAR PURPOSE.  See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// Sorcery.  If not, see <http://www.gnu.org/licenses/>.
//
// If you modify this program, or any covered work, by linking or combining
// it with the libraries referred to in README (or a modified version of
// said libraries), containing parts covered by the terms of said libraries,
// the licensors of this program grant you additional permission to convey
// the resulting work.

#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <string>
#include <string_view>

namespace Sorcery {

using namespace std::string_view_literals;
using namespace std::string_literals;

// Timed Settings (Milliseconds)
inline constexpr auto DELAY_TSLEEP{500u};
inline constexpr auto WALLPAPER_INTERVAL{30000u};
inline constexpr auto DELAY_ATTRACT{5000u};

// Graphics Data
inline constexpr auto CONTROLS_TILE_ROW_COUNT{10u};
inline constexpr auto CREATURE_TILE_ROW_COUNT{20u};
inline constexpr auto ICONS_TILE_ROW_COUNT{15u};
inline constexpr auto EVENTS_TILE_ROW_COUNT{10u};
inline constexpr auto ITEM_TILE_ROW_COUNT{15u};
inline constexpr auto MAP_TILE_ROW_COUNT{10u};
inline constexpr auto BACKGROUNDS_TILE_ROW_COUNT{15u};

// Binary F9/F10 quicksaves are independent of the JSON saved-game version; define a magic header and version for the
// quicksave binary format. The quicksave binary format is not intended to be compatible with any other save format, and
// is not intended to be human-readable or editable. It is intended to be a fast and efficient way to save and load the
// game state, and is not intended to be a long-term storage format.
inline constexpr std::array<char, 8> SAVE_STATE_MAGIC{'S', 'O', 'R', 'C', 'E', 'R', 'Y', '\0'};
inline constexpr std::uint32_t SAVE_STATE_VERSION{2u};

// Window Data
#define WINDOW_LAYER_BG "##layer_bg"
#define WINDOW_LAYER_FRAMES "##layer_frames"
#define WINDOW_LAYER_VIEW "##layer_view"
#define WINDOW_LAYER_IMAGES "##layer_images"
#define WINDOW_LAYER_TEXTS "##layer_texts"
#define WINDOW_LAYER_MENUS "##layer_menu"

// Icon Data
#define ICON_HOURGLASS 59
#define ICON_BUFF_LIGHT 78
#define ICON_BUFF_EXTRA_LIGHT 75
#define ICON_BUFF_SHIELD 76
#define ICON_BUFF_KNOWLEDGE 77
#define ICON_LEVITATE 79
#define ICON_CURSOR 91
#define ICON_COMPASS_NORTH 92
#define ICON_COMPASS_SOUTH 93
#define ICON_COMPASS_EAST 94
#define ICON_COMPASS_WEST 95
#define ICON_CAMP 54
#define ICON_PARTY 62
#define ICON_CAST 63
#define ICON_USE 64
#define ICON_OPTIONS 67
#define ICON_MAP 73
#define ICON_LOOK 60
#define ICON_SAVE_AND_QUIT 69
#define ICON_MUSIC_ON 104
#define ICON_MUSIC_OFF 105
#define ICON_SOUND_ON 106
#define ICON_SOUND_OFF 107

// Expedition Mode
inline constexpr auto EXPEDITION_START{1};
inline constexpr auto EXPEDITION_RESTART{2};
inline constexpr auto EXPEDITION_GOTO{16};
};
