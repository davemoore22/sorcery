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

#include "engine/combat.hpp"
#include "common/enum.hpp"
#include "core/context.hpp"
#include "core/debug.hpp"
#include "core/random.hpp"
#include "core/resources.hpp"
#include "display/ui/ui.hpp"
#include "game/game.hpp"
#include "resources/monsterstore.hpp"
#include "types/monster/monstertype.hpp"
#include <algorithm>
#include <chrono>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

// Module requires a Context reference; enforce the pointer contract first.
auto require_context(Sorcery::Context *ctx) -> Sorcery::Context & {

	if (!ctx)
		throw std::invalid_argument{"Combat requires a Context"};

	return *ctx;
}

} // namespace

Sorcery::Combat::Combat(Engine *engine, Context *ctx)
	: Module{require_context(ctx)},
	  _engine{engine} {

	if (!_engine)
		throw std::invalid_argument{"Combat requires an Engine"};
}

Sorcery::Combat::~Combat() = default;

namespace {

enum class CombatPhase {
	ENCOUNTER,
	SURPRISE_CHECK,
	FRIENDLY_CHECK,
	FRIENDLY_DECISION,
	SURPRISE_ROUND,
	NORMAL_ROUND,
	RESOLVE,
	COMPLETE
};

} // namespace

// Pascal INITATTK: roll for party surprise first, then monster surprise.
auto Sorcery::Combat::_roll_surprise() const -> SurpriseSide {

	if (_ctx.random->get(0u, 99u) > 80u)
		return SurpriseSide::PARTY;

	if (_ctx.random->get(0u, 99u) > 80u)
		return SurpriseSide::MONSTERS;

	return SurpriseSide::NONE;
}

// Pascal FRIENDLY: at least one good-aligned party member is required.
// Monster class determines the inclusive 50..limit friendliness range.
auto Sorcery::Combat::_roll_friendly(const Encounter &encounter) const -> bool {

	if (_ctx.game->get_party_alignment() != Enums::Character::Align::GOOD || encounter.groups().empty())
		return false;

	const auto type{_ctx.resources->monsters->get(encounter.groups().front().type_id())};
	using enum Enums::Monsters::Class;

	auto limit{50u};

	switch (type.get_class()) {
	case NO_CLASS:
		limit = 60u;
		break;
	case FIGHTER:
		limit = 55u;
		break;
	case MAGE:
		limit = 65u;
		break;
	case PRIEST:
		limit = 53u;
		break;
	case THIEF:
		limit = 80u;
		break;
	case LORD:
		limit = 75u;
		break;
	default:
		break;
	}

	const auto roll{_ctx.random->get(0u, 99u)};
	return roll >= 50u && roll <= limit;
}

