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

#include "resources/rewardstore.hpp"
#include "types/meta.hpp"
#include <cstdint>
#include <format>
#include <fstream>
#include <json/reader.h>
#include <json/value.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace {

using JsonValue = Json::Value;

// Fail immediately on invalid reward data. An incomplete reward table should
// never silently alter chest contents or grant the wrong item.
auto required_uint(const JsonValue &object, const std::string_view key, const std::string_view context)
	-> unsigned int {

	const auto name{std::string{key}};
	if (!object.isObject() || !object.isMember(name) || !object[name].isUInt())
		throw std::runtime_error{std::format("{}: '{}' must be an unsigned integer", context, key)};

	return object[name].asUInt();
}

auto required_bool(const JsonValue &object, const std::string_view key, const std::string_view context) -> bool {

	const auto name{std::string{key}};
	if (!object.isObject() || !object.isMember(name) || !object[name].isBool())
		throw std::runtime_error{std::format("{}: '{}' must be a boolean", context, key)};

	return object[name].asBool();
}

auto required_string(const JsonValue &object, const std::string_view key, const std::string_view context)
	-> std::string {

	const auto name{std::string{key}};
	if (!object.isObject() || !object.isMember(name) || !object[name].isString())
		throw std::runtime_error{std::format("{}: '{}' must be a string", context, key)};

	return object[name].asString();
}

auto checked_item_id(const unsigned int id, const std::string_view context) -> Sorcery::Enums::Items::TypeID {

	if (const auto type{Sorcery::enum_cast<Sorcery::Enums::Items::TypeID>(id)})
		return *type;

	throw std::runtime_error{std::format("{}: unknown item ID {}", context, id)};
}

} // namespace

Sorcery::RewardStore::RewardStore(const std::filesystem::path filename) {

	_load(filename);
}

auto Sorcery::RewardStore::_load(const std::filesystem::path &filename) -> void {

	std::ifstream file{filename, std::ios::binary};
	if (!file)
		throw std::runtime_error{std::format("Cannot open reward file: {}", filename.string())};

	Json::CharReaderBuilder reader{};
	Json::Value root{};
	std::string errors{};

	if (!Json::parseFromStream(reader, file, &root, &errors))
		throw std::runtime_error{std::format("Invalid reward JSON in {}: {}", filename.string(), errors)};

	if (!root.isObject() || !root["reward"].isArray() || root["reward"].empty())
		throw std::runtime_error{"Reward file must contain a nonempty 'reward' array"};

	for (const auto &entry : root["reward"]) {

		const auto id{required_uint(entry, "id", "reward entry")};
		const auto context{std::format("Reward {}", id)};

		Reward reward{};
		reward.set_id(id);
		reward.set_chest(required_bool(entry, "chest", context));

		if (entry.isMember("special"))
			reward.set_special(required_bool(entry, "special", context));

		const auto trap_mask{required_uint(entry, "trap mask", context)};
		if (trap_mask > UINT8_MAX)
			throw std::runtime_error{std::format("{}: 'trap mask' exceeds 255", context)};
		reward.set_trap_mask(static_cast<std::uint8_t>(trap_mask));

		// The special rewards intentionally omit the ordinary gold formula.
		if (entry.isMember("gold") && !entry["gold"].isNull()) {

			const auto &gold{entry["gold"]};
			if (!gold.isObject())
				throw std::runtime_error{std::format("{}: 'gold' must be an object", context)};

			const auto dice_text{required_string(gold, "dice", context)};
			const auto dice{Dice{dice_text}};

			if (dice.num == 0 || dice.dice == 0)
				throw std::runtime_error{std::format("{}: invalid gold dice '{}'", context, dice_text)};

			const auto multiplier{required_uint(gold, "multiplier", context)};
			const auto factor{required_uint(gold, "factor", context)};

			if (multiplier == 0 || factor == 0)
				throw std::runtime_error{std::format("{}: gold multiplier/factor must be positive", context)};

			reward.set_gold(Reward::GoldFormula{.dice = dice, .multiplier = multiplier, .factor = factor});
		}

		if (!entry.isMember("items") || !entry["items"].isArray())
			throw std::runtime_error{std::format("{}: 'items' must be an array", context)};

		for (const auto &slot : entry["items"]) {

			const auto slot_context{std::format("{} item roll {}", context, reward.get_item_rolls().size())};

			const auto chance{required_uint(slot, "chance", slot_context)};
			const auto min{required_uint(slot, "min", slot_context)};
			const auto max{required_uint(slot, "max", slot_context)};

			if (chance > 100)
				throw std::runtime_error{std::format("{}: chance exceeds 100%", slot_context)};
			if (min > max)
				throw std::runtime_error{std::format("{}: minimum item ID exceeds maximum", slot_context)};

			const auto first{checked_item_id(min, slot_context)};
			const auto last{checked_item_id(max, slot_context)};

			// All item IDs within a selected range must be representable.
			for (auto item_id{min}; item_id <= max; ++item_id)
				(void)checked_item_id(item_id, slot_context);

			reward.add_item_roll(Reward::ItemRoll{.chance = chance, .min = first, .max = last});
		}

		if (!_rewards.emplace(id, std::move(reward)).second)
			throw std::runtime_error{std::format("Duplicate reward ID {}", id)};
	}
}

auto Sorcery::RewardStore::get(const unsigned int reward_id) const -> const Reward & {

	if (const auto it{_rewards.find(reward_id)}; it != _rewards.end())
		return it->second;

	throw std::out_of_range{std::format("Reward ID {} not found", reward_id)};
}

auto Sorcery::RewardStore::contains(const unsigned int reward_id) const -> bool {

	return _rewards.contains(reward_id);
}

auto Sorcery::RewardStore::size() const -> std::size_t {

	return _rewards.size();
}

auto Sorcery::RewardStore::get_all_types() const -> std::vector<Reward> {

	std::vector<Reward> result{};
	result.reserve(_rewards.size());

	for (const auto &[id, reward] : _rewards)
		result.push_back(reward);

	return result;
}
