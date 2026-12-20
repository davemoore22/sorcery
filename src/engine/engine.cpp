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

#include "engine/engine.hpp"
#include "backends/imgui_impl_sdl2.h" // for SDL_Event
#include "core/audio/audioplayer.hpp"
#include "core/audio/music.hpp"
#include "core/context.hpp"					// for Context
#include "core/controller/controller.hpp"	// for Controller
#include "core/controller/inputhandler.hpp" // for ControllerInputHandler
#include "core/controller/inputmode.hpp"	// for Mode
#include "core/debug.hpp"					// for DEBUG_LOG, DEBUG_LOGF
#include "core/define.hpp"					// for EXPEDITION_GOTO
#include "core/enum.hpp"					// for Screen, CharacterSlot
#include "core/random.hpp"
#include "core/resources.hpp"		   // for Resources
#include "display/ui/popupmanager.hpp" // for PopupManager
#include "display/ui/ui.hpp"		   // for UI, TransientMode, Trans...
#include "drawables/define.hpp"		   // for ABORT_GAME, INSPECT_MODE...
#include "drawables/drawable.hpp"	   // for DrawableResult, Drawable...
#include "engine/automap.hpp"		   // for Automap
#include "engine/chest.hpp"			   // for Chest
#include "engine/combat.hpp"		   // for Combat
#include "engine/define.hpp"		   // for MAP_SIZE, MOVE_BACKWARD
#include "engine/enum.hpp"			   // for Result
#include "engine/graveyard.hpp"		   // for Graveyard
#include "engine/victory.hpp"		   // for Victory
#include "frontend/options.hpp"		   // for Options
#include "game/game.hpp"			   // for Game
#include "game/rewardgenerator.hpp"
#include "game/spellcasting.hpp"
#include "modules/tavern/inspect.hpp" // for Inspect
#include "modules/tavern/reorder.hpp" // for Reorder
#include "resources/encounterstore.hpp"
#include "resources/imagestore.hpp"	  // for ImageStore
#include "resources/itemstore.hpp"	  // for ItemStore
#include "resources/levelstore.hpp"	  // for LevelStore
#include "resources/monsterstore.hpp" // for MonsterStore
#include "resources/rewardstore.hpp"
#include "types/character/character.hpp"		// for Character
#include "types/character/inventory.hpp"		// for Inventory
#include "types/enum.hpp"						// for TypeID, TypeID::BLUE_RIBBON
#include "types/monster/encountergenerator.hpp" // for EncounterGenerator
#include "types/monster/monstertype.hpp"		// for MonsterType::get_rewards
#include "types/state.hpp"						// for State
#include "types/world/explore.hpp"				// for Explore
#include "types/world/level.hpp"				// for Level
#include "types/world/tile.hpp"					// for Tile
#include <SDL_events.h>							// for SDL_PollEvent
#include <algorithm>							// for find
#include <compare>								// for operator>=, strong_ordering
#include <cstdlib>								// for abs
#include <format>								// for format
#include <functional>							// for function
#include <map>									// for map, operator==
#include <string>								// for basic_string, stoi
#include <tuple>								// for std::get
#include <utility>								// for get, pair
#include <vector>								// for vector

Sorcery::Engine::Engine(Context &ctx)
	: Module{ctx} {

	_options = std::make_unique<Options>(_ctx);
	_reorder = std::make_unique<Reorder>(_ctx);
	_inspect = std::make_unique<Inspect>(_ctx);
	_automap = std::make_unique<Automap>(_ctx);
	_graveyard = std::make_unique<Graveyard>(_ctx);
	_victory = std::make_unique<Victory>(_ctx);
	_chest = std::make_unique<Chest>(_ctx);
	_combat = std::make_unique<Combat>(this, &_ctx);

	_initialise();
};

Sorcery::Engine::~Engine() {}

auto Sorcery::Engine::_initialise() -> bool {

	return true;
}

