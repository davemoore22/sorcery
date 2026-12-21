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

#include "core/module.hpp"
#include "types/monster/encounter.hpp"
#include "types/monster/monstergroup.hpp"
#include <cstddef>
#include <optional>
#include <string>

namespace Sorcery {

class Engine;
struct Context;

// Why the encounter began. Rules can differ for seeded, scripted and alarm encounters.
enum class EncounterOrigin {
	RANDOM,
	SEEDED_ROOM,
	SCRIPTED,
	ALARM
};

// Deliberately independent of chest results.
enum class CombatResult {
	VICTORY,
	PEACEFUL,
	ESCAPED,
	PARTY_WIPE,
	ABORT
};

// The side permitted to act during a surprise round.
enum class SurpriseSide {
	NONE,
	PARTY,
	MONSTERS
};

enum class FriendlyDecision {
	FIGHT,
	LEAVE
};

// Whether placeholder commands are chosen by the player or generated
// automatically. This is independent of forced encounter properties/results.
enum class CombatInputMode {
	INTERACTIVE,
	AUTOMATIC
};

// Overrides apply to one encounter only; absent settings use normal rules.
struct CombatOverrides {
		std::optional<bool> friendly{};
		std::optional<SurpriseSide> surprise{};
		std::optional<FriendlyDecision> friendly_decision{};
		std::optional<unsigned int> placeholder_rounds{};
		std::optional<CombatResult> result{};
		CombatInputMode input_mode{CombatInputMode::INTERACTIVE};
};

struct CombatRequest {
		Encounter encounter;
		EncounterOrigin origin{EncounterOrigin::RANDOM};
		std::optional<std::size_t> room_id{};
		CombatOverrides overrides{};
};

struct CombatOutcome {
		CombatResult result{CombatResult::ABORT};
		std::optional<unsigned int> reward_id{};
		unsigned int gold_multiplier{1};
		bool friendly{};
		SurpriseSide surprise{SurpriseSide::NONE};
		unsigned int rounds_completed{};
};

// Only these interactions are supported in the first screen-driven milestone.
enum class CombatMenu {
    NONE,
    FRIENDLY,
    ACTION
};

enum class CombatChoice {
    FIGHT,
    LEAVE,
    PARRY,
    SPELL,
    ITEM,
    RUN
};

// The encounter remains owned by Combat::start(). ScreenRenderer only reads
// the game state and writes an optional UI selection; it never resolves combat.
struct CombatView {
    const Encounter *encounter{};
    std::string message{};
    CombatMenu menu{CombatMenu::NONE};
    std::optional<CombatChoice> selection{};

    auto handle_shortcut(const SDL_Event &event) -> void;
};

// Engine-owned controller for the combat lifecycle.
class Combat final : public Module {

	public:
		Combat(Engine *engine, Context *ctx);
		Combat() = delete;
		~Combat() override;

		Combat(const Combat &) = delete;
		auto operator=(const Combat &) -> Combat & = delete;

		[[nodiscard]] auto start(CombatRequest request) -> CombatOutcome;
		auto stop() -> void;

	private:
		[[nodiscard]] auto _roll_surprise() const -> SurpriseSide;
		[[nodiscard]] auto _roll_friendly(const Encounter &encounter) const -> bool;

		// Non-owning: Engine owns this Combat instance.
		Engine *_engine{};
};

} // namespace Sorcery
