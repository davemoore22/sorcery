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

#include "types/monster/monstergroup.hpp"
#include "types/monster/monster.hpp"
#include "types/monster/monstertype.hpp" // for MonsterType

auto Sorcery::MonsterGroup::monsters() const -> const std::vector<Monster> & {

	return _monsters;
}

auto Sorcery::MonsterGroup::monsters() -> std::vector<Monster> & {

	return _monsters;
}

auto Sorcery::MonsterGroup::type_id() const -> Enums::Monsters::TypeID {

	return _type_id;
}

Sorcery::MonsterGroup::MonsterGroup(const MonsterType &type, unsigned int count)
	: _type_id{type.get_type_id()} {

	_monsters.reserve(count);

	for (auto i{0u}; i < count; ++i)
		_monsters.emplace_back(type);
}