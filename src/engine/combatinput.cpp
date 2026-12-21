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
#include <cstring>

auto Sorcery::CombatView::handle_shortcut(const SDL_Event &event) -> void {
	if (menu == CombatMenu::NONE)
		return;

	// SDL stores the event type first. Read the tag and keyboard data into their
	// own objects so C++ never needs to read an inactive union member.
	Uint32 type{};
	std::memcpy(&type, &event, sizeof(type));
	if (type != SDL_KEYDOWN)
		return;
	SDL_KeyboardEvent keyboard{};
	std::memcpy(&keyboard, &event, sizeof(keyboard));
	if (keyboard.repeat)
		return;

	const auto key{keyboard.keysym.sym};
	if (menu == CombatMenu::FRIENDLY) {
		if (key == SDLK_f)
			selection = CombatChoice::FIGHT;
		else if (key == SDLK_l)
			selection = CombatChoice::LEAVE;
	} else if (menu == CombatMenu::ACTION) {
		switch (key) {
		case SDLK_f:
			selection = CombatChoice::FIGHT;
			break;
		case SDLK_p:
			selection = CombatChoice::PARRY;
			break;
		case SDLK_s:
			selection = CombatChoice::SPELL;
			break;
		case SDLK_i:
			selection = CombatChoice::ITEM;
			break;
		case SDLK_r:
			selection = CombatChoice::RUN;
			break;
		default:
			break;
		}
	}
}
