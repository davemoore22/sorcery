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

#include <cstdint>
#include <filesystem>
#include <map>
#include <vector>

namespace Sorcery {

struct EncounterRange {
		int from{};
		int to{};
		unsigned int weight{1};
};

struct EncounterTable {
		unsigned int weight{1};
		std::vector<EncounterRange> ranges;
};

struct EncounterLevel {
		int depth{};
		unsigned int max_groups{4};
		unsigned int max_monsters_per_group{9};
		std::vector<EncounterTable> tables;
};

class EncounterStore {

	public:
		explicit EncounterStore(const std::filesystem::path &filename);

		[[nodiscard]]
		auto get(int depth) const -> const EncounterLevel &;

		[[nodiscard]]
		auto has(int depth) const -> bool;

		[[nodiscard]]
		auto loaded() const -> bool;

	private:
		auto _load(const std::filesystem::path &filename) -> bool;

		std::map<int, EncounterLevel> _levels;
		bool _loaded{false};
};

}