auto Sorcery::Engine::start(const int mode) -> int {

	using namespace std::chrono_literals;

	_ctx.images->unload_all();

	_ctx.controller->initialise();
	_ctx.controller->set_flag("in_engine");
	_ctx.controller->go_to(Enums::Screen::ENGINE);

	// Set the Input mode
	_ctx.controller->set_input_mode(Enums::Input::Mode::ENGINE);

	if (_ctx.game->state->get_party_size() > 0)
		_ctx.controller->set_character(Enums::CharacterSlot::INSPECT, _ctx.game->state->get_party_char(1).value());

	_start_expedition(mode);

	fade_in(
		[this] {
			_ctx.ui->display_engine();
		},
		QUICK_FADE);

	// Main loop
	while (true) {

		SDL_Event event{};

		while (SDL_PollEvent(&event)) {

			switch (process_event(event)) {

			case ModuleEvent::ABORT:
				return _abort();
				break;

			case ModuleEvent::CONSUMED:
				[[fallthrough]];
			case ModuleEvent::QUICKLOAD:
				continue;

			case ModuleEvent::NONE:
				break;
			}

			// Handle the annoying clash between gamepad movement and party-panel menu navigation
			if (!_ctx.ui->popup_manager->active() && _ctx.controller->input->gamepad_ui_focus(event)) {

				continue;
			}

			if (!_ctx.ui->popup_manager->active() && _ctx.controller->get_gamepad_ui_focus() &&
				_ctx.controller->input->gamepad_cancel_ui(event)) {

				_ctx.controller->set_gamepad_ui_focus(false);

				continue;
			}

			// Check for Debug
			_ctx.controller->input->debug(event);

			// Back closes popup first, otherwise opens camp.

			// TOFO: fix this
			if (_ctx.controller->input->back(event)) {

				if (_ctx.ui->popup_manager->active()) {

					_ctx.ui->close_all_popups();
					_ctx.controller->clear_modal_flags();
				} else {

					_ctx.ui->popup_manager->open_modal("engine_base_ui:modal_camp");
				}

				continue;
			}

			// From here down, no gameplay input while an active
			// popup/modal/dialog is displayed.
			if (_ctx.ui->popup_manager->active())
				continue;

			// Some transient messages deliberately block gameplay until
			// their duration has expired.
			if (_ctx.ui->transient_blocks_input())
				continue;

			// Check for Automap
			if (_ctx.controller->input->automap(event)) {

				const auto result{_automap->start()};

				_automap->stop();

				if (result == ABORT_GAME)
					return _abort();

				fade_in(
					[this] {
						_ctx.ui->display_engine();
					},
					QUICK_FADE);

				continue;
			}

			// TODO: Remove Debug for Chest
			if (_ctx.controller->has_flag("debug_start_chest")) {

				_ctx.controller->unset_flag("debug_start_chest");

				if (_start_chest(15) == ABORT_GAME)
					return _abort();

				fade_in(
					[this] {
						_ctx.ui->display_engine();
					},
					QUICK_FADE);

				continue;
			}

			// One-shot debug encounter; existing selections configure its rules.
			if (_ctx.controller->has_flag("debug_start_combat")) {

				_ctx.controller->unset_flag("debug_start_combat");
				const auto outcome{_start_combat(EncounterOrigin::RANDOM)};
				if (outcome.result == CombatResult::ABORT)
					return _abort();

				fade_in(
					[this] {
						_ctx.ui->display_engine();
					},
					QUICK_FADE);

				continue;
			}

			// Check for UI toggle
			const auto old_monochrome{_ctx.controller->get_monochrome()};

			_ctx.controller->input->ui_toggle(event);

			if (old_monochrome != _ctx.controller->get_monochrome())
				_ctx.controller->set_monochrome(_ctx.controller->get_monochrome());

			// Check for movement
			if (const auto movement{_ctx.controller->input->movement(event)}; movement != MOVE_NONE) {

				_ctx.ui->clear_transient_on_action();
				auto has_moved{false};

				switch (movement) {

				case MOVE_FORWARD: {

					has_moved = _move_forward();

					_ctx.game->pass_turn(1, has_moved);

					if (has_moved) {

						if (!_tile_explored(_ctx.game->state->get_player_pos()))
							_set_tile_explored(_ctx.game->state->get_player_pos());
					}

					break;
				}

				case MOVE_BACKWARD:

					has_moved = _move_backward();

					_ctx.game->pass_turn(1, has_moved);

					if (has_moved) {

						if (!_tile_explored(_ctx.game->state->get_player_pos()))
							_set_tile_explored(_ctx.game->state->get_player_pos());
					}

					break;

				case MOVE_TURN_LEFT:

					_turn_left();
					_ctx.game->pass_turn();

					break;

				case MOVE_TURN_RIGHT:

					_turn_right();
					_ctx.game->pass_turn();

					break;

				case MOVE_TURN_AROUND:

					_turn_around();
					_ctx.game->pass_turn();

					break;

				default:
					break;
				}

				// Process a pending seeded-room encounter.
				if (_pending_seeded_room) {

					const auto room_id{*_pending_seeded_room};
					_pending_seeded_room.reset(); // Consume the event; don't reopen the chest.

					// Poison may have wiped the party during the movement step.
					// If so, fall through to the graveyard check below.
					if (!_check_for_wipe()) {
						DEBUG_LOGF("Starting encounter for room {}", room_id);

						const auto outcome{_start_combat(EncounterOrigin::SEEDED_ROOM, room_id)};

						if (outcome.result == CombatResult::ABORT)
							return _abort();

						// The seeded encounter is spent on victory or peaceful departure,
						// regardless of whether the party opens or leaves the chest.
						if (outcome.result == CombatResult::VICTORY || outcome.result == CombatResult::PEACEFUL)
							_ctx.game->state->clear_room_encounter(room_id);

						// Seeded treasure is only offered after VICTORY, not on escape
						// or a friendly group that leaves in peace. Random fights have no chest.
						if (outcome.result == CombatResult::VICTORY && outcome.reward_id && !_check_for_wipe()) {
							if (_start_chest(*outcome.reward_id, outcome.gold_multiplier) == ABORT_GAME)
								return _abort();
						}

						// Continue processing the destination tile only if the party survives.
						if (!_check_for_wipe())
							(void)_process_current_tile();

						fade_in(
							[this] {
								_ctx.ui->display_engine();
							},
							QUICK_FADE);
					}
				} else if (RANDOM_ENCOUNTER_CHANCE_PER_THOUSAND > 0u && !_check_for_wipe() &&
						   !_ctx.ui->popup_manager->active() && !_pending_chute && !_pending_elevator &&
						   !_ctx.controller->has_flag("want_return_to_town") &&
						   _ctx.random->get(0u, 999u) < RANDOM_ENCOUNTER_CHANCE_PER_THOUSAND) {

					// One roll per movement/turn input, AFTER pass_turn().
					// Random victories never create a chest.
					DEBUG_LOG("Random encounter triggered");
					const auto outcome{_start_combat(EncounterOrigin::RANDOM)};
					if (outcome.result == CombatResult::ABORT)
						return _abort();

					fade_in(
						[this] {
							_ctx.ui->display_engine();
						},
						QUICK_FADE);
				}
			}
		}

		// Frame/game-state processing from here

		// Complete pending timed transitions
		if (_pending_elevator && std::chrono::steady_clock::now() >= _pending_elevator->execute_at) {

			const auto depth{_pending_elevator->depth};

			_pending_elevator.reset();

			_ctx.ui->clear_transient();

			_take_elevator(depth);
		}

		if (_pending_chute && std::chrono::steady_clock::now() >= _pending_chute->execute_at) {

			const auto depth{_pending_chute->depth};
			const auto loc{_pending_chute->loc};

			_pending_chute.reset();

			_ctx.ui->clear_transient();

			// Now actually fall through the chute
			_go_to_location(depth, loc, Enums::Map::Direction::NORTH);

			_ctx.controller->set_can_undo(false);

			// And only now process the destination tile message
			const auto &destination_tile{_ctx.game->state->level->at(loc)};

			(void)_check_for_tile_message(destination_tile);
		}

		// Popups block gameplay and module transitions, but they do not block rendering/ticking
		if (!_ctx.ui->popup_manager->active()) {

			// Check for return-to-town teleport
			if (_ctx.controller->has_flag("want_return_to_town")) {
				_ctx.controller->unset_flag("want_return_to_town");

				return _go_back_to_town();
			}

			// Check for party wipe
			if (_check_for_wipe()) {

				_ctx.audio->set_track(Enums::Audio::Track::GRAVEYARD);
				const auto result{_graveyard->start()};
				_graveyard->stop();

				if (result == ABORT_GAME)
					return _abort();

				fade_in(
					[this] {
						_ctx.ui->display_engine();
					},
					QUICK_FADE);

				const auto party{_ctx.game->state->get_party_characters()};
				const auto loc{_ctx.game->state->get_player_pos()};
				const auto depth{_ctx.game->state->get_depth()};

				for (auto &[id, character] : _ctx.game->characters) {

					if (std::find(party.begin(), party.end(), id) != party.end()) {

						// We can't set status simply to MAZE because MALOR into Rock already sets status to LOST
						if (character.get_status() != Enums::Character::Status::LOST) {
							character.set_location(Enums::Character::Location::MAZE);
						}

						character.coordinate = loc;
						character.depth = depth;

						character.set_current_hp(0);
					}
				}

				_ctx.game->state->clear_party();
				_ctx.game->save_game();

				return LEAVE_MAZE;
			}

			// Check for child modules
			if (_ctx.controller->wants(Enums::Screen::OPTIONS)) {

				const auto result{_options->start(true)};
				_options->stop();

				if (result == ABORT_GAME)
					return _abort();

				fade_in(
					[this] {
						_ctx.ui->display_engine();
					},
					QUICK_FADE);

			} else if (_ctx.controller->wants(Enums::Screen::REORDER)) {

				const auto result{_reorder->start(REORDER_MODE_CAMP)};

				_reorder->stop(REORDER_MODE_CAMP);

				if (result == ABORT_GAME)
					return _abort();

			} else if (_ctx.controller->wants(Enums::Screen::INSPECT)) {

				const auto result{_inspect->start(INSPECT_MODE_BASE | INSPECT_MODE_ACTIONS,
												  _ctx.game->state->get_party_char(1).value())};

				if (result == ABORT_GAME)
					return _abort();

				_inspect->stop(INSPECT_MODE_BASE | INSPECT_MODE_ACTIONS);

				if (const auto outcome{_ctx.game->spellcasting().take_malor_outcome()}) {

					handle_malor_outcome(*outcome);

					continue;
				}
			}

			// Check for stairs
			if (_ctx.ui->popup_manager->consume_accepted("dialog_stairs_up")) {

				if (_ctx.game->state->get_depth() == -1)
					return _go_back_to_town();

				_go_up_a_level();

			} else if (_ctx.ui->popup_manager->consume_accepted("dialog_stairs_down")) {

				_go_down_a_level();
			}

			// Check for Elevator
			if (_ctx.controller->has_flag("want_take_elevator")) {

				const auto depth{_ctx.controller->get_selected("elevator_selected")};

				_ctx.controller->unset_flag("want_take_elevator");

				_ctx.ui->show_transient(_ctx.get_string("POP_UP_ELEVATOR"), 1s, TransientWidth::FIT_TEXT,
										TransientMode::UNTIL_EXPIRY);

				_pending_elevator =
					PendingElevator{.depth = depth, .execute_at = std::chrono::steady_clock::now() + 1s};
			}

			if (const auto result{_ctx.ui->popup_manager->consume_result("dialog_search")}) {

				using enum DrawableResult;

				if (*result == ACCEPTED) {

					if (_search_event()) {

						// Start Murphy's Ghost encounter here (only encounter to happen after a search)
						DEBUG_LOG("MURPHY'S GHOSTS!");
					}

				} else if (*result == CANCELLED) {

					// Player selected No: no search, no encounter
					_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);
				}
			}

			// Handle quitting expedition
			if (_ctx.controller->has_flag("want_quit_expedition")) {

				auto party{_ctx.game->state->get_party_characters()};
				const auto loc{_ctx.game->state->get_player_pos()};
				const auto depth{_ctx.game->state->get_depth()};

				for (auto &[id, character] : _ctx.game->characters) {

					if (std::find(party.begin(), party.end(), id) != party.end()) {

						character.set_location(Enums::Character::Location::MAZE);
						character.coordinate = loc;
						character.depth = depth;
					}
				}

				_ctx.controller->set_busy(true);
				_ctx.game->save_game();
				_ctx.controller->set_busy(false);

				_ctx.game->state->clear_party();

				return LEAVE_MAZE;
			}
		}

		// Clear completed tile message state
		if (_ctx.ui->popup_manager->consume_completed("message_tile")) {

			if (const auto result{_handle_completed_tile_event()})
				return *result;
		}

		// Always render/tick, including while a popup/modal/dialog is active
		_ctx.ui->display_engine();
		_ctx.tick();
	}

	return LEAVE_MAZE;
}

