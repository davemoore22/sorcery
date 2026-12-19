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

#include "core/controller/controller.hpp"
#include "core/context.hpp"					 // for Context
#include "core/controller/actionhandler.hpp" // for ControllerActionHandler
#include "core/controller/inputhandler.hpp"	 // for ControllerInputHandler
#include "core/controller/menuhandler.hpp"	 // for ControllerMenuHandler
#include "core/debug.hpp"					 // for DEBUG_LOGF, debug_logf
#include "core/enum.hpp"					 // for CharacterSlot, Screen (...
#include "display/render.hpp"				 // for Render
#include "display/ui/ui.hpp"				 // for UI
#include "game/game.hpp"					 // for Game
#include "resources/savestore.hpp"			 // for SaveStore
#include "types/meta.hpp"					 // for enum_name
#include <format>							 // for format
#include <initializer_list>					 // for initializer_list
#include <memory>							 // for unique_ptr, make_unique
#include <utility>							 // for pair, get, exchange

/// @brief
/// @param ctx
Sorcery::Controller::Controller(Context &ctx)
	: _ctx{ctx} {

	initialise();
	_game = nullptr;

	menus = std::make_unique<ControllerMenuHandler>(*this, ctx);
	input = std::make_unique<ControllerInputHandler>(*this, ctx);
	actions = std::make_unique<ControllerActionHandler>(*this, ctx);
}

/// @brief
Sorcery::Controller::~Controller() = default;

