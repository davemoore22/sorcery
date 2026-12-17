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
#include "core/controller/controller.hpp"
#include "core/debug.hpp"
#include "core/define.hpp"
#include "core/enum.hpp"
#include "core/random.hpp"
#include "core/resources.hpp"
#include "display/ui/ui.hpp"
#include "game/game.hpp"
#include "types/character/character.hpp"
#include "types/state.hpp"
#include "resources/monsterstore.hpp"
#include "types/monster/monstertype.hpp"
#include <SDL_events.h>
#include <algorithm>
#include <chrono>
#include <format>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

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
// (TODO might need to change this to allow evil to change to good etc.for a mixed party.)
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

// A single combat screen stays active while each phase is resolved.
// Attacks/spells/items are still placeholders; no damage or rewards are applied.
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

    // Pascal INITATTK rolls surprise before checking whether monsters are friendly.
    auto surprise{overrides.surprise.value_or(SurpriseSide::NONE)};
    if (!overrides.surprise)
        surprise = _roll_surprise();

    outcome.friendly = overrides.friendly.value_or(false);
    if (!overrides.friendly)
        outcome.friendly = _roll_friendly(request.encounter);

    DEBUG_LOGF("Combat surprise: {} ({})", std::to_underlying(surprise),
               overrides.surprise ? "forced" : "rolled");
    DEBUG_LOGF("Combat friendly: {} ({})", outcome.friendly,
               overrides.friendly ? "forced" : "rolled");

    const auto round_limit{std::clamp(overrides.placeholder_rounds.value_or(1u), 1u, 20u)};
    // Existing debug scenarios must remain non-interactive.
    const auto auto_rounds{overrides.placeholder_rounds.has_value() || overrides.result.has_value()};
    const auto party_ids{_ctx.game->state->get_party_characters()};

    enum class Phase {
        ENCOUNTER,
        FRIENDLY,
        SURPRISE_ANNOUNCEMENT,
        SURPRISE_MONSTER_ROUND,
        SELECT_COMMANDS,
        ROUND_MESSAGE,
        FINAL_MESSAGE,
        COMPLETE
    };

    auto phase{Phase::ENCOUNTER};
    auto party_index{std::size_t{0}};
    auto surprise_round{false};
    auto commands{std::vector<std::pair<int, CombatChoice>>{}};
    auto message_deadline{std::chrono::steady_clock::now()};
    constexpr auto message_duration{1200ms};

    CombatView view{.encounter = &request.encounter, .message = "An encounter!"};

    const auto announce = [&](std::string message) -> void {
        view.message = std::move(message);
        view.menu = CombatMenu::NONE;
        view.selection.reset();
        message_deadline = std::chrono::steady_clock::now() + message_duration;
    };

    const auto finish = [&](const CombatResult result) -> void {
        outcome.result = result;
        phase = Phase::FINAL_MESSAGE;
        switch (result) {
        case CombatResult::VICTORY:
            announce("Combat placeholder: victory!");
            break;
        case CombatResult::PEACEFUL:
            announce("The monsters leave in peace.");
            break;
        case CombatResult::ESCAPED:
            announce("The party escaped.");
            break;
        case CombatResult::PARTY_WIPE:
            announce("Combat placeholder: party defeated!");
            break;
        case CombatResult::ABORT:
            phase = Phase::COMPLETE;
            break;
        }
    };

    const auto can_act = [&](const int id) -> bool {
        using enum Enums::Character::Status;
        const auto status{_ctx.game->characters.at(id).get_status()};
        return status == OK || status == AFRAID || status == SILENCED;
    };

    // Select one placeholder command for every able party member.
    const auto select_character = [&]() -> void {
        while (party_index < party_ids.size() && !can_act(party_ids[party_index]))
            ++party_index;

        if (party_index < party_ids.size()) {
            const auto &character{_ctx.game->characters.at(party_ids[party_index])};
            view.message = std::format("{}: choose an action", character.get_name());
            view.menu = CombatMenu::ACTION;
            view.selection.reset();
        } else {
            // Combat consequences have not been implemented; commands are recorded
            // for testing input and turn order, not executed.
            if (!surprise_round)
                ++outcome.rounds_completed;
            phase = Phase::ROUND_MESSAGE;
            announce(surprise_round
                ? "Party surprise round (placeholder)"
                : std::format("Combat round {} (placeholder)",
                              outcome.rounds_completed));
            DEBUG_LOGF("Combat: {} selected actions (placeholder)", commands.size());
        }
    };

    const auto begin_round = [&](const bool is_surprise_round) -> void {
        surprise_round = is_surprise_round;
        commands.clear();
        party_index = 0;
        if (auto_rounds) {
            if (!surprise_round)
                ++outcome.rounds_completed;
            phase = Phase::ROUND_MESSAGE;
            announce(surprise_round ? "Party surprise round (placeholder)"
                                    : std::format("Combat round {} (placeholder)", outcome.rounds_completed));
        } else {
            phase = Phase::SELECT_COMMANDS;
            select_character();
        }
    };

    const auto begin_normal_round = [&]() -> void {
        surprise_round = false;
        begin_round(false);
    };

    const auto continue_to_rounds = [&]() -> void {
        if (surprise != SurpriseSide::NONE) {
            outcome.surprise = surprise;
            phase = Phase::SURPRISE_ANNOUNCEMENT;
            announce(surprise == SurpriseSide::PARTY
                         ? "You surprised the monsters!"
                         : "The monsters surprised you!");
        } else {
            begin_normal_round();
        }
    };

    const auto friendly_decision = [&](const FriendlyDecision decision) -> void {
        // Pascal FRIENDLY cancels surprise even if it was rolled already.
        surprise = SurpriseSide::NONE;
        outcome.surprise = SurpriseSide::NONE;
        DEBUG_LOGF("Friendly decision: {}", std::to_underlying(decision));
        if (decision == FriendlyDecision::LEAVE)
            finish(CombatResult::PEACEFUL);
        else
            begin_normal_round();
    };

    const auto display = [this, &view] {
        _ctx.ui->display_screen(Enums::Screen::COMBAT, &view);
    };

    _ctx.controller->go_to(Enums::Screen::COMBAT);
    fade_in(display, QUICK_FADE);
    message_deadline = std::chrono::steady_clock::now() + message_duration;

    while (phase != Phase::COMPLETE) {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            const auto processed{process_event(event, {.quicksave = false, .quickload = false})};
            if (processed == ModuleEvent::ABORT) {
                outcome.result = CombatResult::ABORT;
                return outcome;
            }
            if (processed == ModuleEvent::CONSUMED || processed == ModuleEvent::QUICKLOAD)
                continue;

            // SDL keyboard shortcuts and ImGui buttons feed the SAME choice slot.
            if (event.type != SDL_KEYDOWN || event.key.repeat || view.menu == CombatMenu::NONE)
                continue;

            const auto key{event.key.keysym.sym};
            if (view.menu == CombatMenu::FRIENDLY) {
                if (key == SDLK_f) view.selection = CombatChoice::FIGHT;
                if (key == SDLK_l) view.selection = CombatChoice::LEAVE;
            } else if (view.menu == CombatMenu::ACTION) {
                if (key == SDLK_f) view.selection = CombatChoice::FIGHT;
                if (key == SDLK_p) view.selection = CombatChoice::PARRY;
                if (key == SDLK_s) view.selection = CombatChoice::SPELL;
                if (key == SDLK_i) view.selection = CombatChoice::ITEM;
                if (key == SDLK_r) view.selection = CombatChoice::RUN;
            }
        }

        if (view.selection) {
            const auto choice{*std::exchange(view.selection, std::nullopt)};
            if (phase == Phase::FRIENDLY && view.menu == CombatMenu::FRIENDLY) {
                friendly_decision(choice == CombatChoice::LEAVE ? FriendlyDecision::LEAVE
                                                               : FriendlyDecision::FIGHT);
            } else if (phase == Phase::SELECT_COMMANDS && view.menu == CombatMenu::ACTION) {
                if (choice == CombatChoice::RUN) {
                    // Temporary: successful escape until Wizardry's odds are integrated.
                    finish(CombatResult::ESCAPED);
                } else {
                    commands.emplace_back(party_ids[party_index], choice);
                    DEBUG_LOGF("Combat: character {} chose action {}", party_ids[party_index],
                               std::to_underlying(choice));
                    ++party_index;
                    select_character();
                }
            }
        }

        const auto now{std::chrono::steady_clock::now()};
        if (view.menu == CombatMenu::NONE && now >= message_deadline) {
            switch (phase) {
            case Phase::ENCOUNTER:
                if (outcome.friendly) {
                    phase = Phase::FRIENDLY;
                    const auto type{_ctx.resources->monsters->get(request.encounter.groups().front().type_id())};
                    announce(std::format("A friendly group of {}!", type.get_known_name_plural()));
                } else {
                    continue_to_rounds();
                }
                break;

            case Phase::FRIENDLY:
                if (overrides.friendly_decision) {
                    friendly_decision(*overrides.friendly_decision);
                } else {
                    view.message = "The monsters are friendly. Fight or leave in peace?";
                    view.menu = CombatMenu::FRIENDLY;
                }
                break;

            case Phase::SURPRISE_ANNOUNCEMENT:
                if (surprise == SurpriseSide::MONSTERS) {
                    phase = Phase::SURPRISE_MONSTER_ROUND;
                    announce("Monsters act (placeholder)");
                } else {
                    begin_round(true);
                }
                break;

            case Phase::SURPRISE_MONSTER_ROUND:
                begin_normal_round();
                break;

            case Phase::ROUND_MESSAGE:
                if (surprise_round) {
                    begin_normal_round();
                } else if (outcome.rounds_completed < round_limit) {
                    begin_normal_round();
                } else {
                    finish(overrides.result.value_or(CombatResult::VICTORY));
                }
                break;

            case Phase::FINAL_MESSAGE:
                phase = Phase::COMPLETE;
                break;

            case Phase::SELECT_COMMANDS:
            case Phase::COMPLETE:
                break;
            }
        }

        if (phase != Phase::COMPLETE) {
            display();
            _ctx.tick();
        }
    }

    if (outcome.result != CombatResult::ABORT)
        fade_out(display, QUICK_FADE);

    // Still no damage, XP or treasure until real combat rounds are integrated.
    return outcome;
}

auto Sorcery::Combat::stop() -> void {

	_ctx.controller->go_to(Enums::Screen::ENGINE);
}
