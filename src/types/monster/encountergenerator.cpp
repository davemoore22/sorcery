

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
#include <vector>

Sorcery::EncounterGenerator::EncounterGenerator(const MonsterStore &monsters, const EncounterStore &encounters)
	: _monsters{monsters},
	  _encounters{encounters} {}

auto Sorcery::EncounterGenerator::generate(int monster_id, const unsigned int max_groups,
										   const unsigned int max_monsters_per_group) -> Encounter {

	Encounter encounter{};

	for (auto group{0u}; group < max_groups; ++group) {

		const auto type{_monsters.get(monster_id)};

		const auto count{std::clamp(type.get_group_size().roll(), 1, static_cast<int>(max_monsters_per_group))};

		encounter.add_group(MonsterGroup{type, static_cast<unsigned int>(count)});

		const auto [partner_id, partner_chance]{type.get_partners()};

		if (partner_chance == 0)
			break;

		std::uniform_int_distribution<unsigned int> roll{1, 100};

		if (roll(_rng) > std::min(partner_chance, 100u))
			break;

		monster_id = static_cast<int>(partner_id);
	}

	return encounter;
}

auto Sorcery::EncounterGenerator::generate_for_depth(const int depth) -> Encounter {

	const auto &level{_encounters.get(depth)};

	// Select one of the three encounter tables.
	std::vector<unsigned int> table_weights{};

	table_weights.reserve(level.tables.size());

	for (const auto &table : level.tables)
		table_weights.emplace_back(table.weight);

	std::discrete_distribution<std::size_t> table_dist{table_weights.begin(), table_weights.end()};

	const auto &table{level.tables.at(table_dist(_rng))};

	// Select a weighted monster-ID range.
	std::vector<unsigned int> range_weights{};

	range_weights.reserve(table.ranges.size());

	for (const auto &range : table.ranges)
		range_weights.emplace_back(range.weight);

	std::discrete_distribution<std::size_t> range_dist{range_weights.begin(), range_weights.end()};

	const auto &range{table.ranges.at(range_dist(_rng))};

	// Select a monster uniformly within that range.
	std::uniform_int_distribution<int> monster_dist{range.from, range.to};

	const auto monster_id{monster_dist(_rng)};

	// Existing generator handles group sizes and companions.
	return generate(monster_id, level.max_groups, level.max_monsters_per_group);
}