/// @brief
/// @return
auto Sorcery::Controller::initialise() -> void {

	_busy = false;
	_has_save = _ctx.saves->has_game();

	_abort = false;

	_go_back = false;

	// Store these flags (if set)
	// auto show_automap{_flags["show_automap"]};
	auto show_party_panel{_flags["interface_party_panel"]};
	auto show_ui{_flags["interface_ui"]};

	// TODO: are these needed?
	_flags.clear();
	_texts.clear();
	_selected.clear();
	_characters.clear();

	clear_input_modes();

	// Set default state (these must all be present and set to false/-1)

	clear_character(Enums::CharacterSlot::INSPECT);
	clear_character(Enums::CharacterSlot::RESTART);
	clear_character(Enums::CharacterSlot::STAY);
	clear_character(Enums::CharacterSlot::STORE);
	clear_character(Enums::CharacterSlot::TITHE);
	clear_character(Enums::CharacterSlot::PAY);
	clear_character(Enums::CharacterSlot::HELP);

	// Note that the show_* flags don't need to be preset
	for (const auto flag : {
			 "napping_finished",
			 "party_order_changed",
			 "recuperating_finished",
			 "select_previous_character",
			 "select_next_character",

			 "want_elevator_top",
			 "want_elevator_bottom",
			 "want_cannot_donate",
			 "want_continue_game",
			 "want_donate",
			 "want_drop",
			 "want_enter_maze",
			 "want_help",
			 "want_inspect",
			 "want_identify",
			 "want_equip",
			 "want_remove",
			 "want_invoke",
			 "want_spell",

			 "want_name",
			 "want_name_ok",
			 "want_not_enough_gold",
			 "want_new_game",
			 "want_quit_expedition",
			 "want_stay",
			 "want_tithe",
			 "want_trade",
			 "want_use",

			 "debug_ui",

			 "in_engine",
		 })
		unset_flag(flag);

	unset_text("heal_results");

	unset_text("heal_results");

	set_selected("bestiary_selected", 0);
	set_selected("spellbook_selected", 0);
	set_selected("museum_selected", 1);
	set_selected("class_selected", 8);
	set_selected("atlas_selected", 8);

	// set ui flags again
	//_flags["show_automap"] = show_automap;
	_flags["interface_party_panel"] = show_party_panel;
	_flags["interface_ui"] = show_ui;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::add_to_candidate_party(unsigned int value) -> void {

	_candidate_party.emplace_back(value);
}

/// @brief
/// @return
auto Sorcery::Controller::clear_candidate_party() -> void {

	_candidate_party.clear();
}

/// @brief
/// @return
auto Sorcery::Controller::get_candidate_party() -> std::vector<unsigned int> & {

	return _candidate_party;
}

/// @brief
/// @return
auto Sorcery::Controller::get_candidate_party() const -> const std::vector<unsigned int> & {

	return _candidate_party;
}

/// @brief
/// @return
auto Sorcery::Controller::get_last_event() const -> Enums::Map::Event {

	return _last_event;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_last_event(const Enums::Map::Event value) -> void {

	_last_event = value;
}

/// @brief
/// @return
auto Sorcery::Controller::get_last_dir() const -> Enums::Map::Direction {

	return _last_dir;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_last_dir(const Enums::Map::Direction value) -> void {

	_last_dir = value;
}

/// @brief
/// @return
auto Sorcery::Controller::get_flags() const -> std::string {

	std::string output{};
	for (const auto &flag : _flags)
		output.append(std::format("{:>26}: {}\n", flag.first, flag.second));

	return output;
}

/// @brief
/// @return
auto Sorcery::Controller::get_characters() const -> std::string {

	std::string output{};
	for (const auto &character : _characters)
		output.append(std::format("{:>26}: {}\n", enum_name(character.first), character.second));

	return output;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_monochrome(const bool value) -> void {

	_monochrome = value;
	_ctx.ui->render->reset_monochrome(value);
}

/// @brief
/// @return
auto Sorcery::Controller::get_monochrome() const -> bool {

	return _monochrome;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_busy(const bool value) -> void {

	_busy = value;
}

/// @brief
/// @return
auto Sorcery::Controller::get_busy() const -> bool {

	return _busy;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_fullscreen(const bool value) -> void {

	_fullscreen = value;
}

/// @brief
/// @return
auto Sorcery::Controller::get_fullscreen() const -> bool {

	return _fullscreen;
}

/// @brief
/// @return
auto Sorcery::Controller::has_saved_game() const -> bool {

	return _has_save && !_saved_game_incompatible;
}

/// @brief
/// @param incompatible
/// @return
auto Sorcery::Controller::set_saved_game_incompatible(const bool incompatible) noexcept -> void {

	_saved_game_incompatible = incompatible;
}

/// @brief
/// @param flag
/// @param value
/// @return
auto Sorcery::Controller::set_flag_value(const std::string_view flag, const bool value) -> void {

	_flags[std::string{flag}] = value;
}

/// @brief
/// @param game
/// @return
auto Sorcery::Controller::set_game(Game *game) -> void {

	_game = game;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_can_undo(const bool value) -> void {

	_can_undo = value;
}

/// @brief
/// @return
auto Sorcery::Controller::get_can_undo() const -> bool {

	return _can_undo;
}

/// @brief
/// @return
auto Sorcery::Controller::get_last_screen() const -> Enums::Screen {

	return _last_screen;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_last_screen(const Enums::Screen value) -> void {

	_last_screen = value;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::get_flag_ref(const std::string_view flag) -> bool & {

	if (!_flags.contains(flag))
		_flags[std::string{flag}] = false;

	return _flags.at(std::string{flag});
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::get_flag(const std::string_view flag) const -> bool {

	if (_flags.contains(flag))
		return _flags.at(std::string{flag});
	else
		return false;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::set_flag(const std::string_view flag) -> void {

	_flags[std::string{flag}] = true;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::toggle_flag(const std::string_view flag) -> void {

	if (_flags.contains(flag))
		_flags.at(std::string{flag}) = !_flags.at(std::string{flag});
	else
		_flags[std::string{flag}] = true;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::unset_flag(const std::string_view flag) -> void {

	_flags[std::string{flag}] = false;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::has_flag(const std::string_view flag) const -> bool {

	if (_flags.contains(flag))
		return _flags.at(std::string{flag}) == true;

	return false;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::has_selected(const std::string_view flag) const -> bool {

	if (_selected.contains(flag))
		return _selected.at(std::string{flag}) != -1;

	return false;
}

/// @brief
/// @param flag
/// @param value
/// @return
auto Sorcery::Controller::set_selected(const std::string_view flag, const int value) -> void {

	_selected[std::string{flag}] = value;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::get_selected(const std::string_view flag) const -> int {

	if (_selected.contains(flag))
		return _selected.at(std::string{flag});
	else
		return -1;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::unset_selected(const std::string_view flag) -> void {

	_selected[std::string{flag}] = -1;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::has_text(const std::string_view flag) const -> bool {

	if (_texts.contains(flag))
		return _texts.at(std::string{flag}).length() > 0;

	return false;
}

/// @brief
/// @param flag
/// @param text
/// @return
auto Sorcery::Controller::set_text(const std::string_view flag, const std::string &text) -> void {

	_texts[std::string{flag}] = text;
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::unset_text(const std::string_view flag) -> void {

	_texts[std::string{flag}] = "";
}

/// @brief
/// @param flag
/// @return
auto Sorcery::Controller::get_text(const std::string_view flag) const -> std::string {
	if (_texts.contains(std::string{flag}))
		return _texts.at(std::string{flag});

	return "";
}

/// @brief
/// @param slot
/// @return
auto Sorcery::Controller::get_character(const Enums::CharacterSlot slot) const -> int {

	if (_characters.contains(slot))
		return _characters.at(slot);
	else
		return -1;
}

/// @brief
/// @param slot
/// @return
auto Sorcery::Controller::has_character(const Enums::CharacterSlot slot) const -> bool {

	if (_characters.contains(slot))
		if (_characters.at(slot) != -1)
			return true;

	return false;
}

/// @brief
/// @param slot
/// @param value
/// @return
auto Sorcery::Controller::set_character(const Enums::CharacterSlot slot, const int value) -> void {

	_characters[slot] = value;
}

/// @brief
/// @param slot
/// @return
auto Sorcery::Controller::clear_character(const Enums::CharacterSlot slot) -> void {

	_characters[slot] = -1;
}

/// @brief
/// @return
auto Sorcery::Controller::clear_modal_flags() -> void {

	for (const auto flag : {
			 "want_inspect",
			 "want_stay",
			 "want_help",
			 "want_tithe",
			 "want_identify",
			 "want_drop",
			 "want_trade",
			 "want_give",
			 "want_use",
			 "want_invoke",
			 "want_equip",
			 "want_remove",
			 "want_spell",
		 })
		unset_flag(flag);
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::abort(const bool value) -> void {

	_abort = value;
}

/// @brief
/// @return
auto Sorcery::Controller::get_input_buffer() -> std::string & {

	return _input_buffer;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_input_buffer(const std::string &value) -> void {

	_input_buffer = value;
}

/// @brief
/// @return
auto Sorcery::Controller::clear_input_buffer() -> void {

	_input_buffer.clear();
}

/// @brief
/// @return
auto Sorcery::Controller::get_candidate_character() const -> Character * {

	return _game->creation_candidate.get();
}

/// @brief
/// @param screen
/// @return
auto Sorcery::Controller::go_to(const Enums::Screen screen) -> void {

	DEBUG_LOGF("Go To Screen: {}", enum_name(screen));

	_last_screen = _screen;
	_screen = screen;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::wants(const Enums::Screen value) const -> bool {

	return _screen == value;
}

/// @brief
/// @return
auto Sorcery::Controller::is_at() const -> Enums::Screen {

	return _screen;
}

/// @brief
/// @return
auto Sorcery::Controller::request_back() -> void {

	_go_back = true;
}

/// @brief
/// @return
auto Sorcery::Controller::get_back() const -> bool {

	return _go_back;
}

/// @brief
/// @return
auto Sorcery::Controller::consume_back() -> bool {

	return std::exchange(_go_back, false);
}

/// @brief Set the underlying input mode
/// @param mode
/// @return
auto Sorcery::Controller::set_input_mode(const Enums::Input::Mode mode) -> void {

	_input_mode = mode;
}

/// @brief Temporarily override the current input mode
/// @param mode
/// @return
auto Sorcery::Controller::push_input_mode(const Enums::Input::Mode mode) -> void {

	_input_mode_stack.push_back(mode);
}

/// @brief Remove the most recent temporary input mode
/// @return
auto Sorcery::Controller::pop_input_mode() -> void {

	if (_input_mode_stack.empty()) {
		DEBUG_LOGF("Attempted to pop empty input mode stack");
		return;
	}

	_input_mode_stack.pop_back();
}

/// @brief Reset all input mode state
/// @return
auto Sorcery::Controller::clear_input_modes() -> void {

	_input_mode = Enums::Input::Mode::NONE;
	_input_mode_stack.clear();
}

/// @brief Return the currently applicable input mode
/// @return
auto Sorcery::Controller::get_input_mode() const -> Enums::Input::Mode {

	if (!_input_mode_stack.empty())
		return _input_mode_stack.back();

	return _input_mode;
}

/// @brief
/// @param value
/// @return
auto Sorcery::Controller::set_gamepad_ui_focus(bool value) -> void {

	_gamepad_ui_focus = value;
}

/// @brief
/// @return
auto Sorcery::Controller::get_gamepad_ui_focus() const -> bool {

	return _gamepad_ui_focus;
}

/// @brief
/// @return
auto Sorcery::Controller::toggle_gamepad_ui_focus() -> void {

	_gamepad_ui_focus = !_gamepad_ui_focus;
}

/// @brief
/// @param other
/// @return
auto Sorcery::Controller::swap_saved_state(Controller &other) noexcept -> void {

	std::swap(_selected, other._selected);
	std::swap(_busy, other._busy);
	std::swap(_last_screen, other._last_screen);
	std::swap(_last_event, other._last_event);
	std::swap(_last_dir, other._last_dir);
	std::swap(_can_undo, other._can_undo);
	std::swap(_fullscreen, other._fullscreen);
	std::swap(_candidate_party, other._candidate_party);
	std::swap(_screen, other._screen);
	std::swap(_characters, other._characters);
	std::swap(_flags, other._flags);
	std::swap(_texts, other._texts);
}

namespace Sorcery {

/// @brief
/// @param out_stream
/// @param controller
/// @return
auto operator<<(std::ostream &out_stream, const Sorcery::Controller &controller) -> std::ostream & {

	for (const auto &f : controller._flags)
		out_stream << "  Flag: " << f.first << " = " << f.second << std::endl;

	for (const auto &s : controller._selected)
		out_stream << "  Selected: " << s.first << " = " << s.second << std::endl;

	for (const auto &[slot, character_id] : controller._characters) {
		out_stream << std::format("  Character: {:>26} = {}\n", enum_name(slot), character_id);
	}

	return out_stream << std::endl;
}

}