// Placeholder phases execute immediately. Their messages are queued for
// sequential display in the engine once control returns.
auto Sorcery::Combat::start(CombatRequest request) -> CombatOutcome {

	using namespace std::chrono_literals;

	CombatOutcome outcome{};
	if (request.encounter.groups().empty()) {
		DEBUG_LOG("Combat: no monster groups; aborting encounter");
		return outcome;
	}

	const auto &overrides{request.overrides};

	DEBUG_LOGF("Starting combat: origin={}, groups={}", std::to_underlying(request.origin),
			   request.encounter.groups().size());

	for (const auto &group : request.encounter.groups())
		DEBUG_LOGF("Combat group: monster type={}, count={}", std::to_underlying(group.type_id()),
				   group.monsters().size());

	const auto queue = [this](std::string text) -> void {
		_ctx.ui->queue_transient(std::move(text), 2s, TransientWidth::FIT_TEXT, TransientMode::UNTIL_EXPIRY);
	};

	auto phase{CombatPhase::ENCOUNTER};
	auto surprise{SurpriseSide::NONE};
	const auto round_limit{std::clamp(overrides.placeholder_rounds.value_or(1u), 1u, 20u)};

	while (phase != CombatPhase::COMPLETE) {

		DEBUG_LOGF("Combat phase: {}", std::to_underlying(phase));

		switch (phase) {
		case CombatPhase::ENCOUNTER:
			queue("An encounter!");
			phase = CombatPhase::SURPRISE_CHECK;
			break;

		case CombatPhase::SURPRISE_CHECK:
			// The original rolls surprise before checking for friendliness.
			surprise = overrides.surprise.value_or(SurpriseSide::NONE);
			if (!overrides.surprise)
				surprise = _roll_surprise();
			DEBUG_LOGF("Combat surprise: {} ({})", std::to_underlying(surprise),
					   overrides.surprise ? "forced" : "rolled");
			phase = CombatPhase::FRIENDLY_CHECK;
			break;

		case CombatPhase::FRIENDLY_CHECK:
			if (overrides.friendly)
				outcome.friendly = *overrides.friendly;
			else
				outcome.friendly = _roll_friendly(request.encounter);

			DEBUG_LOGF("Combat friendly: {} ({})", outcome.friendly,
					   overrides.friendly ? "forced" : "rolled");
			phase = outcome.friendly
						? CombatPhase::FRIENDLY_DECISION
						: (surprise == SurpriseSide::NONE ? CombatPhase::NORMAL_ROUND : CombatPhase::SURPRISE_ROUND);
			break;

		case CombatPhase::FRIENDLY_DECISION: {
			const auto type{_ctx.resources->monsters->get(request.encounter.groups().front().type_id())};
			queue(std::format("A friendly group of {}!", type.get_known_name_plural()));

			// Until the interactive F)ight/L)eave menu exists, default to fight.
			const auto decision{overrides.friendly_decision.value_or(FriendlyDecision::FIGHT)};
			DEBUG_LOGF("Friendly decision: {} ({})", std::to_underlying(decision),
					   overrides.friendly_decision ? "forced" : "placeholder FIGHT");

			// Pascal FRIENDLY cancels an earlier surprise result.
			surprise = SurpriseSide::NONE;
			if (decision == FriendlyDecision::LEAVE) {
				outcome.result = CombatResult::PEACEFUL;
				phase = CombatPhase::RESOLVE;
			} else {
				phase = CombatPhase::NORMAL_ROUND;
			}
			break;
		}

		case CombatPhase::SURPRISE_ROUND:
			outcome.surprise = surprise;
			if (surprise == SurpriseSide::PARTY) {
				queue("You surprised the monsters!");
				DEBUG_LOG("Surprise round: party actions only (placeholder)");
			} else {
				queue("The monsters surprised you!");
				DEBUG_LOG("Surprise round: monster actions only (placeholder)");
			}
			// No damage yet; surprise lasts for exactly the first round.
			surprise = SurpriseSide::NONE;
			phase = CombatPhase::NORMAL_ROUND;
			break;

		case CombatPhase::NORMAL_ROUND:
			++outcome.rounds_completed;
			DEBUG_LOGF("Normal combat round {}: both sides act (placeholder)", outcome.rounds_completed);
			queue(std::format("Combat round {} (placeholder)", outcome.rounds_completed));
			phase = outcome.rounds_completed < round_limit ? CombatPhase::NORMAL_ROUND : CombatPhase::RESOLVE;
			break;

		case CombatPhase::RESOLVE:
			if (outcome.result == CombatResult::PEACEFUL) {
				queue("The monsters leave in peace.");
			} else {
				outcome.result = overrides.result.value_or(CombatResult::VICTORY);
				DEBUG_LOGF("Combat result: {} ({})", std::to_underlying(outcome.result),
						   overrides.result ? "forced" : "placeholder victory");

				switch (outcome.result) {
				case CombatResult::VICTORY:
					queue("Combat placeholder: victory!");
					break;
				case CombatResult::PEACEFUL:
					queue("The monsters leave in peace.");
					break;
				case CombatResult::ESCAPED:
					queue("The party escaped.");
					break;
				case CombatResult::PARTY_WIPE:
					queue("Combat placeholder: party defeated!");
					break;
				case CombatResult::ABORT:
					break;
				}
			}
			phase = CombatPhase::COMPLETE;
			break;

		case CombatPhase::COMPLETE:
			break;
		}
	}

	// No hit-point changes, XP or treasure selection until real combat is integrated.
	return outcome;
}

auto Sorcery::Combat::stop() -> void {

	// No dedicated combat screen or resources to release yet.
}