auto Sorcery::Engine::stop() -> int {

	_ctx.controller->unset_flag("in_engine");

	_ctx.images->unload_all();

	return 0;
}

auto Sorcery::Engine::_abort() -> int {

	// Discard any active popup workflow.
	_ctx.ui->close_all_popups();
	_ctx.controller->clear_modal_flags();

	// Discard any engine overlays/transitions.
	_ctx.ui->clear_transient();

	_pending_elevator.reset();
	_pending_chute.reset();
	_pending_seeded_room.reset();

	// Do not carry a partially processed tile event into another expedition.
	_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);

	return ABORT_GAME;
}

auto Sorcery::Engine::_tile_explored(const Coordinate loc) const -> bool {

	const auto depth{_ctx.game->state->get_depth()};
	const auto it{_ctx.game->state->explored.find(depth)};

	if (it == _ctx.game->state->explored.end())
		return false;

	return it->second.at(loc);
}

auto Sorcery::Engine::_set_tile_explored(const Coordinate loc) -> void {

	const auto depth{_ctx.game->state->get_depth()};
	_ctx.game->state->explored[depth].set(loc);
}

auto Sorcery::Engine::_go_to_location(const int depth, const Coordinate loc, const Enums::Map::Direction dir) -> void {

	Level level{_ctx.resources->levels->get(depth).value()};
	const auto previous_depth{_ctx.game->state->get_depth()};
	_ctx.game->state->set_current_level(&level);
	_ctx.game->state->set_player_pos(loc);
	_ctx.game->state->set_player_prev_depth(_ctx.game->state->get_depth());
	_ctx.game->state->set_depth(depth);
	_ctx.game->state->set_player_facing(dir);
	_set_tile_explored(_ctx.game->state->get_player_pos());

	if (depth != previous_depth)
		_seed_room_encounters();
}

auto Sorcery::Engine::_start_expedition(const int mode) -> void {

	_pending_seeded_room.reset();

	_ctx.controller->set_last_dir(Enums::Map::Direction::NO_DIRECTION);
	_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);
	_ctx.controller->set_can_undo(false);
	_ctx.controller->set_monochrome(_ctx.get_config(Enums::Config::Options::CGA_GRAPHICS));

	//_ctx.controller->set_flag("show_automap");
	_ctx.controller->set_flag("interface_party_panel");
	_ctx.controller->set_flag("interface_ui");

	if (!_tile_explored(_ctx.game->state->get_player_pos()))
		_set_tile_explored(_ctx.game->state->get_player_pos());

	if (mode & EXPEDITION_GOTO) {
		// Check we have an override to go to a specific placein the maze
		const auto goto_depth{std::stoi(_ctx.get_config("Debug", "quick_start_depth"))};
		const auto goto_loc{Coordinate{std::stoi(_ctx.get_config("Debug", "quick_start_x")),
									   std::stoi(_ctx.get_config("Debug", "quick_start_y"))}};
		const auto goto_dir{static_cast<Enums::Map::Direction>(std::stoi(_ctx.get_config("Debug", "quick_start_dir")))};

		_go_to_location(goto_depth, goto_loc, goto_dir);

		_ctx.ui->close_all_popups();

	} else {

		// Hide any other modals that might be showing
		_ctx.ui->close_all_popups();

		(void)_process_current_tile();
	}

	if (!_ctx.game->state->room_encounters_seeded())
		_seed_room_encounters();
}

