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

#include "resources/encounterstore.hpp"
#include "resources/json.hpp"
#include <filesystem>
#include <fstream>
#include <json/reader.h>
#include <json/value.h>
#include <map>
#include <utility>

Sorcery::EncounterStore::EncounterStore(const std::filesystem::path &filename) {

	_loaded = _load(filename);
}

auto Sorcery::EncounterStore::_load(const std::filesystem::path &filename) -> bool {

	std::ifstream file{filename, std::ios::binary};

	if (!file)
		return false;

	Json::CharReaderBuilder reader{};
	Json::Value data{};
	Json::String errors{};

	if (!Json::parseFromStream(reader, file, &data, &errors))
		return false;

	if (!data.isObject() || !data["levels"].isArray())
		return false;

	std::map<int, EncounterLevel> levels{};

	for (const auto &item : data["levels"]) {

		if (!item.isObject() || !item["depth"].isInt() || !item["tables"].isArray())
			return false;

		EncounterLevel level{};
		level.depth = JsonHelper::get_int(item, "depth");

		level.max_groups = JsonHelper::get_uint(item, "max_groups");

		level.max_monsters_per_group = JsonHelper::get_uint(item, "max_monsters_per_group");

		if (level.max_groups == 0 || level.max_groups > 4 || level.max_monsters_per_group == 0 ||
			level.max_monsters_per_group > 9)
			return false;

		for (const auto &table_item : item["tables"]) {

			if (!table_item.isObject() || !table_item["weight"].isUInt() || !table_item["ranges"].isArray() ||
				table_item["ranges"].empty())
				return false;

			EncounterTable table{};

			table.weight = JsonHelper::get_uint(table_item, "weight");

			if (table.weight == 0)
				return false;

			for (const auto &range_item : table_item["ranges"]) {

				if (!range_item.isObject() || !range_item["from"].isInt() || !range_item["to"].isInt() ||
					!range_item["weight"].isUInt())
					return false;

				EncounterRange range{};

				range.from = JsonHelper::get_int(range_item, "from");

				range.to = JsonHelper::get_int(range_item, "to");

				range.weight = JsonHelper::get_uint(range_item, "weight");

				if (range.from < 0 || range.to < range.from || range.weight == 0)
					return false;

				table.ranges.emplace_back(std::move(range));
			}

			level.tables.emplace_back(std::move(table));
		}

		if (level.tables.empty())
			return false;

		const auto [it, inserted]{levels.emplace(level.depth, std::move(level))};

		if (!inserted)
			return false;
	}

	if (levels.empty())
		return false;

	_levels = std::move(levels);

	return true;
}

auto Sorcery::EncounterStore::get(const int depth) const -> const EncounterLevel & {

	return _levels.at(depth);
}

auto Sorcery::EncounterStore::has(const int depth) const -> bool {

	return _levels.contains(depth);
}

auto Sorcery::EncounterStore::loaded() const -> bool {

	return _loaded;
}
