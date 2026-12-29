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
#include "common/enum.hpp"				 // for Event (ptr only), Align
#include "common/types.hpp"				 // for DungeonEvent
#include "types/character/character.hpp" // for Character
#include <chrono>						 // for time_point, system_clock
#include <iosfwd>						 // for ostream
#include <map>							 // for map
#include <memory>						 // for shared_ptr, unique_ptr
#include <string>						 // for string, basic_string
#include <vector>						 // for vector

namespace Sorcery { class Cheat; }
namespace Sorcery { struct RewardResult; }
namespace Sorcery { struct RewardAwardResult; }
namespace Sorcery { class State; }
namespace Sorcery { class SpellCasting; }
namespace Sorcery {
namespace Enums {
	namespace Items { enum class TypeID; }
}
}
namespace Sorcery { struct Context; }

namespace Sorcery {

// Game holds the current active game in progress
class Game {

		friend class Cheat;

	public:
		// For transactional quicksave/quickload, construct an empty game to check for compatibility or validity before
		// doing anything else
		enum class Initialisation {
			LOAD_OR_CREATE,
			EMPTY
		};

		enum class MazeExit {
			NONE,
			TOWN,
			GRAVEYARD
		};

		Game(Context &ctx, Initialisation initialisation =
							   Initialisation::LOAD_OR_CREATE); // Allow the ability to load the game to see if it is
																// compatible or valid before doing anything else
		~Game();

		// Overloaded Operator
		auto friend operator<<(std::ostream &out_stream, const Game &game) -> std::ostream &;

		// Serialisation
		template <class Archive> auto serialize(Archive &archive) -> void {
			archive(characters, creation_candidate, state, _start_time, _last_time, _key, _id, _status, _char_ids,
					_show_console, _events);
			// Restored objects need runtime links and spell definitions before use. Keep this invariant at the archive
			// boundary for every loading caller.
			if constexpr (Archive::is_loading::value)
				post_construct(_ctx);
		}

		// Public Members
		std::map<unsigned int, Character> characters;
		std::unique_ptr<State> state;
		std::shared_ptr<Character> creation_candidate = nullptr;

		// Public Methods
		auto post_construct(Context &ctx) -> void;
		auto swap_saved_state(Game &other) noexcept -> void; // Exchange only serialized state, not any pointers etc
		auto wipe_data() -> void;
		auto get_id() const -> unsigned int;
		auto create_game() -> void;
		auto reset() -> void;
		auto load_game() -> void;
		auto save_game() -> void;
		auto save_character(Character character) -> unsigned int;
		auto delete_character(unsigned int char_id) -> void;
		auto update_character(unsigned game_id, unsigned char_id, Character &character) -> bool;
		auto enter_maze() -> void;
		auto restart_maze(unsigned int char_id) -> void;
		auto show_console() -> void;
		auto hide_console() -> void;
		auto toggle_console() -> void;
		auto get_console_status() const -> bool;
		auto has_party_in_maze() const -> bool;
		auto get_party_alignment() const -> Enums::Character::Align;
		auto get_characters_at_loc() const -> std::vector<unsigned int>;
		auto pass_turn(unsigned int turns = 1, bool dungeon_step = false) -> void;
		auto get_turns() const -> unsigned int;
		auto divvy_party_gold() -> void;
		auto move_party_to_tavern() -> void;
		auto return_party_to_town() -> void;
		auto pool_party_gold(unsigned int char_id) -> void;
		[[nodiscard]] auto maze_exit(bool returning_to_town) const -> MazeExit;
		[[nodiscard]] auto party_wiped_out() const -> bool;
		// auto log(const std::string &message, const int dice = -1, const int roll = -1, const int needed = -1) ->
		// void; TODO: log dice rolls somewhere
		auto get_event(Enums::Map::Event event_type) const -> DungeonEvent;
		auto enable_event(Enums::Map::Event event_type) -> void;
		auto disable_event(Enums::Map::Event event_type) -> void;
		auto print() -> void;
		auto party_has_item(const Enums::Items::TypeID item_type) const -> bool;
		auto give_party_item(const Enums::Items::TypeID item_type, const bool known = true) -> bool;
		[[nodiscard]] auto award_reward(const RewardResult &reward) -> RewardAwardResult;
		auto remove_party_item(const Enums::Items::TypeID item_type) -> bool;
		auto grant_party_members_gold(const int value) -> void;
		auto grant_party_members_xp(const int adjustment) -> void;
		auto set_party_members_wiz_1_award(const bool value) -> void;

		[[nodiscard]]
		auto cheat() -> Cheat &;
		auto spellcasting() -> SpellCasting &;

	private:
		// Private Methods
		auto _clear() -> void;
		auto _create_game() -> void;
		auto _save_game() -> void;
		auto _load_game() -> void;
		auto _load_characters() -> void;
		auto _save_characters() -> void;
		auto _update_party_location() -> void;
		auto _set_up_dungeon_events() -> void;

		// Private Members
		Context &_ctx;
		std::chrono::time_point<std::chrono::system_clock> _start_time;
		std::chrono::time_point<std::chrono::system_clock> _last_time;
		std::string _key;
		unsigned int _id{0};
		std::string _status;
		std::vector<unsigned int> _char_ids;
		bool _show_console{false};
		std::vector<DungeonEvent> _events;

		std::unique_ptr<Cheat> _cheat;
		std::unique_ptr<SpellCasting> _spellcasting;
};

}