// Remember Y is reversed
auto Sorcery::Engine::_move_forward() -> bool {

	const auto from{_ctx.game->state->get_player_pos()};
	const auto direction{_ctx.game->state->get_player_facing()};
	const auto to{_movement_destination(from, direction)};

	const auto &this_tile{_ctx.game->state->level->at(from)};

	if (!this_tile.walkable(direction)) {

		_ctx.ui->show_transient(_ctx.get_string("POPUP_OUCH"));

		return false;
	}

	_move_player_to(to);

	_ctx.controller->set_last_dir(Enums::Map::Direction::NORTH);

	(void)_process_tile_entry(from, to);

	return true;
}

auto Sorcery::Engine::_check_for_tile_message(const Tile &tile) -> bool {

	auto event{tile.has_event()};

	if (!event || *event == Enums::Map::Event::NO_EVENT)
		return false;

	using enum Enums::Map::Event;
	using enum Enums::Items::TypeID;

	if (*event == WERDNA_SIGN_IN && _ctx.game->party_has_item(AMULET_OF_WERDNA)) {

		event = WERDNA_SIGN_OUT;
	}

	if (_skip_tile_event(*event))
		return false;

	_show_tile_message(*event);

	return true;
}

auto Sorcery::Engine::_go_back_to_town() -> int {

	using enum Enums::Items::TypeID;

	if (!_check_for_wipe() && _ctx.game->party_has_item(AMULET_OF_WERDNA)) {

		const auto result{_victory->start()};

		_victory->stop();

		if (result == ABORT_GAME)
			return _abort();

		// Remove Amulet
		_ctx.game->remove_party_item(AMULET_OF_WERDNA);

		// Grant Gold and XP
		_ctx.game->grant_party_members_gold(50000);
		_ctx.game->grant_party_members_xp(50000);

		// Grant Chevron Award
		_ctx.game->set_party_members_wiz_1_award(true);
	}

	// Cure poison for every character returning to town
	for (const auto character_id : _ctx.game->state->get_party_characters()) {
		auto &character{_ctx.game->characters.at(character_id)};
		character.set_poisoned_rate(0);
	}

	_ctx.game->state->set_latumapic(false);
	_ctx.game->state->set_maporfic(false);
	_ctx.game->state->set_lit(0);

	_ctx.controller->set_busy(true);
	_ctx.game->save_game();
	_ctx.controller->set_busy(false);

	return RETURN_TO_TOWN;
}
auto Sorcery::Engine::_go_down_a_level() -> void {

	if (const auto tile{_ctx.game->state->level->at(_ctx.game->state->get_player_pos())}; tile.has_stairs()) {

		auto destination{tile.has_stairs().value()};
		auto to_level{destination.to_level};

		// Floors are negative
		if (to_level < 0) {
			Level level{_ctx.resources->levels->get(to_level).value()};
			_ctx.game->state->set_current_level(&level);
			_ctx.game->state->set_player_pos(destination.to_loc);
			_ctx.game->state->set_player_prev_depth(_ctx.game->state->get_depth());
			_ctx.game->state->set_depth(to_level);
			_set_tile_explored(_ctx.game->state->get_player_pos());

			_ctx.controller->unset_flag("want_take_stairs_down");
		}
	}
}

auto Sorcery::Engine::_go_up_a_level() -> void {

	if (const auto tile{_ctx.game->state->level->at(_ctx.game->state->get_player_pos())}; tile.has_stairs()) {

		auto destination{tile.has_stairs().value()};
		auto to_level{destination.to_level};

		// Floors are negative
		if (to_level < 0) {
			Level level{_ctx.resources->levels->get(to_level).value()};
			_ctx.game->state->set_current_level(&level);
			_ctx.game->state->set_player_pos(destination.to_loc);
			_ctx.game->state->set_player_prev_depth(_ctx.game->state->get_depth());
			_ctx.game->state->set_depth(to_level);
			_set_tile_explored(_ctx.game->state->get_player_pos());
		}
	}
}

auto Sorcery::Engine::_move_backward() -> bool {

	const auto from{_ctx.game->state->get_player_pos()};
	const auto facing{_ctx.game->state->get_player_facing()};
	const auto direction{_opposite_direction(facing)};
	const auto to{_movement_destination(from, direction)};

	const auto &this_tile{_ctx.game->state->level->at(from)};

	if (!this_tile.walkable(direction))
		return false;

	_move_player_to(to);

	_ctx.controller->set_last_dir(Enums::Map::Direction::SOUTH);

	(void)_process_tile_entry(from, to);

	return true;
}

auto Sorcery::Engine::_turn_left() -> void {

	switch (_ctx.game->state->get_player_facing()) {
		using enum Enums::Map::Direction;
	case NORTH:
		_ctx.game->state->set_player_facing(WEST);
		break;
	case SOUTH:
		_ctx.game->state->set_player_facing(EAST);
		break;
	case EAST:
		_ctx.game->state->set_player_facing(NORTH);
		break;
	case WEST:
		_ctx.game->state->set_player_facing(SOUTH);
		break;
	default:
		break;
	}

	_ctx.controller->set_last_dir(Enums::Map::Direction::WEST);
	_ctx.controller->set_can_undo(false);

	const auto at{_ctx.game->state->get_player_pos()};
	if (_ctx.game->state->level->at(at).has_spinner()) {

		auto new_facing{static_cast<Enums::Map::Direction>(_ctx.get_random(Enums::System::Random::ZERO_TO_3))};
		_ctx.game->state->set_player_facing(new_facing);

		DEBUG_LOG("Player triggered spinner");
	}
}

