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
// A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with
// Sorcery. If not, see <http://www.gnu.org/licenses/>.
//
// If you modify this program, or any covered work, by linking or combining
// it with the libraries referred to in README (or a modified version of
// said libraries), containing parts covered by the terms of said libraries,
// the licensors of this program grant you additional permission to convey
// the resulting work.

#include "game/game.hpp"
#include "core/context.hpp"
#include "core/debug.hpp"
#include "core/random.hpp"
#include "core/resources.hpp"
#include "resources/itemstore.hpp"
#include "types/character/inventory.hpp"
#include "types/item/itemtype.hpp"
#include "types/item/rewardresult.hpp"
#include "types/state.hpp"
#include <algorithm>
#include <cstdint>
#include <limits>
#include <utility>

// Award an already-rolled reward; do not roll gold or item drops again.
// Return a report so Engine/combat can present the outcome to the player.
auto Sorcery::Game::award_reward(const RewardResult &reward) -> RewardAwardResult {

    RewardAwardResult awarded{};
    const auto party{state->get_party_characters()};

    if (party.empty()) {
        awarded.items_lost = reward.items;
        return awarded;
    }

    // Pascal/Shoecraft: divide by the entire party count, but only living
    // characters receive their shares. Integer division discards the remainder.
    awarded.gold_per_character = reward.gold / party.size();

    for (const auto id : party) {
        auto &character{characters.at(id)};
        if (character.get_status() >= Enums::Character::Status::DEAD)
            continue;

        // Character gold is stored as unsigned int. Avoid wrapping it.
        const auto current{character.get_gold()};
        const auto capacity{static_cast<std::uint64_t>(std::numeric_limits<unsigned int>::max() - current)};
        const auto amount{std::min(awarded.gold_per_character, capacity)};
        character.set_gold(current + static_cast<unsigned int>(amount));
        awarded.gold_awarded += amount;
        ++awarded.gold_recipients;
    }

    // Original ITEMREWD chooses a random party position, advances to the
    // next OK character, and drops the item if that character is full.
    // Deliberately do not retry a different recipient when inventory is full.
    for (const auto item_id : reward.items) {
        const auto first{_ctx.random->get(0u, static_cast<unsigned int>(party.size() - 1))};
        auto found_active{false};

        for (auto offset{0u}; offset < party.size(); ++offset) {
            const auto index{(first + offset) % party.size()};
            auto &character{characters.at(party[index])};

            if (character.get_status() != Enums::Character::Status::OK)
                continue;

            found_active = true;
            if (character.inventory.get_empty_slots() == 0) {
                awarded.items_lost.push_back(item_id);
                DEBUG_LOGF("Reward {}: item {} lost (selected inventory full)",
                           reward.reward_id, std::to_underlying(item_id));
                break;
            }

            const auto item_type{_ctx.resources->items->get(item_id)};
            const auto known{item_id == Enums::Items::TypeID::AMULET_OF_WERDNA ||
                             item_type.get_category() == Enums::Items::Category::SPECIAL_ITEM};

            if (character.inventory.add_type(item_type, known))
                awarded.items_awarded.push_back({party[index], item_id});
            else
                awarded.items_lost.push_back(item_id);
            break;
        }

        if (!found_active) {
            awarded.items_lost.push_back(item_id);
            DEBUG_LOGF("Reward {}: item {} lost (no active recipient)",
                       reward.reward_id, std::to_underlying(item_id));
        }
    }

    return awarded;
}
