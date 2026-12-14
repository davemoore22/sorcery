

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

#include "types/monster/encounter.hpp"
#include "types/monster/monster.hpp"
#include "types/monster/monstergroup.hpp"

auto Sorcery::Encounter::add_group(MonsterGroup group) -> void {

	if (_groups.size() < 4)
		_groups.emplace_back(std::move(group));
}

auto Sorcery::Encounter::groups() const -> const std::vector<MonsterGroup> & {

	return _groups;
}

auto Sorcery::Encounter::groups() -> std::vector<MonsterGroup> & {

	return _groups;
}