auto Sorcery::Engine::_turn_right() -> void {

	switch (_ctx.game->state->get_player_facing()) {
		using enum Enums::Map::Direction;
	case NORTH:
		_ctx.game->state->set_player_facing(EAST);
		break;
	case SOUTH:
		_ctx.game->state->set_player_facing(WEST);
		break;
	case EAST:
		_ctx.game->state->set_player_facing(SOUTH);
		break;
	case WEST:
		_ctx.game->state->set_player_facing(NORTH);
		break;
	default:
		break;
	}

	_ctx.controller->set_last_dir(Enums::Map::Direction::EAST);
	_ctx.controller->set_can_undo(false);

	const auto at{_ctx.game->state->get_player_pos()};
	if (_ctx.game->state->level->at(at).has_spinner()) {

		auto new_facing{static_cast<Enums::Map::Direction>(_ctx.get_random(Enums::System::Random::ZERO_TO_3))};
		_ctx.game->state->set_player_facing(new_facing);

		DEBUG_LOG("Player triggered spinner");
	}
}

auto Sorcery::Engine::_turn_around() -> void {

	switch (_ctx.game->state->get_player_facing()) {
		using enum Enums::Map::Direction;
	case NORTH:
		_ctx.game->state->set_player_facing(SOUTH);
		break;
	case SOUTH:
		_ctx.game->state->set_player_facing(NORTH);
		break;
	case EAST:
		_ctx.game->state->set_player_facing(WEST);
		break;
	case WEST:
		_ctx.game->state->set_player_facing(EAST);
		break;
	default:
		break;
	}

	_ctx.controller->set_last_dir(Enums::Map::Direction::SOUTH);
	_ctx.controller->set_can_undo(false);

	const auto at{_ctx.game->state->get_player_pos()};
	if (_ctx.game->state->level->at(at).has_spinner()) {

		auto new_facing{static_cast<Enums::Map::Direction>(_ctx.get_random(Enums::System::Random::ZERO_TO_3))};
		_ctx.game->state->set_player_facing(new_facing);

		DEBUG_LOG("Player triggered spinner");
	}
}

auto Sorcery::Engine::_pit_oops() -> void {

	std::vector<int> deaths{};
	deaths.clear();

	auto party{_ctx.game->state->get_party_characters()};
	for (auto &[id, character] : _ctx.game->characters) {
		if (std::find(party.begin(), party.end(), id) != party.end()) {

			const auto chance{
				(character.get_cur_attr(Enums::Character::Attribute::AGILITY) - _ctx.game->state->get_depth()) * 4};
			const auto roll(_ctx.get_random(Enums::System::Random::D100));
			//_ctx.game->state->add_log_dice_roll(
			//	fmt::format("{:>16} - {}", character.get_name(), "Avoid Pit"),
			//	100, roll, chance);
			if (roll < chance) {

				// Damage is avoided

			} else {

				// Now in the original Apple 2 version, pit damage is based upon
				// 3 extra values stored in the square in the TMaze records -
				// AUX0, AUX1, and AUX2. Thanks to the data extraction by Tommy
				// Ewers, the relevant values for each pit in the game are 0, 8
				// and depth respectively. This is a long-winded way of saying
				// that the pit damage (calculated in APIT and ROCKWATR) is 0 +
				// (depth * d8), i.e. a d8 for level depth.

				// Inflict damage! (remember depth is negative here and positve
				// in original wizardry)
				auto pit_damage{0U};
				const auto dice{std::abs(_ctx.game->state->get_depth())};
				for (int i = 1; i <= dice; i++)
					pit_damage += _ctx.get_random(Enums::System::Random::D8);

				//_ctx.game->state->add_log_message(
				//	fmt::format(
				//		"{} fell into a pit and took {} points of damage!",
				//		character.get_name(), pit_damage),
				//	IMT::GAME);

				if (const auto alive{character.damage(pit_damage)}; !alive) {

					// Oh dear, death from a pit!
					//_game->state->add_log_message(
					//	fmt::format("{} has died!", character.get_name()),
					//	IMT::GAME);
					deaths.emplace_back(id);
				}
			}
		}
	}

	if (!deaths.empty()) {

		// need to display a character has died dialog
	}
}

// Will return true in the event of a wipe
auto Sorcery::Engine::_check_for_wipe() const -> bool {

	const auto party{_ctx.game->state->get_party_characters()};
	for (auto &[id, character] : _ctx.game->characters) {
		if (std::find(party.begin(), party.end(), id) != party.end()) {
			using enum Enums::Character::Status;
			if ((character.get_status() == OK) || (character.get_status() == AFRAID) ||
				(character.get_status() == SILENCED))
				return false;
		}
	}

	return true;
}

auto Sorcery::Engine::_opposite_direction(const Enums::Map::Direction direction) const -> Enums::Map::Direction {

	using enum Enums::Map::Direction;

	switch (direction) {
	case NORTH:
		return SOUTH;
	case SOUTH:
		return NORTH;
	case EAST:
		return WEST;
	case WEST:
		return EAST;
	default:
		return NO_DIRECTION;
	}
}

auto Sorcery::Engine::_movement_destination(const Coordinate origin, const Enums::Map::Direction direction) const
	-> Coordinate {

	auto destination{origin};

	using enum Enums::Map::Direction;

	switch (direction) {
	case NORTH:
		++destination.y;
		break;

	case SOUTH:
		--destination.y;
		break;

	case EAST:
		++destination.x;
		break;

	case WEST:
		--destination.x;
		break;

	default:
		break;
	}

	if (destination.x < 0)
		destination.x = MAP_SIZE - 1;
	else if (destination.x >= MAP_SIZE)
		destination.x = 0;

	if (destination.y < 0)
		destination.y = MAP_SIZE - 1;
	else if (destination.y >= MAP_SIZE)
		destination.y = 0;

	return destination;
}

auto Sorcery::Engine::_move_player_to(const Coordinate destination) -> void {

	const auto depth{_ctx.game->state->get_depth()};

	_ctx.game->state->set_player_prev_depth(depth);
	_ctx.game->state->set_depth(depth);
	_ctx.game->state->set_player_pos(destination);

	_ctx.controller->set_can_undo(true);
}
auto Sorcery::Engine::_take_elevator(const int depth) -> void {

	const auto current_depth{_ctx.game->state->get_depth()};

	if (depth >= 0 || depth < -9)
		return;

	if (depth == current_depth)
		return;

	const auto loc{_ctx.game->state->get_player_pos()};

	const auto facing{_ctx.game->state->get_player_facing()};

	// DEBUG_LOGF("Taking elevator from depth {} to depth {}", current_depth, depth);

	_go_to_location(depth, loc, facing);

	_ctx.controller->set_can_undo(false);

	const auto new_loc{_ctx.game->state->get_player_pos()};

	const auto &tile{_ctx.game->state->level->at(new_loc)};

	if (const auto elevator{tile.has_elevator()})
		_show_elevator_modal(*elevator);
}

