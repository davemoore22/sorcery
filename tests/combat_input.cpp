#include "engine/combat.hpp"
#include "test_assert.hpp"
#include <SDL_events.h>
#include <iostream>

namespace {
using namespace Sorcery;
using Sorcery::Test::require;

auto key(SDL_Keycode code, Uint32 type = SDL_KEYDOWN, Uint8 repeat = 0) -> SDL_Event {
	SDL_KeyboardEvent keyboard{};
	keyboard.type = type;
	keyboard.repeat = repeat;
	keyboard.keysym.sym = code;
	return SDL_Event{.key = keyboard};
}

auto check_shortcuts() -> void {
	using enum CombatChoice;
	CombatView view{};
	view.handle_shortcut(key(SDLK_f));
	require(!view.selection, "A closed menu accepted a shortcut");
	view.menu = CombatMenu::FRIENDLY;
	view.handle_shortcut(key(SDLK_l));
	require(view.selection == LEAVE, "Friendly leave shortcut failed");
	view.handle_shortcut(key(SDLK_r));
	require(view.selection == LEAVE, "Action shortcut replaced a friendly choice");
	view.handle_shortcut(key(SDLK_f));
	require(view.selection == FIGHT, "Friendly fight shortcut failed");
	view.menu = CombatMenu::ACTION;
	for (const auto &[code, choice] :
		 {std::pair{SDLK_p, PARRY}, {SDLK_s, SPELL}, {SDLK_i, ITEM}, {SDLK_r, RUN}, {SDLK_f, FIGHT}}) {
		view.handle_shortcut(key(code));
		require(view.selection == choice, "Wrong action shortcut");
	}
	view.selection = PARRY;
	for (const auto &event :
		 {key(SDLK_f, SDL_KEYUP), key(SDLK_f, SDL_KEYDOWN, 1), key(SDLK_l), key(SDLK_q), SDL_Event{.type = SDL_QUIT}}) {
		view.handle_shortcut(event);
		require(view.selection == PARRY, "Ignored input replaced an existing choice");
	}
}
}

int main() {
	try {
		check_shortcuts();
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
}
