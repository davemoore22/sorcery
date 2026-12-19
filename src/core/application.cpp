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

#include "core/application.hpp"
#include "cereal/archives/binary.hpp"	  // for BinaryInputArchive, Binary...
#include "common/enum.hpp"				  // for Class, Align, Align::NO_ALIGN
#include "core/audio/audioplayer.hpp"	  // for AudioPlayer
#include "core/audio/music.hpp"			  // for Track
#include "core/controller/controller.hpp" // for Controller
#include "core/debug.hpp"
#include "core/define.hpp" // for EXPEDITION_GOTO, EXPEDITIO...
#include "core/diagnostics.hpp"
#include "core/enum.hpp" // for CharacterSlot
#include "core/profiler.hpp"
#include "core/resources.hpp"			 // for Resources
#include "core/system.hpp"				 // for System
#include "display/animation.hpp"		 // for Animation
#include "display/display.hpp"			 // for Display
#include "display/ui/popupmanager.hpp"	 // for PopupManager
#include "display/ui/ui.hpp"			 // for UI
#include "drawables/define.hpp"			 // for ABORT_GAME, LEAVE_GAME
#include "engine/define.hpp"			 // for RETURN_TO_TOWN
#include "engine/engine.hpp"			 // for Engine
#include "frontend/mainmenu.hpp"		 // for MainMenu
#include "frontend/splash.hpp"			 // for Splash
#include "game/game.hpp"				 // for Game
#include "generated/version.hpp"		 // for VERSION, LABEL, DATE
#include "modules/castle.hpp"			 // for Castle
#include "modules/edgeoftown.hpp"		 // for EdgeOfTown
#include "resources/imagestore.hpp"		 // for ImageStore
#include "resources/itemstore.hpp"		 // for ItemStore
#include "types/character/character.hpp" // for Character
#include "types/character/create.hpp"	 // for CharacterCreate
#include "types/character/inventory.hpp" // for Inventory
#include "types/enum.hpp"				 // for TypeID, TypeID::LEATHER_ARMOR
#include "types/item/itemtype.hpp"		 // for ItemType
#include "types/scopedtimer.hpp"
#include "types/state.hpp" // for State
#include <algorithm>	   // for __contains_fn, __transform_fn
#include <array>
#include <cctype>  // for tolower
#include <cerrno>  // for errno
#include <csignal> // for signal, SIGINT, SIGTERM
#include <cstdint>
#include <cstdlib>	 // for abort
#include <cstring>	 // for strerror
#include <exception> // for exception, exception_ptr
#include <format>
#include <fstream>	// for basic_ostream, operator<<
#include <iostream> // for cerr
#include <map>		// for map
#include <print>
#include <stdexcept> // for runtime_error
#include <typeinfo>	 // for type_info
#include <utility>	 // for move