auto Sorcery::Engine::_handle_completed_tile_event() -> std::optional<int> {

	const auto event_type{_ctx.controller->get_last_event()};

	if (event_type == Enums::Map::Event::NO_EVENT)
		return std::nullopt;

	const auto event{_ctx.game->get_event(event_type)};

	if (event.go_town_after) {

		_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);

		return _go_back_to_town();
	}

	if (event.go_back_after) {

		_move_backward();

		_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);

		return std::nullopt;
	}

	if (event.search_after) {

		_ctx.ui->popup_manager->open_dialog("engine_base_ui:dialog_search", Enums::Layout::DialogType::CONFIRM);

		return std::nullopt;
	}

	if (event.combat_after) {

		// Normal combat-after-message event.
		return std::nullopt;
	}

	if (event.give_item_after) {

		using enum Enums::Items::TypeID;

		switch (event_type) {

		case Enums::Map::Event::TREBOR_VOICE:

			// TODO: change this to give back the name of the character given an
			// item
			if (_ctx.game->give_party_item(BLUE_RIBBON, false)) {
				_ctx.ui->show_transient(_ctx.get_string("POP_UP_PARTY_FOUND_AN_ITEM"));
			}

			break;

		default:
			break;
		}

		_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);

		return std::nullopt;
	}

	// Plain message-only event is now finished.
	_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);

	return std::nullopt;
}

auto Sorcery::Engine::_search_event() -> bool {

	const auto event_type{_ctx.controller->get_last_event()};

	const auto event{_ctx.game->get_event(event_type)};

	using enum Enums::Map::Event;
	using enum Enums::Items::TypeID;

	const auto item_type = [&]() -> std::optional<Enums::Items::TypeID> {
		switch (event_type) {

		case OBTAIN_SILVER_KEY:
			return KEY_OF_SILVER;

		case OBTAIN_BRONZE_KEY:
			return KEY_OF_BRONZE;

		case OBTAIN_GOLD_KEY:
			return KEY_OF_GOLD;

		case OBTAIN_BEAR_STATUE:
			return STATUE_OF_BEAR;

		case OBTAIN_FROG_STATUE:
			return STATUE_OF_FROG;

		default:
			return std::nullopt;
		}
	}();

	if (item_type) {

		for (const auto char_id : _ctx.game->state->get_party_characters()) {

			auto &character{_ctx.game->characters.at(char_id)};

			if (character.inventory.get_empty_slots() == 0)
				continue;

			character.inventory.add_type(_ctx.resources->items->get(*item_type), false);

			_ctx.ui->show_transient(
				std::format("{} {}", character.get_name(), _ctx.get_string("POP_UP_FOUND_AN_ITEM")));

			break;
		}
	}

	const auto combat_after{event.combat_after};

	_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);

	return combat_after;
}

auto Sorcery::Engine::_show_tile_message(const Enums::Map::Event event) -> void {

	_ctx.controller->set_last_event(event);
	_ctx.ui->popup_manager->open_message("engine_base_ui:message_tile", _ctx.ui->load_message(event), event);
}

auto Sorcery::Engine::_skip_tile_event(const Enums::Map::Event event) const -> bool {

	using enum Enums::Map::Event;
	using enum Enums::Items::TypeID;

	switch (event) {

	case NEED_SILVER_KEY:
		return _ctx.game->party_has_item(KEY_OF_SILVER);
	case NEED_BRONZE_KEY:
		return _ctx.game->party_has_item(KEY_OF_BRONZE);
	case NEED_GOLD_KEY:
		return _ctx.game->party_has_item(KEY_OF_GOLD);
	case NEED_BEAR_STATUE:
		return _ctx.game->party_has_item(STATUE_OF_BEAR);
	case NEED_FROG_STATUE:
		return _ctx.game->party_has_item(STATUE_OF_FROG);
	case NEED_BLUE_RIBBON:
		return _ctx.game->party_has_item(BLUE_RIBBON);
	case LARGE_DESK:
		return _ctx.game->party_has_item(BLUE_RIBBON);
	case TREBOR_VOICE:
		return _ctx.game->party_has_item(BLUE_RIBBON);

	default:
		return false;
	}
}

// Handle the guaranteed combats on Level 4!
auto Sorcery::Engine::_triggers_guaranteed_encounter(const int depth, const Coordinate from,
													 [[maybe_unused]] const Coordinate to) const -> bool {

	return depth == -4 && from == Coordinate{10, 15};
}

