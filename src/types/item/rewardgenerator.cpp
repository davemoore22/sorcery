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

#include "game/rewardgenerator.hpp"
#include "core/random.hpp"
#include "resources/rewardstore.hpp"
#include "types/item/reward.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

[[nodiscard]] auto checked_multiply(const std::uint64_t lhs, const std::uint64_t rhs) -> std::uint64_t {

	if (rhs != 0 && lhs > std::numeric_limits<std::uint64_t>::max() / rhs)
		throw std::overflow_error{"Reward gold calculation overflow"};

	return lhs * rhs;
}

} // namespace

Sorcery::RewardGenerator::RewardGenerator(Random &random, const RewardStore &rewards)
	: _random{random},
	  _rewards{rewards} {}

// Dice::roll() currently repeats a single die result. Roll each gold die separately.
auto Sorcery::RewardGenerator::_roll_dice(const Dice &dice) -> std::uint64_t {

	std::int64_t total{dice.mod};

	for (auto i{0u}; i < dice.num; ++i)
		total += _random.get(1u, dice.dice);

	return static_cast<std::uint64_t>(std::max<std::int64_t>(0, total));
}

auto Sorcery::RewardGenerator::generate(const unsigned int reward_id, const unsigned int encounter_gold_multiplier)
	-> RewardResult {

	if (encounter_gold_multiplier == 0)
		throw std::invalid_argument{"Encounter gold multiplier must be positive"};

	const auto &reward{_rewards.get(reward_id)};
	RewardResult result{.reward_id = reward_id};

	if (const auto &gold{reward.get_gold()}; gold) {

		auto amount{_roll_dice(gold->dice)};
		amount = checked_multiply(amount, gold->multiplier);
		amount = checked_multiply(amount, gold->factor);
		result.gold = checked_multiply(amount, encounter_gold_multiplier);
	}

	for (const auto &slot : reward.get_item_rolls()) {

		// The percentage roll is independent for every slot, including 100% slots.
		if (_random.get(0u, 99u) >= slot.chance)
			continue;

		const auto min{static_cast<unsigned int>(std::to_underlying(slot.min))};
		const auto max{static_cast<unsigned int>(std::to_underlying(slot.max))};
		const auto item_id{_random.get(min, max)};

		// The store has already validated every TypeID in each range.
		result.items.push_back(static_cast<Enums::Items::TypeID>(item_id));
	}

	return result;
}
