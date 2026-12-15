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

#include "types/dice.hpp"
#include "types/enum.hpp"
#include <cstdint>
#include <optional>
#include <vector>

namespace Sorcery {

class Reward {

	public:
		// These are definitions, not rolled rewards. Rolls happen during reward resolution.
		struct GoldFormula {
				Dice dice{};
				unsigned int multiplier{1};
				unsigned int factor{1};
		};

		struct ItemRoll {
				unsigned int chance{};		// Percentage, 0-100; each entry is independent
				Enums::Items::TypeID min{}; // Inclusive
				Enums::Items::TypeID max{}; // Inclusive
		};

		Reward() = default;

		// Accessors
		[[nodiscard]] auto get_id() const -> unsigned int;
		[[nodiscard]] auto has_chest() const -> bool;
		[[nodiscard]] auto is_special() const -> bool;
		[[nodiscard]] auto get_trap_mask() const -> std::uint8_t;
		[[nodiscard]] auto get_gold() const -> const std::optional<GoldFormula> &;
		[[nodiscard]] auto get_item_rolls() const -> const std::vector<ItemRoll> &;

		// Configuration (used by RewardStore)
		auto set_id(unsigned int value) -> void;
		auto set_chest(bool value) -> void;
		auto set_special(bool value) -> void;
		auto set_trap_mask(std::uint8_t value) -> void;
		auto set_gold(GoldFormula value) -> void;
		auto clear_gold() -> void;
		auto add_item_roll(ItemRoll value) -> void;
		auto clear_item_rolls() -> void;

	private:
		unsigned int _id{};
		bool _chest{};
		bool _special{};
		std::uint8_t _trap_mask{};
		std::optional<GoldFormula> _gold{};
		std::vector<ItemRoll> _item_rolls{};
};

}