auto Sorcery::Engine::_process_current_tile() -> bool {

	const auto loc{_ctx.game->state->get_player_pos()};
	const auto &tile{_ctx.game->state->level->at(loc)};
	_apply_tile_environment(tile);

	// Once-per-delve / special combat events
	if (const auto event{tile.has_event()}; event) {

		using enum Enums::Map::Event;
		using enum Enums::Items::TypeID;

		switch (*event) {

		case DEADLY_RING_COMBAT:

			if (_ctx.game->party_has_item(BLUE_RIBBON))
				return true;

			DEBUG_LOG("Player triggered deadly ring combat");

			_ctx.game->state->level->clear_event(loc);

			// Start specific Deadly Ring combat here

			return true;

		case FIRE_DRAGONS_COMBAT:

			DEBUG_LOG("Player triggered fire dragons combat");

			_ctx.game->state->level->clear_event(loc);

			// Start specific Fire Dragons combat here

			return true;

		case WERDNA_COMBAT:

			if (_ctx.game->party_has_item(AMULET_OF_WERDNA))
				return true;

			DEBUG_LOG("Player triggered Werdna combat");

			// Do not clear this event: possession of the amulet suppresses repeat combat.

			// Start specific Werdna combat here

			return true;

		default:
			break;
		}
	}

	if (!_tile_explored(loc))
		_set_tile_explored(loc);

	// Stairs
	using enum Enums::Tile::Features;

	if (_ctx.game->state->level->stairs_at(loc)) {

		if (tile.has(LADDER_UP) || tile.has(STAIRS_UP))
			_ctx.ui->popup_manager->open_dialog("engine_base_ui:dialog_stairs_up", Enums::Layout::DialogType::CONFIRM);

		else if (tile.has(LADDER_DOWN) || tile.has(STAIRS_DOWN))
			_ctx.ui->popup_manager->open_dialog("engine_base_ui:dialog_stairs_down",
												Enums::Layout::DialogType::CONFIRM);
	}

	// Elevators / chute / teleport / spinner / pit / message
	if (const auto elevator{tile.has_elevator()}) {
		_show_elevator_modal(*elevator);
	} else if (const auto destination{tile.has_chute()}) {

		DEBUG_LOG("Player triggered chute");

		_ctx.ui->show_transient(_ctx.get_string("DIALOG_CHUTE"), std::chrono::seconds{2}, TransientWidth::FIT_TEXT,
								TransientMode::UNTIL_EXPIRY);

		_pending_chute = PendingChute{.depth = destination->to_level,
									  .loc = destination->to_loc,
									  .execute_at = std::chrono::steady_clock::now() + std::chrono::seconds{2}};

		return true;

	} else if (const auto destination{tile.has_teleport()}) {

		DEBUG_LOG("Player triggered teleporter");

		if (destination->to_level == 0) {

			_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);
			_ctx.controller->set_flag("want_return_to_town");

			return true;

		} else if (destination->to_level == _ctx.game->state->get_depth()) {

			_ctx.game->state->set_player_pos(destination->to_loc);
			_ctx.controller->set_can_undo(false);
			const auto &destination_tile{_ctx.game->state->level->at(destination->to_loc)};
			if (_check_for_tile_message(destination_tile))
				_ctx.ui->clear_transient();

			return true;
		} else {

			_ctx.game->state->set_player_prev_depth(_ctx.game->state->get_depth());
			_ctx.game->state->set_depth(destination->to_level);
			_ctx.game->state->set_player_pos(destination->to_loc);
			_ctx.controller->set_can_undo(false);

			return true;
		}

	} else if (tile.has_spinner()) {

		const auto new_facing{static_cast<Enums::Map::Direction>(_ctx.get_random(Enums::System::Random::ZERO_TO_3))};

		_ctx.game->state->set_player_facing(new_facing);

		DEBUG_LOG("Player triggered spinner");

		return true;

	} else if (tile.has_pit()) {

		_ctx.ui->show_transient(_ctx.get_string("POPUP_PIT"));

		DEBUG_LOG("Player triggered pit");

		_pit_oops();

		return true;

	} else {

		(void)_check_for_tile_message(tile);
	}

	return true;
}

auto Sorcery::Engine::_apply_tile_environment(const Tile &tile) -> void {

	using enum Enums::Tile::Properties;

	if (tile.is(DARKNESS) && _ctx.game->state->get_lit() > 0) {

		_ctx.game->state->set_lit(0);

		DEBUG_LOG("Darkness extinguished magical light");
	}
}

auto Sorcery::Engine::_process_tile_entry(const Coordinate from, const Coordinate to) -> bool {

	auto &state{*_ctx.game->state};
	const auto depth{state.get_depth()};

	// Preserve existing guaranteed encounters.
	if (_triggers_guaranteed_encounter(depth, from, to)) {

		DEBUG_LOG("Player triggered guaranteed encounter");

		// Start/schedule encounter here

		return true;
	}

	const auto from_room{state.level->room_at(from)};
	const auto to_room{state.level->room_at(to)};

	if (to_room && from_room != to_room && state.has_room_encounter(*to_room)) {

		DEBUG_LOGF("Player triggered seeded encounter in room {} on level {}", *to_room, depth);

		_pending_seeded_room = *to_room;

		return true;
	}

	// Continue processing ordinary tile events.
	return _process_current_tile();
}

// Generate a dungeon encounter and consume optional one-shot test overrides.
// Scripted and alarm encounters can later supply specific monster groups.
auto Sorcery::Engine::_start_combat(const EncounterOrigin origin, const std::optional<std::size_t> room_id)
	-> CombatOutcome {

	EncounterGenerator generator{*_ctx.resources->monsters, *_ctx.resources->encounters};
	CombatRequest request{
		.encounter = generator.generate_for_depth(_ctx.game->state->get_depth()), .origin = origin, .room_id = room_id};

	const auto take_selection = [this](const std::string_view name) -> std::optional<int> {
		if (!_ctx.controller->has_selected(name))
			return std::nullopt;

		const auto value{_ctx.controller->get_selected(name)};
		_ctx.controller->unset_selected(name);
		return value;
	};

	// 0 = hostile, 1 = friendly.
	if (const auto v{take_selection("debug_combat_friendly")}; v && (*v == 0 || *v == 1))
		request.overrides.friendly = (*v == 1);

	// 0 = no surprise, 1 = party surprise, 2 = monster surprise.
	if (const auto v{take_selection("debug_combat_surprise")}; v && *v >= 0 && *v <= 2)
		request.overrides.surprise = static_cast<SurpriseSide>(*v);

	// 0 = fight, 1 = leave in peace, if the encounter is friendly.
	if (const auto v{take_selection("debug_combat_friendly_decision")}; v && *v >= 0 && *v <= 1)
		request.overrides.friendly_decision = static_cast<FriendlyDecision>(*v);

	// 1..20 normal placeholder rounds, plus any surprise round.
	if (const auto v{take_selection("debug_combat_rounds")}; v && *v >= 1 && *v <= 20)
		request.overrides.placeholder_rounds = static_cast<unsigned int>(*v);

	// 0 = choose commands interactively, 1 = automate placeholder rounds.
	if (const auto v{take_selection("debug_combat_input_mode")}; v && *v >= 0 && *v <= 1)
		request.overrides.input_mode = static_cast<CombatInputMode>(*v);

	// CombatResult values: victory=0, peaceful=1, escaped=2, party_wipe=3, abort=4.
	if (const auto v{take_selection("debug_combat_result")}; v && *v >= 0 && *v <= 4)
		request.overrides.result = static_cast<CombatResult>(*v);

	// In Wizardry's data, reward 1 is the ordinary encounter table and reward 2
	// is the seeded/room treasure table. Only a chest-type reward opens a chest.
	// Capture this before Combat takes ownership of the encounter.
	std::optional<unsigned int> seeded_chest{};
	if (origin == EncounterOrigin::SEEDED_ROOM && !request.encounter.groups().empty()) {
		const auto monster_type{_ctx.resources->monsters->get(request.encounter.groups().front().type_id())};
		const auto treasure_id{std::get<1>(monster_type.get_rewards())};
		if (_ctx.resources->rewards->contains(treasure_id) && _ctx.resources->rewards->get(treasure_id).has_chest())
			seeded_chest = treasure_id;
	}

	auto outcome{_combat->start(std::move(request))};
	_combat->stop();
	if (origin == EncounterOrigin::SEEDED_ROOM && outcome.result == CombatResult::VICTORY)
		outcome.reward_id = seeded_chest;
	return outcome;
}

