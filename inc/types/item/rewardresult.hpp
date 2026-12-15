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

#include "types/enum.hpp"
#include <cstdint>
#include <vector>

namespace Sorcery {

// Rolled treasure that has not yet been awarded to the party.
struct RewardResult {
    unsigned int reward_id{};
    std::uint64_t gold{};
    std::vector<Enums::Items::TypeID> items{};
};

// One item awarded to a particular party member.
struct RewardAwardedItem {
	unsigned int character_id{};
	Enums::Items::TypeID item_id{};
};

// Report from awarding an already-generated reward to the party.
struct RewardAwardResult {
	std::uint64_t gold_per_character{};
	std::uint64_t gold_awarded{};
	unsigned int gold_recipients{};
	std::vector<RewardAwardedItem> items_awarded{};
	std::vector<Enums::Items::TypeID> items_lost{};
};

} // namespace Sorcery
