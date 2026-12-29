#include "common/cereal.hpp"
#include "common/macro.hpp"
#include "core/context.hpp"
#include "core/controller/controller.hpp"
#include "core/controller/menubuilder.hpp"
#include "core/controller/menuhandler.hpp"
#include "core/random.hpp"
#include "core/resources.hpp"
#include "core/system.hpp"
#include "game/game.hpp"
#include "game/spellcasting.hpp"
#include "magic/enum.hpp"
#include "resources/define.hpp"
#include "resources/filestore.hpp"
#include "resources/itemstore.hpp"
#include "resources/levelstore.hpp"
#include "resources/savestore.hpp"
#include "resources/spellstore.hpp"
#include "test_assert.hpp"
#include "types/character/create.hpp"
#include "types/character/magic.hpp"
#include "types/state.hpp"
#include <SDL.h> // Use SDL's portable entry point, including SDL_main on Windows.
#include <filesystem>
#include <format>
#include <iostream>
#include <limits>
#include <map>
#include <optional>
#include <sstream>
#include <system_error>

namespace {

using namespace Sorcery;

using Sorcery::Test::require;

class TemporarySaves {
	public:
		explicit TemporarySaves(const std::filesystem::path &root) {
			const auto id{Sorcery::GUID()};
			require(!id.empty(), "Could not generate a test directory ID");
			// CTest supplies its build directory, not a shared system temporary directory.
			// Atomic creation must succeed before we write to or own this path.
			require(std::filesystem::is_directory(root), "Test save root does not exist");
			path = root / ("sorcery-save-test-" + id);
			require(std::filesystem::create_directory(path), "Test directory already exists");
		}
		~TemporarySaves() {
			std::error_code error;
			std::filesystem::remove_all(path, error);
		}
		TemporarySaves(const TemporarySaves &) = delete;
		auto operator=(const TemporarySaves &) -> TemporarySaves & = delete;
		std::filesystem::path path;
};

auto known_spells(const Sorcery::Character &character) -> std::map<Enums::Magic::SpellID, bool> {
	std::map<Enums::Magic::SpellID, bool> result;
	for (const auto &spell : character.magic().get_spells())
		result.emplace(spell.id, spell.known);
	return result;
}

auto snapshot(Game &game) -> std::string {
	std::ostringstream stream{std::ios::binary};
	{
		cereal::BinaryOutputArchive archive{stream};
		archive(game);
	}
	return stream.str();
}

auto check_hit_points() -> void {
	using enum Enums::Character::Ability;
	using enum Enums::Character::Status;
	Character hero{};
	hero.set_status(OK);
	hero[MAX_HP] = 12;
	hero.set_current_hp(7);
	hero.heal(2);
	require(hero.get_current_hp() == 9, "Healing should add two HP");
	hero.heal(std::numeric_limits<unsigned int>::max());
	require(hero.get_current_hp() == 12, "A large heal reduced HP");

	const auto limit{std::numeric_limits<int>::max()};
	hero[MAX_HP] = limit;
	hero.set_current_hp(limit);
	hero[HP_GAIN_PER_TURN] = 1;
	hero[HP_LOSS_PER_TURN] = 0;
	hero[POISON_STRENGTH] = 0;
	hero.apply_regeneration_and_poison();
	require(hero.get_current_hp() == limit, "Regeneration at maximum HP caused damage");

	hero.set_current_hp(4);
	hero.set_hp_gain_per_turn(0);
	hero.set_hp_loss_per_turn(3);
	hero.set_poisoned_rate(limit);
	hero.apply_regeneration_and_poison();
	require(hero.get_current_hp() == 0, "Poison and HP loss should leave zero HP");
	require(hero.get_status() == DEAD, "The poisoned hero survived");
	require(!hero.is_poisoned(), "Death should clear poison");
}

auto check_castle_teleport(Context &ctx) -> void {
	using enum Enums::Character::Ability;
	using enum Enums::Character::Status;
	using enum Game::MazeExit;
	Game game{ctx, Game::Initialisation::EMPTY};
	auto &hero{game.characters.try_emplace(1, &ctx).first->second};
	game.state->set_party({1});
	hero[MAX_HP] = 3;
	hero[HP_GAIN_PER_TURN] = 0;
	hero[HP_LOSS_PER_TURN] = 0;
	hero.set_status(OK);
	hero.set_current_hp(3);
	hero[POISON_STRENGTH] = 2;
	hero.apply_regeneration_and_poison();
	require(hero.get_current_hp() == 1, "Expected a surviving hero");
	require(game.maze_exit(false) == NONE, "A survivor left without a teleport");
	require(game.maze_exit(true) == TOWN, "A survivor missed the castle teleport");
	hero.apply_regeneration_and_poison();
	require(hero.get_status() == DEAD, "Poison did not kill the last hero");
	require(game.maze_exit(true) == GRAVEYARD, "Castle teleport bypassed the graveyard");
	require(game.maze_exit(false) == GRAVEYARD, "Ordinary party wipe missed the graveyard");
	game.state->set_party({1, 2});
	require(game.maze_exit(true) == GRAVEYARD, "A missing companion prevented a wipe");
	game.state->set_party({1});
	game.characters.try_emplace(2, &ctx);
	require(game.maze_exit(true) == GRAVEYARD, "A hero outside the party prevented a wipe");
	game.state->set_party({1, 2});
	for (const auto status : {AFRAID, SILENCED}) {
		game.characters.at(2).set_status(status);
		require(game.maze_exit(true) == TOWN, "A surviving companion missed the teleport");
	}
}

auto check_inventory_slots() -> void {
	Inventory pack;
	Item sword;
	sword.set_name("Sword");
	pack.add(sword);
	require(pack.has(1) && pack[1].has_value(), "First slot missing");
	for (const auto slot : {0u, 2u}) {
		require(!pack.has(slot) && !pack[slot].has_value(), "Missing slot reported as occupied");
		require(!pack.is_equipped_cursed(slot), "Missing item reported as cursed");
		require(pack.identify_item(slot, 1, 50, 0) == Enums::Items::IdentifyOutcome::NONE,
				"Tried to identify a missing item");
		require(!pack.discard_item(slot), "Discard accepted an invalid slot");
	}
	require(pack.size() == 1 && pack.get(1).get_name() == "Sword", "Invalid discard changed the pack");
	require(pack.discard_item(1u) && pack.is_empty(), "Could not discard the last item");
	require(!pack.discard_item(1u), "Discard accepted an empty pack");
}

auto check_field_casting(Context &ctx, Game &game) -> void {
	using enum Enums::Character::Status;
	using enum Enums::Magic::SpellID;
	const auto id{game.state->get_party_characters().front()};
	auto &priest{game.characters.at(id)};
	Controller controller{ctx};
	controller.set_game(&game);
	controller.set_character(Enums::CharacterSlot::INSPECT, id);
	const auto disabled = [&] {
		return controller.menus->item_disabled("spell_menu", 0, std::to_underlying(DIOS));
	};
	priest.magic().replenish_spells();
	const auto points{priest.magic().priest_current_spellpoints().at(1)};
	game.state->set_lit(5);
	auto &spells{game.spellcasting()};
	for (const auto status : {HELD, DEAD, STONED, ASHES, LOST, ASLEEP, SILENCED}) {
		priest.set_status(OK);
		priest.set_status(status);
		spells.begin({.spell = MILWA, .caster_id = id, .target_id = {}});
		require(priest.magic().priest_current_spellpoints().at(1) == points, "Disabled priest spent a point");
		require(game.state->get_lit_turns() == 5, "Disabled priest replaced the party's light");
		require(disabled(), "The spell menu allowed a disabled priest to cast");
		require(!controller.menus->item_disabled("spell_menu", 1, -1), "Return must stay available");
	}
	priest.set_status(OK);
	priest.set_status(AFRAID);
	require(!disabled(), "Fear alone should not prevent casting");
	const auto plan{spells.begin({.spell = DIOS, .caster_id = id, .target_id = {}})};
	require(plan.requirement == Magic::CastRequirement::PARTY_MEMBER, "An afraid priest can still cast DIOS");
	spells.cancel();
	require(!spells.select_party_target(id), "Cancelled spell still had a target");
	priest.set_status(OK);
	spells.begin({.spell = DIOS, .caster_id = id, .target_id = {}});
	priest.set_status(HELD);
	spells.select_party_target(id);
	require(priest.magic().priest_current_spellpoints().at(1) == points, "Held priest finished a pending cast");
	priest.set_status(OK);
	require(!spells.select_party_target(id), "An interrupted spell remained pending after recovery");
	require(!disabled(), "A recovered priest should be able to cast");
	spells.begin({.spell = MILWA, .caster_id = id, .target_id = {}});
	require(priest.magic().priest_current_spellpoints().at(1) + 1 == points, "Expected one cast after recovery");
	require(game.state->get_lit_turns() > 5, "MILWA did not renew the light");
}

auto check_regeneration_limits(const Context &ctx) -> void {
	using enum Enums::Character::Ability;
	using enum Enums::Items::TypeID;
	Inventory pack;
	auto ring{ctx.resources->items->get(RING_OF_HEALING)};
	ring.set_regen(std::numeric_limits<int>::max());
	require(pack.add_type(ring, true), "Cannot add strong ring");
	require(pack.add_type(ctx.resources->items->get(RING_OF_HEALING), false), "Cannot add unidentified ring");
	Character hero{};
	hero.inventory = pack;
	hero[HP_GAIN_PER_TURN] = 0;
	hero[HP_LOSS_PER_TURN] = 0;
	hero[POISON_STRENGTH] = std::numeric_limits<int>::max();
	require(hero.get_hp_adjustment() == 1, "Healing was capped before applying poison");
	hero[POISON_STRENGTH] = 0;
	require(hero.get_hp_adjustment() == std::numeric_limits<int>::max(), "Overflow turned healing into damage");
	require(pack.add_type(ctx.resources->items->get(RING_OF_DEATH), true), "Cannot add drain");
	require(pack.get_regeneration() == std::numeric_limits<int>::max() - 2, "Healing was capped before drain");
	pack.clear();
	ring.set_regen(std::numeric_limits<int>::min());
	require(pack.add_type(ring, true), "Cannot add strong drain");
	require(pack.add_type(ctx.resources->items->get(RING_OF_DEATH), true), "Cannot add second drain");
	hero.inventory = pack;
	require(hero.get_hp_adjustment() == std::numeric_limits<int>::min(), "Overflow turned damage into healing");
}

auto check_carried_regeneration(const Context &ctx) -> void {
	using enum Enums::Items::TypeID;
	using enum Enums::Character::Ability;
	using enum Enums::Character::Status;
	const auto &items{*ctx.resources->items};
	Inventory pack;
	require(pack.add_type(items.get(RING_OF_HEALING), true), "Cannot add healing ring");
	require(pack.get_regeneration() == 1, "A healing ring should restore one HP");
	require(pack.add_type(items.get(RING_OF_HEALING), true), "Cannot add second ring");
	require(pack.get_regeneration() == 2, "Two healing rings should restore two HP");
	require(pack.add_type(items.get(RING_OF_DEATH), true), "Cannot add death ring");
	require(pack.get_regeneration() == -1, "Two healing rings and a death ring should drain one HP");
	Inventory reversed;
	Item drain{items.get(RING_OF_DEATH)};
	drain.set_equipped(true);
	reversed.add(drain);
	require(reversed.add_type(items.get(RING_OF_HEALING), false), "Cannot add unidentified ring");
	require(reversed.add_type(items.get(RING_OF_HEALING), true), "Cannot add healing ring");
	require(reversed.get_regeneration() == -1, "Order or equipment changed the combined HP adjustment");
	Character hero{};
	hero.set_status(OK);
	hero[MAX_HP] = 10;
	hero.set_current_hp(4);
	hero[HP_GAIN_PER_TURN] = 0;
	hero[HP_LOSS_PER_TURN] = 0;
	hero[POISON_STRENGTH] = 1;
	require(hero.inventory.add_type(items.get(RING_OF_DEATH), true), "Cannot add death ring");
	require(hero.inventory.get_regeneration() == -3, "A carried death ring should drain three HP");
	hero.apply_regeneration_and_poison();
	require(hero.get_current_hp() == 0 && hero.get_status() == DEAD, "Poison and drain should kill the hero");
	require(hero.inventory.add_type(items.get(RING_OF_DEATH), true), "Cannot add second death ring");
	require(hero.inventory.get_regeneration() == -6, "Two death rings should drain six HP");
	require(hero.inventory.add_type(items.get(AMULET_OF_WERDNA), true), "Cannot add amulet");
	require(hero.inventory.add_type(items.get(GARB_OF_LORDS), true), "Cannot add garb");
	require(hero.inventory.get_regeneration() == 0, "The amulet and garb should offset two death rings");
}

auto check_party_gold(Context &ctx, Game &game) -> void {
	game.state->set_party({});
	game.divvy_party_gold();
	require(!game.state->remove_character_by_id(1), "Removed a hero from an empty party");

	game.characters.clear();
	for (const auto id : {1u, 2u, 3u})
		game.characters.try_emplace(id, &ctx);
	require(game.state->add_character_to_party(3), "First party member rejected");
	require(game.state->add_character_to_party(1), "Second party member rejected");
	require(!game.state->add_character_to_party(3), "The same hero joined twice");
	require(game.state->get_party_characters() == std::vector{3u, 1u}, "Duplicate join changed party order");
	game.characters.at(3).set_gold(3);
	game.characters.at(1).set_gold(0);
	game.divvy_party_gold();
	require(game.characters.at(3).get_gold() == 2 && game.characters.at(1).get_gold() == 1,
			"Duplicate join changed the gold split");

	require(game.state->add_character_to_party(2), "Third party member rejected");
	require(game.state->remove_character_by_id(1), "Could not remove the middle party member");
	require(!game.state->remove_character_by_id(1), "Removing an absent hero reported success");
	require(game.state->get_party_characters() == std::vector{3u, 2u}, "Removal changed the remaining party order");
	require(game.state->add_character_to_party(1), "Removed hero could not rejoin");
	require(game.state->get_party_characters() == std::vector{3u, 2u, 1u}, "Rejoining hero did not take the last slot");

	game.state->set_party({3, 1, 2});

	const auto check_split = [&](unsigned int a, unsigned int b, unsigned int c,
								 unsigned int first, unsigned int second, unsigned int third) {
		game.characters.at(3).set_gold(a);
		game.characters.at(1).set_gold(b);
		game.characters.at(2).set_gold(c);
		game.divvy_party_gold();
		require(game.characters.at(3).get_gold() == first && game.characters.at(1).get_gold() == second &&
					game.characters.at(2).get_gold() == third,
				"Incorrect gold split in party order");
	};

	check_split(50, 30, 21, 34, 34, 33);
	check_split(0, 1, 0, 1, 0, 0);
	check_split(6, 0, 3, 3, 3, 3);
	const auto cap{std::numeric_limits<unsigned int>::max()};
	check_split(cap, cap, cap, cap, cap, cap);
}

auto check_healing_spell(const Context &ctx, Game &game, Enums::Magic::SpellID spell, int dice) -> void {
	auto &priest{game.characters.at(1)};
	auto &patient{game.characters.at(2)};
	auto &spells{game.spellcasting()};
	const auto level{ctx.resources->spells->get(spell).level};
	Random reference;
	for (auto seed{0u}; seed < 8; ++seed) {
		priest.magic().replenish_spells();
		const auto points{priest.magic().priest_current_spellpoints().at(level)};
		patient.set_current_hp(1);
		ctx.random->seed(seed);
		reference.seed(seed);
		auto expected{1};
		for (int i = 0; i < dice; ++i)
			expected += static_cast<int>(reference.get(Enums::System::Random::D8));

		spells.begin({.spell = spell, .caster_id = 1, .target_id = {}});
		spells.select_party_target(2);
		require(patient.get_current_hp() == expected, "Healing should roll each d8 separately");
		require(priest.magic().priest_current_spellpoints().at(level) + 1 == points, "Expected one spell point");

		priest.magic().replenish_spells();
		patient.set_current_hp(49);
		spells.select_party_target(2);
		require(patient.get_current_hp() == 50, "Healing should stop at maximum HP");
		spells.cancel();
	}
}

auto check_healing_dice(Context &ctx) -> void {
	using enum Enums::Magic::SpellID;
	Game game{ctx, Game::Initialisation::EMPTY};
	auto &priest{game.characters.try_emplace(1, &ctx).first->second};
	priest.create().create_class_alignment(Enums::Character::Class::PRIEST, Enums::Character::Align::GOOD);
	priest.create().finalise();
	priest[Enums::Character::Ability::CURRENT_LEVEL] = 9;
	priest.create().level_up();
	priest.set_status(Enums::Character::Status::OK);
	auto &patient{game.characters.try_emplace(2, &ctx).first->second};
	patient[Enums::Character::Ability::MAX_HP] = 50;
	game.state->set_party({1, 2});
	check_healing_spell(ctx, game, DIOS, 1);
	check_healing_spell(ctx, game, DIAL, 2);
	check_healing_spell(ctx, game, DIALMA, 3);
}

auto check_temple_patients(Context &ctx, Game &game) -> void {
	using enum Enums::Character::Location;
	using enum Enums::Character::Status;
	game.wipe_data();
	game.reset();
	unsigned int id{0};
	for (const auto status : {ASLEEP, HELD, DEAD, STONED, ASHES, AFRAID}) {
		auto &hero{game.characters.try_emplace(++id, &ctx).first->second};
		hero.create().create_class_alignment(Enums::Character::Class::FIGHTER, Enums::Character::Align::GOOD);
		hero.create().finalise();
		hero.create().set_name(std::format("Hero {}", id));
		hero.set_status(status);
		hero.set_location(PARTY);
		hero[Enums::Character::Ability::POISON_STRENGTH] = 1;
		require(game.save_character(hero) == id, "Unexpected saved hero ID");
	}
	game.state->set_party({6, 2, 3, 1, 4, 5});
	game.return_party_to_town();
	game.save_game();
	game.characters.clear();
	game.load_game();
	require(game.characters.size() == 6, "Missing hero after returning to town");
	require(game.state->get_party_characters() == std::vector<unsigned int>{6, 1},
			"Returning patients stayed in the party or changed its order");
	for (const auto &[number, hero] : game.characters) {
		const auto location{number == 1 || number == 6 ? PARTY : TEMPLE};
		require(hero.get_location() == location, "Incorrect destination after leaving the maze");
		require(!hero.is_poisoned(), "Returning hero is still poisoned");
	}
	require(game.characters.at(2).get_status() == HELD, "Returning to town cured paralysis");
	require(game.characters.at(3).get_status() == DEAD, "Returning to town revived the dead");
	require(game.characters.at(1).get_status() == OK && game.characters.at(6).get_status() == OK,
			"Temporary combat status persisted in town");

	auto &lost{game.characters.at(6)};
	lost.set_status(LOST);
	lost.set_current_hp(0);
	lost.coordinate = Coordinate{1, 1};
	lost.depth = -1;
	game.return_party_to_town();
	require(game.state->get_party_characters() == std::vector{1u}, "Lost hero stayed in the party");
	require(lost.get_status() == LOST && lost.get_location() == NO_LOCATION, "Lost hero can still rejoin");
	require(!lost.coordinate.has_value() && !lost.depth.has_value(), "Lost hero kept the previous maze location");
	game.save_game();
	game.characters.clear();
	game.load_game();
	require(game.state->get_party_characters() == std::vector{1u}, "Lost hero rejoined after loading");
	require(game.characters.at(6).get_status() == LOST && game.characters.at(6).get_location() == NO_LOCATION,
			"Lost hero's permanent state did not survive loading");

	game.characters.at(3).set_location(MAZE);
	game.characters.at(4).set_location(TAVERN); // A patient saved before explicit temple routing.
	MenuBuilder menus{ctx};
	std::vector<std::string> items;
	std::vector<int> ids;
	menus.build("temple_heal_menu", 40, items, ids, false);
	require(ids == std::vector{2, 4, 5}, "Temple listed a stranded or lost hero, or hid a town patient");
	game.characters.at(6).set_location(TAVERN); // Older saves can put a lost hero in the tavern.
	menus.build("add_menu", 40, items, ids, false);
	require(ids == std::vector{4}, "Tavern offered a permanently lost hero");
}

auto check_empty_game(Context &ctx, unsigned int saved_id) -> void {
	// Reuse storage that previously held a loaded game with its console on.
	std::optional<Game> slot{std::in_place, ctx};
	require(slot->get_id() == saved_id && saved_id != 0, "Expected an existing game");
	slot->show_console();
	auto &live{slot.emplace(ctx, Game::Initialisation::EMPTY)};
	require(live.get_id() == 0, "Empty game retained the previous save ID");
	require(!live.get_console_status(), "Empty game retained the previous console flag");
	Game staged{ctx, Game::Initialisation::EMPTY};
	staged.load_game();
	live.swap_saved_state(staged);
	require(live.get_id() == saved_id && !live.get_console_status(), "Wrong loaded game defaults");
	require(staged.get_id() == 0 && !staged.get_console_status(), "Wrong empty game defaults after swap");
}

auto check_healing_targets(const Context &ctx, Game &game) -> void {
	using enum Enums::Magic::SpellID;
	using enum Enums::Character::Status;
	const auto id{game.state->get_party_characters().front()};
	auto &priest{game.characters.at(id)};
	priest[Enums::Character::Ability::CURRENT_LEVEL] = 11;
	priest.create().level_up();
	priest.set_status(OK);
	auto magic{priest.magic()};
	auto &spells{game.spellcasting()};
	auto &patient{game.characters.try_emplace(id + 1, priest).first->second};
	patient[Enums::Character::Ability::MAX_HP] = 10;
	game.state->set_party({id, id + 1});

	for (const auto spell : {DIOS, DIAL, DIALMA, MADI}) {
		const auto level{ctx.resources->spells->get(spell).level};
		for (const auto status : {DEAD, ASHES, LOST}) {
			patient.set_current_hp(0);
			patient.set_status(status);
			magic.replenish_spells();
			const auto before{magic.priest_current_spellpoints().at(level)};
			spells.begin({.spell = spell, .caster_id = id, .target_id = {}});
			require(spells.select_party_target(id + 1), "The priest should be able to choose again");
			require(patient.get_current_hp() == 0, "A healing spell gave HP to a dead hero");
			require(patient.get_status() == status, "Healing changed the patient's condition");
			require(magic.priest_current_spellpoints() == magic.priest_max_spellpoints(),
					"An invalid target cost a spell point");

			patient.set_status(OK);
			patient.set_current_hp(9);
			spells.select_party_target(id + 1);
			require(patient.get_current_hp() == 10, "Healing should stop at maximum HP");
			require(magic.priest_current_spellpoints().at(level) + 1 == before, "Expected one cast");
			spells.cancel();
		}
	}
}

auto check_expedition(Context &ctx, Game &game) -> void {
	auto level{ctx.resources->levels->get(-9).value()};
	game.state->set_current_level(&level);
	game.state->set_depth(-9);
	game.state->seed_room_encounters(*ctx.random);
	require(game.state->seeded_room_encounters().size() > 1, "Need two occupied rooms");
	game.state->clear_room_encounter(game.state->seeded_room_encounters().front());
	const auto remaining{game.state->seeded_room_encounters()};
	const auto id{game.state->get_party_characters().at(0)};
	auto &pack{game.characters.at(id).inventory};
	using enum Enums::Items::TypeID;
	require(pack.add_type(ctx.resources->items->get(DAGGER), false), "Cannot add dagger");
	require(pack.add_type(ctx.resources->items->get(RING_OF_HEALING), true), "Cannot add ring");
	const auto check = [&](const Game &loaded) {
		const auto &items{loaded.characters.at(id).inventory};
		require(items.items().at(0).get_display_name() == "Dagger", "Lost unidentified dagger name");
		require(items.get_regeneration() == 1, "Lost Ring of Healing regeneration");
		const auto &state{*loaded.state};
		const auto chute{state.level->at(8, 2).has_chute()};
		require(chute && chute->to_level == -10 && chute->to_loc == Coordinate{0, 0}, "Lost B9 chute");
		require(state.room_encounters_seeded() && state.seeded_room_encounters() == remaining,
				"Changed the remaining room encounters");
		for (int y{0}; y < 20; ++y)
			for (int x{0}; x < 20; ++x)
				require(state.level->room_at({x, y}) == level.room_at({x, y}), "Lost room index");
	};
	check(game);
	game.save_game();
	Game quick{ctx, Game::Initialisation::EMPTY};
	std::istringstream stream{snapshot(game), std::ios::binary};
	cereal::BinaryInputArchive archive{stream};
	archive(quick);
	check(quick);
	game.load_game();
	check(game);
	// Resuming a stranded party on a different floor must not reuse these room numbers.
	auto next{ctx.resources->levels->get(-8).value()};
	game.state->set_current_level(&next);
	require(!game.state->room_encounters_seeded() && game.state->seeded_room_encounters().empty(),
			"Carried occupied rooms onto another floor");
}

auto check_recall_description(const Context &ctx) -> void {
	const auto text{ctx.resources->spells->get(Enums::Magic::SpellID::LOKTOFEIT).details};
	require(text.contains("keep gold and equipment"), "Recall should explain that the party keeps its possessions");
	require(text.contains("Werdna's Amulet"), "Recall should mention the victory exchange");
	require(text.contains("forgets the spell on success or failure"), "Recall always costs the caster the spell");
}

auto check_restoration(Context &ctx, Game &game) -> void {
	check_empty_game(ctx, game.get_id());
	game.hide_console();
	game.state->set_player_prev_depth(-1);
	game.state->set_player_pos({2, 3});
	game.state->set_lit(12);

	Sorcery::Character priest{&ctx};
	priest.create().create_class_alignment(Enums::Character::Class::PRIEST, Enums::Character::Align::GOOD);
	priest.create().finalise();
	priest.create().set_name("Restore test");
	priest.magic().forget_spell(Enums::Magic::SpellID::BADIOS);
	require(priest.magic().spend_spell_point(Enums::Magic::SpellType::DIVINE, 1),
			"Fixture priest cannot spend a point");
	const auto expected_spells{known_spells(priest)};
	const auto expected_points{priest.magic().priest_current_spellpoints()};
	require(expected_spells.at(Enums::Magic::SpellID::DIOS), "Fixture priest has not learned DIOS");
	require(!expected_spells.at(Enums::Magic::SpellID::BADIOS), "Fixture priest did not forget BADIOS");
	require(expected_spells.size() == ctx.resources->spells->get_all().size(), "Incomplete fixture catalog");

	const auto id{game.save_character(priest)};
	game.characters.insert_or_assign(id, priest);
	game.state->set_party({id});
	game.save_game();
	game.creation_candidate = std::make_shared<Sorcery::Character>(priest);
	const auto saved{snapshot(game)};
	game.characters.clear();
	game.creation_candidate.reset();
	game.state->set_lit(0);
	{
		std::istringstream stream{saved, std::ios::binary};
		cereal::BinaryInputArchive archive{stream};
		archive(game); // The production load boundary must restore runtime state itself.
	}

	require(snapshot(game) == saved, "Loading changed serialized data or the binary layout");
	require(game.state->get_party_characters() == std::vector<unsigned int>{id}, "Party was not restored");
	require(game.state->get_lit_turns() == 12, "Light duration was not restored");
	game.state->pass_turn(0);
	require(game.state->get_lit_turns() == 12, "Zero turns consumed light");
	game.state->pass_turn(3);
	require(game.state->get_lit_turns() == 9, "Light did not count all three turns");
	game.state->pass_turn();
	require(game.state->get_lit_turns() == 8, "A single turn should consume one turn of light");
	game.state->pass_turn(std::numeric_limits<unsigned int>::max());
	require(game.state->get_lit_turns() == 0, "Elapsed turns must not take light below zero");
	const auto &restored{game.characters.at(id)};
	require(known_spells(restored) == expected_spells, "Roster spell definitions/learned flags were not restored");
	require(restored.magic().priest_current_spellpoints() == expected_points, "Loading replenished spent points");
	require(known_spells(*game.creation_candidate) == expected_spells, "Creation candidate spells were not restored");
	require(restored.get_condition() == priest.get_condition(), "Restored character context is unusable");
	game.state->add_log_dice_roll("Restored context", 6, 2, 4);
	require(game.state->get_log_messages(1).back().text.contains("Restored context"),
			"Restored state context is unusable");

	// Rehydration is safe more than once and must not change the learned flags or points.
	game.post_construct(ctx);
	require(known_spells(restored) == expected_spells, "Repeated restoration changed learned spells");
	require(restored.magic().priest_current_spellpoints() == expected_points, "Repeated restoration changed points");

	// Normal XML-backed character loading uses the same restoration lifecycle.
	game.load_game();
	require(known_spells(game.characters.at(id)) == expected_spells, "Database loading lost spell definitions");
	require(game.characters.at(id).magic().priest_current_spellpoints() == expected_points,
			"Database loading changed remaining spell points");
}

}