auto Sorcery::Engine::_start_chest(const unsigned int reward_id, const unsigned int gold_multiplier) -> int {

	const auto &definition{_ctx.resources->rewards->get(reward_id)};
	if (!definition.has_chest()) {
		DEBUG_LOGF("Reward {} does not contain a chest", reward_id);
		return 0;
	}

	// Create the reward exactly once for this chest session.
	RewardGenerator generator{*_ctx.random, *_ctx.resources->rewards};
	const auto result{_chest->start(generator.generate(reward_id, gold_multiplier), definition.get_trap_mask())};
	_chest->stop();

	if (result != Enums::Chests::Result::ABORT)
		_ctx.controller->go_to(Enums::Screen::ENGINE);

	switch (result) {

	case Enums::Chests::Result::OPENED: {
		const auto treasure{_chest->take_reward()};
		if (!treasure || _check_for_wipe())
			return 0;

		const auto award{_ctx.game->award_reward(*treasure)};
		DEBUG_LOGF("Reward {}: {} gold distributed, {} items obtained, {} lost", reward_id, award.gold_awarded,
				   award.items_awarded.size(), award.items_lost.size());

		// Present each reward in turn, using the ordinary single-line transient.
		if (award.gold_recipients > 0)
			_ctx.ui->queue_transient(std::format("Each survivor gets {} g.p.", award.gold_per_character),
									 std::chrono::seconds{2}, TransientWidth::FIT_TEXT, TransientMode::UNTIL_EXPIRY);

		for (const auto &[character_id, item_id] : award.items_awarded) {
			const auto &character{_ctx.game->characters.at(character_id)};
			const auto &item_type{_ctx.resources->items->get(item_id)};

			_ctx.ui->queue_transient(std::format("{} found a {}", character.get_name(), item_type.get_unknown_name()),
									 std::chrono::seconds{2}, TransientWidth::FIT_TEXT, TransientMode::UNTIL_EXPIRY);
		}

		return 0;
	}

	case Enums::Chests::Result::LEFT:
		return 0;

	case Enums::Chests::Result::ABORT:
		return _abort();

	case Enums::Chests::Result::TELEPORTED: {

		auto &state{*_ctx.game->state};
		const auto first{state.level->wrap_bottom_left()};
		const auto size{state.level->wrap_size()};

		// Find a valid destination on the current floor.
		for (auto attempt{0}; attempt < 400; ++attempt) {

			const Coordinate destination{
				first.x + static_cast<int>(_ctx.random->get(0u, static_cast<unsigned int>(size.w - 1))),
				first.y + static_cast<int>(_ctx.random->get(0u, static_cast<unsigned int>(size.h - 1)))};

			if (state.level->at(destination).is(Enums::Tile::Properties::ROCK))
				continue;

			state.set_player_pos(destination);

			state.set_player_facing(
				static_cast<Enums::Map::Direction>(_ctx.get_random(Enums::System::Random::ZERO_TO_3)));

			_ctx.controller->set_can_undo(false);
			_set_tile_explored(destination);

			DEBUG_LOGF("Chest teleporter: party moved to {}, {} on level {}", destination.x, destination.y,
					   state.get_depth());

			return 0;
		}

		DEBUG_LOG("Chest teleporter: no valid destination found");
		return 0;
	}

	case Enums::Chests::Result::ALARMED:

		DEBUG_LOG("Chest alarm triggered: additional combat required");

		// Hook into the combat system when that is implemented.
		return 0;

	default:
		return 0;
	}
}

auto Sorcery::Engine::_show_elevator_modal(const Elevator &elevator) -> void {

	const auto top_elevator{elevator.top_depth == -1};

	if (top_elevator) {

		_ctx.ui->popup_manager->open_modal("global:modal_elevator_top");

		DEBUG_LOG("Player triggered top elevator");

	} else {

		_ctx.ui->popup_manager->open_modal("global:modal_elevator_bottom");

		DEBUG_LOG("Player triggered bottom elevator");
	}
}

auto Sorcery::Engine::handle_malor_outcome(const Magic::MalorOutcome outcome) -> void {

	using enum Magic::MalorOutcome;
	using enum Enums::Character::Status;

	const auto show_result = [&](const std::string_view line_1, const std::string_view line_2) {
		const auto text{std::format("{}\n{}", _ctx.get_string(line_1), _ctx.get_string(line_2))};

		// Reuse the runtime-text dialog path added for DUMAPIC/KANDI here
		_ctx.ui->popup_manager->open_dialog("global:dialog_spell_result", Enums::Layout::DialogType::OK, text);
	};

	const auto set_party_status = [&](const Enums::Character::Status status) {
		const auto party{_ctx.game->state->get_party_characters()};

		for (const auto id : party) {

			auto &character{_ctx.game->characters.at(id)};

			character.set_status(status);
			character.set_current_hp(0);
		}
	};

	switch (outcome) {

	case NONE:
		break;

	case BLOCKED:

		show_result("MALOR_BLOCK_1", "MALOR_BLOCK_2");

		break;

	case BOUNCED:

		show_result("MALOR_BOUNCED_1", "MALOR_BOUNCED_2");

		break;

	case CASTLE:

		_ctx.controller->set_last_event(Enums::Map::Event::NO_EVENT);
		_ctx.controller->set_flag("want_return_to_town");

		break;

	case DUNGEON: {

		const auto teleport{_ctx.game->spellcasting().take_malor_teleport()};

		if (!teleport)
			break;

		_go_to_location(teleport->depth, teleport->coordinate, _ctx.game->state->get_player_facing());
		_ctx.controller->set_can_undo(false);
		(void)_process_current_tile();

		break;
	}

	case MOAT:

		set_party_status(DEAD);
		show_result("MALOR_MOAT_1", "MALOR_MOAT_2");

		break;

	case MID_AIR:

		set_party_status(DEAD);
		show_result("MALOR_MID_AIR_1", "MALOR_MID_AIR_2");

		break;

	case INTO_ROCK:

		set_party_status(LOST);
		show_result("MALOR_ROCK_1", "MALOR_ROCK_2");

		break;

	case VOLCANO:

		set_party_status(LOST);
		show_result("MALOR_VOLCANO_1", "MALOR_VOLCANO_2");

		break;
	}
}

auto Sorcery::Engine::_seed_room_encounters() -> void {

	auto &state{*_ctx.game->state};

	state.seed_room_encounters(*_ctx.random);

	const auto &selected{state.seeded_room_encounters()};

	DEBUG_LOGF("Level {}: seeded {} of {} rooms", state.get_depth(), selected.size(), state.level->room_count());
}