namespace {

auto print_version() -> void {

	std::println("Sorcery {} ({}) - {}", Sorcery::Build::VERSION, Sorcery::Build::LABEL, Sorcery::Build::DATE);
}

auto print_help() -> void {

	std::println(R"(Sorcery - Command Line Options

Usage: sorcery [options]

General:
  -h, --help       Display this help message
  -v, --version    Display version and build information
  --mute           Disable sound
  --no-images      Disable image loading (draw blank placeholders)

Game Startup:
  --new            Skip the main menu and start a new game
  --load           Skip the main menu and load an existing game
  --quickstart     Skip the main menu and start a new game with
                   12 pregenerated and leveled characters
  --start-engine   With --quickstart, go directly to the dungeon
  --go-to          With --start-engine, go to the coordinates and
                   floor specified in config.ini

Diagnostics:
  --debug          Enable the developer console (Log tab)
  --profile        Enable the developer console (Profiler tab)

                   Press tilde/backtick (`) to toggle the console.
                   --debug and --profile can be used together.
)");
}

} // namespace

/// @brief Standard Constructor
/// @param argc
/// @param argv
Sorcery::Application::Application(int argc, char **argv) {

	// Setup a Global Exception Handler as early as possible
	std::set_terminate([]() -> void {
		std::cerr << "Terminate called after throwing an instance of ";
		try {
			std::rethrow_exception(std::current_exception());
		} catch (const std::exception &ex) {
			std::cerr << typeid(ex).name() << std::endl;
			std::cerr << "  what(): " << ex.what() << std::endl;
		} catch (...) {
			std::cerr << typeid(std::current_exception()).name() << std::endl;
			std::cerr << " ...something else!" << std::endl;
		}
		std::cerr << "errno: " << errno << ": " << std::strerror(errno) << std::endl;
		std::abort();
	});

	install_signal_handlers();

	// Get any command line arguments
	_args.clear();
	_args.reserve(argc);
	for (int i = 0; i < argc; ++i) {
		_args.emplace_back(argv[i]);

		std::ranges::transform(_args.back(), _args.back().begin(), [](unsigned char c) {
			return static_cast<char>(std::tolower(c));
		});
	}

	constexpr auto PARAM_VERSION{"--version"sv};
	constexpr auto PARAM_DEBUG{"--debug"sv};
	constexpr auto PARAM_PROFILE{"--profile"sv};
	constexpr auto PARAM_HELP{"--help"sv};

	if (_check_param("--help") || _check_param("-h")) {
		print_help();
		std::exit(EXIT_SUCCESS);
	}

	if (_check_param("--version") || _check_param("-v")) {
		print_version();
		std::exit(EXIT_SUCCESS);
	}

	// Initialise runtime diagnostics
	auto &diagnostics{Diagnostics::instance()};
	const bool debug_enabled{_check_param(PARAM_DEBUG)};

	diagnostics.set_debug_enabled(debug_enabled);
	diagnostics.set_terminal_enabled(false);

	DEBUG_LOG("Runtime diagnostics initialised");

	// Initialise runtime profiling
	auto &profiler{Profiler::instance()};
	profiler.set_enabled(_check_param(PARAM_PROFILE));

	// And the Context object used for DI
	ctx = Context{};
	ctx.application = this;

	// Set up all the Core Modules (and populate the DI helper as we go)
	_system = std::make_unique<System>(argc, argv);
	ctx.system = _system.get();
	ctx.animation = _system->animation.get();
	ctx.audio = _system->audio.get();
	ctx.config = _system->config.get();
	ctx.files = _system->files.get();
	ctx.random = _system->random.get();
	ctx.strings = _system->strings.get();
	_resources = std::make_unique<Resources>(ctx);
	ctx.resources = _resources.get();
	ctx.saves = _resources->saves.get();
	_display = std::make_unique<Display>(ctx);
	ctx.display = _display.get();
	_controller = std::make_unique<Controller>(ctx);
	ctx.controller = _controller.get();
	_ui = std::make_unique<UI>(ctx);
	ctx.ui = _ui.get();
	ctx.menubuilder = _ui->menubuilder.get();
	// ctx.components = _ui->components.get(); // set in ui constructor
	ctx.images = _ui->images.get();
	ctx.fonts = _ui->fonts.get();

	// The UI does not have an ImGui context yet. Do not open, load, or replace the persistent save from Game's
	// constructor.
	_game = std::make_unique<Game>(ctx, Game::Initialisation::EMPTY);
	ctx.game = _game.get();

	// Frontend Game Modules
	_main_menu = std::make_unique<MainMenu>(ctx);
	_splash = std::make_unique<Splash>(ctx);

	// Castle/Town/etc Modules
	_castle = std::make_unique<Castle>(ctx);
	_edge_of_town = std::make_unique<EdgeOfTown>(ctx);

	// Game Engine
	_engine = std::make_unique<Engine>(ctx);
}

/// @brief
/// @param filename
/// @return
auto Sorcery::Application::save_state_to_binary(const std::filesystem::path &filename) -> bool {

	// Handling added to deal with incomatible save states from earlier Alpha builds. A header is written before the
	// Cereal payload, and the deserializer checks for it.
	try {

		std::ofstream output{filename, std::ios::binary | std::ios::trunc};
		if (!output)
			throw std::runtime_error{"Cannot open the quicksave file for writing."};

		// Write a fixed header BEFORE the Cereal payload. Headerless files from earlier Alpha builds must never reach
		// the deserializer.
		output.write(SAVE_STATE_MAGIC.data(), static_cast<std::streamsize>(SAVE_STATE_MAGIC.size()));
		const std::uint32_t version{SAVE_STATE_VERSION};
		output.write(reinterpret_cast<const char *>(&version), sizeof(version));
		if (!output)
			throw std::runtime_error{"Cannot write the quicksave header."};

		{
			cereal::BinaryOutputArchive archive{output};
			archive(*_game, *_controller);
		}
		output.flush();
		if (!output)
			throw std::runtime_error{"Cannot finish writing the quicksave."};

		return true;

	} catch (const std::exception &error) {

		DEBUG_LOGF("Quicksave failed: {}", error.what());
		std::cerr << "Quicksave failed: " << error.what() << '\n';
		ctx.ui->popup_manager->open_dialog("global:notice_oops", Enums::Layout::DialogType::OK,
										   std::format("Cannot save this game state.\n{}", error.what()));
		return false;
	}
}

/// @brief
/// @param filename
/// @return
auto Sorcery::Application::load_state_from_binary(const std::filesystem::path &filename) -> bool {

	// Handling added to deal with incomatible save states from earlier Alpha builds. A header is written before the
	// Cereal payload, and the deserializer checks for it.
	try {

		std::ifstream input{filename, std::ios::binary};
		if (!input)
			throw std::runtime_error{"The quicksave file could not be opened."};

		std::array<char, SAVE_STATE_MAGIC.size()> signature{};
		std::uint32_t version{};
		input.read(signature.data(), static_cast<std::streamsize>(signature.size()));
		input.read(reinterpret_cast<char *>(&version), sizeof(version));
		if (!input || signature != SAVE_STATE_MAGIC)
			throw std::runtime_error{"Unrecognised or legacy quicksave format."};
		if (version != SAVE_STATE_VERSION)
			throw std::runtime_error{
				std::format("Quicksave version {} is incompatible (expected {}).", version, SAVE_STATE_VERSION)};

		// Deserialise into isolated, non-persistent objects. Failed Cereal reads and post_construct() calls cannot
		// modify the current session.
		Game staged_game{ctx, Game::Initialisation::EMPTY};
		Controller staged_controller{ctx};
		{
			cereal::BinaryInputArchive archive{input};
			archive(staged_game, staged_controller);
		}

		if (!staged_game.state)
			throw std::runtime_error{"Quicksave is missing its game state."};
		for (const auto id : staged_game.state->get_party_characters()) {
			if (!staged_game.characters.contains(id))
				throw std::runtime_error{"Quicksave refers to a missing party member."};
		}

		const auto valid_screen = [](const Enums::Screen screen) -> bool {
			return screen >= Enums::Screen::NONE && screen <= Enums::Screen::CREATE_CONFIRM;
		};
		if (!valid_screen(staged_controller.is_at()) || !valid_screen(staged_controller.get_last_screen()))
			throw std::runtime_error{"Quicksave contains an invalid screen identifier."};
		if (input.peek() != std::char_traits<char>::eof())
			throw std::runtime_error{"Quicksave contains unexpected trailing data."};
		if (input.bad())
			throw std::runtime_error{"Error reading the quicksave file."};

		// No-throw commit: the live Game/Controller objects and their runtime helper references keep the same
		// addresses. Swap ONLY Cereal fields.
		_game->swap_saved_state(staged_game);
		_controller->swap_saved_state(staged_controller);
		ctx.ui->close_all_popups();
		DEBUG_LOGF("Loaded quicksave {}", filename.string());
		return true;

	} catch (const std::exception &error) {

		DEBUG_LOGF("Quickload rejected: {}", error.what());
		std::cerr << "Quickload rejected: " << error.what() << '\n';
		ctx.ui->popup_manager->open_dialog(
			"global:notice_oops", Enums::Layout::DialogType::OK,
			std::format("Cannot load this saved state.\n\n{}\nYour current game is unchanged.", error.what()));
		return false;
	}
}

/// @brief Default Destructor
Sorcery::Application::~Application() {}

auto Sorcery::Application::get_resources() const -> Resources * {

	return ctx.resources;
}

/// @brief  Start the Game
/// @return
auto Sorcery::Application::start() -> int {

	PROFILE_SCOPE("Application::start");

	ctx.ui->start();

	_splash->start();
	_splash->stop();

	ctx.animation->refresh_colcyc();
	ctx.animation->start_colcycl_th();
	ctx.animation->refresh_wp();
	ctx.animation->start_wp_th();

	const auto plan{_build_startup_plan()};

	// The UI and splash have now initialised ImGui. Check an existing save before showing the main menu, but never
	// touch it for --new/--quickstart.
	if (!plan.bypass_menu && ctx.controller->has_saved_game())
		(void)_load_existing_game();

	auto flow{_flow_from_startup_plan(plan)};

	// Main Menu Loop
	while (flow != AppFlow::QUIT && flow != AppFlow::ABORT) {
		switch (flow) {
		case AppFlow::MAIN_MENU:
			flow = _run_main_menu();
			break;

		case AppFlow::NEW_GAME:
			_start_new_game(true);
			ctx.images->unload_all();
			flow = AppFlow::TOWN;
			break;

		case AppFlow::CONTINUE_GAME:
			if (!ctx.controller->has_saved_game() || !_load_existing_game()) {
				flow = AppFlow::MAIN_MENU;
				break;
			}

			ctx.images->unload_all();
			flow = AppFlow::TOWN;
			break;

		case AppFlow::TOWN:
			flow = _run_town();
			break;

		case AppFlow::MAZE:
			flow = _run_maze(EXPEDITION_START);
			break;

		case AppFlow::MAZE_WITH_GOTO:
			flow = _run_maze(EXPEDITION_GOTO);
			break;

		case AppFlow::RESTART_MAZE:
			flow = _run_restart_maze(EXPEDITION_RESTART);
			break;

		case AppFlow::LEAVE_GAME:
			ctx.game->save_game();
			ctx.controller->set_game(nullptr);
			flow = AppFlow::MAIN_MENU;
			break;

		default:
			flow = AppFlow::ABORT;
			break;
		}
	}
	ctx.audio->set_track(Enums::Audio::Track::NONE);
	ctx.ui->stop();

	return 0;
}

/// @brief
/// @return
auto Sorcery::Application::_run_town() -> AppFlow {

	ctx.audio->set_track(Enums::Audio::Track::TOWN);

	while (true) {

		const auto castle_result{_castle->start()};
		if (castle_result == LEAVE_GAME)
			ctx.audio->set_track(Enums::Audio::Track::MAIN_MENU);

		_castle->stop();

		if (castle_result == ABORT_GAME)
			return AppFlow::ABORT;

		if (castle_result == LEAVE_GAME)
			return AppFlow::LEAVE_GAME;

		if (castle_result != CASTLE_GO_TO_EDGE_OF_TOWN)
			continue;

		const auto edge_result{_edge_of_town->start(DEST_NONE)};

		switch (edge_result) {
		case EDGE_OF_TOWN_GO_TO_MAZE:
		case RESTART_MAZE:
			ctx.audio->set_track(Enums::Audio::Track::ENGINE);
			break;

		case LEAVE_GAME:
			ctx.audio->set_track(Enums::Audio::Track::MAIN_MENU);
			break;

		default:
			break;
		}

		_edge_of_town->stop();

		switch (edge_result) {

		case EDGE_OF_TOWN_GO_TO_CASTLE:
		case RETURN_TO_TOWN:
			continue;

		case EDGE_OF_TOWN_GO_TO_MAZE:
			return AppFlow::MAZE;

		case RESTART_MAZE:

			return AppFlow::RESTART_MAZE;

		case EDGE_OF_TOWN_GO_TO_TRAINING:
			return AppFlow::TRAINING;

		case LEAVE_GAME:
			return AppFlow::LEAVE_GAME;

		case ABORT_GAME:
			return AppFlow::ABORT;

		default:
			continue;
		}
	}
}

/// @brief
/// @param plan
/// @return
auto Sorcery::Application::_flow_from_startup_plan(const StartupPlan &plan) -> AppFlow {

	if (!plan.bypass_menu)
		return AppFlow::MAIN_MENU;

	switch (plan.bootstrap) {
	case GameBootstrap::LOAD_GAME:

		// --load must return to the menu rather than enter town with a partially restored game if the save is
		// incompatible or corrupt.
		if (!ctx.controller->has_saved_game() || !_load_existing_game())
			return AppFlow::MAIN_MENU;
		break;

	case GameBootstrap::NEW_GAME:
		_start_new_game(plan.party == PartyMode::QUICKSTART);
		break;

	default:
		return AppFlow::MAIN_MENU;
	}

	if (plan.location == StartLocation::MAZE)
		return AppFlow::MAZE;
	else if (plan.location == StartLocation::MAZE_WITH_GOTO)
		return AppFlow::MAZE_WITH_GOTO;

	return AppFlow::TOWN;
}

/// @brief
/// @param mode
/// @return
auto Sorcery::Application::_run_maze(const int mode) -> AppFlow {

	ctx.game->enter_maze();

	ctx.audio->set_track(Enums::Audio::Track::ENGINE);

	const auto result{_engine->start(mode)};

	if (result == LEAVE_GAME)
		ctx.audio->set_track(Enums::Audio::Track::MAIN_MENU);
	else if (result != ABORT_GAME)
		ctx.audio->set_track(Enums::Audio::Track::TOWN);

	_engine->stop();

	if (result == ABORT_GAME)
		return AppFlow::ABORT;

	if (result == LEAVE_GAME)
		return AppFlow::LEAVE_GAME;

	return AppFlow::TOWN;
}

/// @brief
/// @param mode
/// @return
auto Sorcery::Application::_run_restart_maze(const int mode) -> AppFlow {

	ctx.game->restart_maze(ctx.controller->get_character(Enums::CharacterSlot::RESTART));

	ctx.audio->set_track(Enums::Audio::Track::ENGINE);

	const auto result{_engine->start(mode)};
	_engine->stop();

	if (result == ABORT_GAME)
		return AppFlow::ABORT;

	if (result == LEAVE_GAME)
		return AppFlow::LEAVE_GAME;

	return AppFlow::TOWN;
}

/// @brief
/// @return
auto Sorcery::Application::_build_startup_plan() -> StartupPlan {

	// Command-line parameters
	constexpr auto PARAM_NO_IMAGES{"--no-images"sv};
	constexpr auto PARAM_LOAD_GAME{"--load"sv};
	constexpr auto PARAM_NEW_GAME{"--new"sv};
	constexpr auto PARAM_QUICKSTART{"--quickstart"sv};
	constexpr auto PARAM_START_ENGINE{"--start-engine"sv};
	constexpr auto PARAM_GO_TO{"--go-to"sv};
	constexpr auto PARAM_MUTE{"--mute"sv};

	const bool load_game{_check_param(PARAM_LOAD_GAME)};
	const bool new_game{_check_param(PARAM_NEW_GAME)};
	const bool quickstart{_check_param(PARAM_QUICKSTART)};
	const bool start_engine{_check_param(PARAM_START_ENGINE)};
	const bool go_to{_check_param(PARAM_GO_TO)};

	// Independent global modifier
	if (_check_param(PARAM_NO_IMAGES))
		ctx.images->show_images = false;
	if (_check_param(PARAM_MUTE))
		ctx.audio->mute = true;

	// Validate mutually exclusive bootstrap options
	const int bootstrap_count = (load_game ? 1 : 0) + (new_game ? 1 : 0) + (quickstart ? 1 : 0);

	if (bootstrap_count > 1)
		throw std::runtime_error("Invalid startup parameters");

	if (load_game && start_engine)
		throw std::runtime_error("--load cannot be combined with --start-engine");

	if (go_to && !start_engine)
		throw std::runtime_error("--go-to requires --start-engine");

	// Build the startup plan
	StartupPlan plan{};

	// Aliases / shortcuts (highest priority first)
	if (start_engine) {

		// Alias: new game + quickstart + go to maze
		plan.bypass_menu = true;
		plan.bootstrap = GameBootstrap::NEW_GAME;
		plan.party = PartyMode::QUICKSTART;
		plan.location = StartLocation::MAZE;

		if (go_to) {
			plan.go_to = true;
			plan.location = StartLocation::MAZE_WITH_GOTO;
		}

	} else if (quickstart) {

		// Alias: new game + quickstart party
		plan.bypass_menu = true;
		plan.bootstrap = GameBootstrap::NEW_GAME;
		plan.party = PartyMode::QUICKSTART;

	} else if (new_game) {
		plan.bypass_menu = true;
		plan.bootstrap = GameBootstrap::NEW_GAME;

	} else if (load_game) {
		plan.bypass_menu = true;
		plan.bootstrap = GameBootstrap::LOAD_GAME;
	}

	return plan;
}

/// @brief
/// @return
auto Sorcery::Application::update() -> void {

	if (signal_shutdown_requested()) {
		ctx.controller->set_flag("want_abort_game");
	}

	ctx.audio->update();
}

/// @brief
/// @return
auto Sorcery::Application::_run_main_menu() -> AppFlow {

	ctx.audio->set_track(Enums::Audio::Track::MAIN_MENU);

	// The menu itself initialises the controller input modes. Hand the deferred warning to it so the OK dialog can
	// receive input correctly.
	auto notice{std::exchange(_pending_saved_game_notice, std::nullopt)};
	const auto result{_main_menu->start(std::move(notice))};

	switch (result) {

	case MAIN_MENU_NEW_GAME:
	case MAIN_MENU_CONTINUE_GAME:
		ctx.audio->set_track(Enums::Audio::Track::TOWN);
		break;

	case MAIN_MENU_EXIT_GAME:
	case ABORT_GAME:
		ctx.audio->set_track(Enums::Audio::Track::NONE);
		break;
	}
	_main_menu->stop();

	switch (result) {
	case MAIN_MENU_NEW_GAME:
		return AppFlow::NEW_GAME;

	case MAIN_MENU_CONTINUE_GAME:
		return AppFlow::CONTINUE_GAME;

	case MAIN_MENU_EXIT_GAME:
		return AppFlow::QUIT;

	case ABORT_GAME:
		return AppFlow::ABORT;

	default:
		return AppFlow::MAIN_MENU;
	}
}

/// @brief
/// @param mode
/// @return
auto Sorcery::Application::_do_restart_expedition(const int mode) -> int {

	ctx.game->restart_maze(ctx.controller->get_character(Enums::CharacterSlot::RESTART));

	ctx.audio->set_track(Enums::Audio::Track::ENGINE);

	auto what{_engine->start(mode)};
	_engine->stop();

	return what;
}

/// @brief
/// @param mode
/// @return
auto Sorcery::Application::_do_start_expedition(const int mode) -> int {

	ctx.game->enter_maze();

	ctx.audio->set_track(Enums::Audio::Track::ENGINE);

	auto what{_engine->start(mode)};
	_engine->stop();

	return what;
}

/// @brief
/// @return
auto Sorcery::Application::_load_existing_game() -> bool {

	ctx.controller->set_busy(true);
	try {

		// Stage all disk deserialisation away from the live Game. A failed version check, XML parse or character load
		// leaves it unchanged.
		Game staged{ctx, Game::Initialisation::EMPTY};
		staged.load_game();
		if (!staged.state)
			throw std::runtime_error{"Saved game contains no game state."};
		for (const auto id : staged.state->get_party_characters()) {
			if (!staged.characters.contains(id))
				throw std::runtime_error{"Saved game refers to a missing party member."};
		}
		staged.post_construct(ctx);

		// No-throw commit preserves Game's address and the runtime helpers which reference it, just as the
		// transactional F10 load does.
		ctx.game->swap_saved_state(staged);
		ctx.controller->set_game(ctx.game);
		ctx.controller->set_saved_game_incompatible(false);
		ctx.controller->set_busy(false);
		_pending_saved_game_notice.reset();
		return true;

	} catch (const std::exception &error) {

		ctx.controller->set_busy(false);
		ctx.controller->set_saved_game_incompatible(true);
		DEBUG_LOGF("Existing saved game rejected: {}", error.what());
		_pending_saved_game_notice = std::format(
			"Cannot load the existing saved game.\n{}\n\n"
			"Your save files have not been changed.\n"
			"Starting a new game will replace them.",
			error.what());
		return false;
	}
}

/// @brief
/// @param quickstart
/// @return
auto Sorcery::Application::_start_new_game(const bool quickstart) -> void {

	ctx.controller->set_busy(true);
	ctx.ui->display_refresh();
	ctx.game->wipe_data();
	ctx.game->create_game();
	ctx.game->save_game();
	ctx.controller->set_busy(false);
	ctx.controller->set_game(ctx.game);
	ctx.controller->set_saved_game_incompatible(false);
	_pending_saved_game_notice.reset();

	if (quickstart)
		_add_quickstart_party();
}

/// @brief
/// @return
auto Sorcery::Application::_add_quickstart_party() -> void {

	constexpr auto LEVEL_BOOST{1};

	ctx.game->state->clear_party();

	// Create a new random party of a random alignment
	using enum Enums::Character::Align;
	auto first{NO_ALIGN}, second{NO_ALIGN}, align{NO_ALIGN};
	if (ctx.get_random(Enums::System::Random::D2) == 1) {
		first = GOOD;
		second = EVIL;
	} else {
		first = EVIL;
		second = GOOD;
	}

	for (int i = 0; i < 12; i++) {

		auto pc{Character(&ctx)};

		align = i > 5 ? first : second;

		switch (i % 6) {
			using enum Enums::Character::Align;
			using enum Enums::Character::Class;
		case 0:
			pc.create().create_class_alignment(FIGHTER, align);
			break;
		case 1:
			pc.create().create_class_alignment(FIGHTER, NEUTRAL);
			break;
		case 2:
			pc.create().create_class_alignment(THIEF, NEUTRAL);
			break;
		case 3:
			pc.create().create_class_alignment(PRIEST, align);
			break;
		case 4:
			pc.create().create_class_alignment(BISHOP, align);
			break;
		case 5:
			pc.create().create_class_alignment(MAGE, NEUTRAL);
			break;
		default:
			break;
		}

		pc.create().finalise();
		pc.create().set_stage(Enums::Character::Stage::COMPLETED);
		pc.inventory.clear();

		const auto add_item = [&](const Enums::Items::TypeID id, const bool known) {
			const auto &item_type{ctx.resources->items->get(id)};

			pc.inventory.add_type(item_type, item_type.is_class_usable(pc.get_class()), known);
		};

		switch (pc.get_class()) { // NOLINT(clang-diagnostic-switch)
			using enum Enums::Character::Class;
			using enum Enums::Items::TypeID;
		case FIGHTER:
		case LORD:
		case SAMURAI:
			add_item(LEATHER_ARMOR, true);
			add_item(LONG_SWORD, true);
			// add_item(GARB_OF_LORDS, true);
			// add_item(MURAMASA_BLADE, true);
			break;
		case MAGE:
			add_item(ROBES, false);
			add_item(DAGGER, false);
			break;
		case PRIEST:
		case BISHOP:
			add_item(ROBES, true);
			add_item(STAFF, true);
			// add_item(POTION_OF_DIOS, false);
			// add_item(LONG_SWORD_PLUS_2, false);
			// add_item(ROBE_OF_CURSES, false);
			break;
		case THIEF:
		case NINJA:
			add_item(LEATHER_ARMOR, true);
			add_item(SHORT_SWORD, true);
			// add_item(DAGGER_OF_THIEVES, true);
			// add_item(SHURIKENS, true);
		default:
			break;
		}

		for (auto i = 1; i <= LEVEL_BOOST; i++)
			pc.create().level_up();

		if (i < 6)
			pc.set_location(Enums::Character::Location::PARTY);
		else
			pc.set_location(Enums::Character::Location::TAVERN);
		auto char_id{ctx.game->save_character(pc)};

		ctx.game->characters.emplace(char_id, std::move(pc));
		if (i < 6)
			ctx.game->state->add_character_to_party(char_id);
	}

	ctx.game->save_game();
}

/// @brief
/// @return
auto Sorcery::Application::_continue_existing_game() -> int {

	// Placeholder
	return 0;
}

/// @brief Stop the Game
/// @return
auto Sorcery::Application::stop() -> void {

	// Stop relevant animation worker threads
	ctx.animation->stop_colcyc_th();
	ctx.animation->stop_wp_th();
};

/// @brief Check for a command line parameter
/// @param param
/// @return
auto Sorcery::Application::_check_param(std::string_view param) const -> bool {

	return std::ranges::contains(_args, param);
}

/// @brief
/// @return
auto Sorcery::Application::install_signal_handlers() -> void {

	std::signal(SIGTERM, _handle_signal);
	std::signal(SIGINT, _handle_signal);
}

/// @brief
/// @param signal
/// @return
auto Sorcery::Application::_handle_signal([[maybe_unused]] int signal) -> void {

	_signal_shutdown_requested.store(true, std::memory_order_relaxed);
}

/// @brief
/// @return
auto Sorcery::Application::signal_shutdown_requested() -> bool {

	return _signal_shutdown_requested.load(std::memory_order_relaxed);
}