int main(int argc, char **argv) {
	try {
		require(argc == 2, "Usage: sorcery_save_tests <build-directory-for-test-saves>");
		TemporarySaves temporary{argv[1]};
		System system{argc, argv}; // CTest selects SDL's dummy audio backend; no graphics are initialized.
		require(system.files != nullptr, "Headless system initialization failed");
		Context ctx{};
		ctx.system = &system;
		ctx.files = system.files.get();
		ctx.strings = system.strings.get();
		ctx.random = system.random.get();
		ctx.config = system.config.get();
		Resources resources{ctx};
		ctx.resources = &resources;
		check_recall_description(ctx);
		// Runtime assets are read-only inputs. Every game/character write uses this unique directory.
		SaveStore saves{temporary.path / "game.json", temporary.path / "characters"};
		ctx.saves = &saves;
		Game game{ctx};
		ctx.game = &game;
		check_restoration(ctx, game);
		check_field_casting(ctx, game);
		check_carried_regeneration(ctx);
		check_regeneration_limits(ctx);
		check_expedition(ctx, game);
		check_healing_targets(ctx, game);
		check_party_gold(ctx, game);
		check_healing_dice(ctx);
		check_inventory_slots();
		check_castle_teleport(ctx);
		check_hit_points();
		check_temple_patients(ctx, game);
		std::cout << "Binary quickload and XML character restoration checks passed\n";
	} catch (const std::exception &error) {
		std::cerr << error.what() << '\n';
		return 1;
	}
	return 0; // SDL_main is an ordinary function on Windows, not C++'s special main.
}
