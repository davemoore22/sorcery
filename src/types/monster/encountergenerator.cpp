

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

#include "types/monster/encountergenerator.hpp"

#include "resources/encounterstore.hpp"
#include "resources/monsterstore.hpp"
#include "types/monster/monstergroup.hpp"
#include "types/monster/monstertype.hpp"

#include <algorithm>
#include <random>

Sorcery::EncounterGenerator::EncounterGenerator(const MonsterStore &store, const EncounterStore &encounters)
	: _store{store},
	  _encounters{encounters} {}

auto Sorcery::EncounterGenerator::generate(int monster_id) -> Encounter {

	Encounter encounter{};

	constexpr int max_groups{4};

	for (auto group{0}; group < max_groups; ++group) {

		const auto type{_store.get(monster_id)};

		const auto count{std::max(1, type.get_group_size().roll())};

		encounter.add_group(MonsterGroup{type, static_cast<unsigned int>(count)});

		// Determine whether another group accompanies this one.
		const auto [partner_id, partner_chance]{type.get_partners()};

		if (partner_chance == 0)
			break;

		std::uniform_int_distribution<int> roll{1, 100};

		if (roll(_rng) > std::min(partner_chance, 100u))
			break;

		monster_id = static_cast<int>(partner_id);
	}

	return encounter;
}

auto Sorcery::EncounterGenerator::generate_for_depth(int depth) -> Encounter {

	/*	if (!_encounters.has(depth))
		return Encounter{};

	const auto &level{_encounters.get(depth)};

	std::uniform_int_distribution<int> table_roll{1, static_cast<int>(level.tables.size())};

	const auto table_index{table_roll(_rng) - 1};

	const auto &table{level.tables.at(static_cast<unsigned long>(table_index))};

	std::vector<EncounterRange> weighted_ranges{};

	for (const auto &range : table.ranges) {
		for (auto i{0u}; i < range.weight; ++i)
			weighted_ranges.push_back(range);
	}

	std::uniform_int_distribution<int> range_roll{1, static_cast<int>(weighted_ranges.size())};

	const auto range_index{range_roll(_rng) - 1};

	const auto &range{weighted_ranges.at(static_cast<unsigned long>(range_index))};

	std::uniform_int_distribution<int> monster_roll{range.from, range.to};

	const auto monster_id{monster_roll(_rng)};

	return generate(monster_id);
	*/
}