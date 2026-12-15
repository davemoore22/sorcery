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

#include "types/item/reward.hpp"
#include <utility>

// Accessors

auto Sorcery::Reward::get_id() const -> unsigned int {

	return _id;
}

auto Sorcery::Reward::has_chest() const -> bool {

	return _chest;
}

auto Sorcery::Reward::is_special() const -> bool {

	return _special;
}

auto Sorcery::Reward::get_trap_mask() const -> std::uint8_t {

	return _trap_mask;
}

auto Sorcery::Reward::get_gold() const -> const std::optional<GoldFormula> & {

	return _gold;
}

auto Sorcery::Reward::get_item_rolls() const -> const std::vector<ItemRoll> & {

	return _item_rolls;
}

// Configuration

auto Sorcery::Reward::set_id(const unsigned int value) -> void {

	_id = value;
}

auto Sorcery::Reward::set_chest(const bool value) -> void {

	_chest = value;
}

auto Sorcery::Reward::set_special(const bool value) -> void {

	_special = value;
}

auto Sorcery::Reward::set_trap_mask(const std::uint8_t value) -> void {

	_trap_mask = value;
}

auto Sorcery::Reward::set_gold(GoldFormula value) -> void {

	_gold = std::move(value);
}

auto Sorcery::Reward::clear_gold() -> void {

	_gold.reset();
}

auto Sorcery::Reward::add_item_roll(const ItemRoll value) -> void {

	_item_rolls.push_back(value);
}

auto Sorcery::Reward::clear_item_rolls() -> void {

	_item_rolls.clear();
}