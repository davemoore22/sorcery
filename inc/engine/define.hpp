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

namespace Sorcery {

inline constexpr auto MAP_SIZE{20};

// Probability of one random dungeon encounter per movement/turn action.
// 10/1000 = 1%; 0 disables random encounters; 1000 forces one every eligible turn.
inline constexpr unsigned int RANDOM_ENCOUNTER_CHANCE_PER_THOUSAND{10u};
static_assert(RANDOM_ENCOUNTER_CHANCE_PER_THOUSAND <= 1000u);

inline constexpr auto MOVE_NONE{-1};
inline constexpr auto MOVE_TURN_AROUND{0};
inline constexpr auto MOVE_TURN_LEFT{1};
inline constexpr auto MOVE_TURN_RIGHT{2};
inline constexpr auto MOVE_FORWARD{3};
inline constexpr auto MOVE_BACKWARD{4};

inline constexpr auto RETURN_TO_TOWN{-5};

inline constexpr auto GRAVESTONE_GFX_ID{0};
inline constexpr auto CHEST_GFX_ID{4};

};