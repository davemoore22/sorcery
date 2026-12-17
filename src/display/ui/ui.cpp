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

#include "display/ui/ui.hpp"
#include "backends/imgui_impl_opengl3.h"	 // for ImGui_ImplOpenGL3_NewFrame
#include "backends/imgui_impl_sdl2.h"		 // for ImGui_ImplSDL2_NewFrame
#include "common/enum.hpp"					 // for Options, Feature, Ability
#include "common/macro.hpp"					 // for CAPITALISE
#include "common/types.hpp"					 // for Coordinate, Spell, Size
#include "core/audio/audioplayer.hpp"		 // for AudioPlayer
#include "core/context.hpp"					 // for Context
#include "core/controller/actionhandler.hpp" // for ControllerActionHandler
#include "core/controller/controller.hpp"	 // for Controller
#include "core/controller/inputhandler.hpp"	 // for ControllerInputHandler
#include "core/controller/menubuilder.hpp"	 // for MenuBuilder
#include "core/controller/menuhandler.hpp"	 // for ControllerMenuHandler
#include "core/debug.hpp"					 // for DEBUG_LOGF
#include "core/define.hpp"					 // for WINDOW_LAYER_TEXTS, WIN...
#include "core/enum.hpp"					 // for Screen, CharacterSlot
#include "core/help.hpp"					 // for MAX_GLYPHS, HelpEntry
#include "core/macro.hpp"					 // for CSTR
#include "core/resources.hpp"				 // for Resources
#include "core/system.hpp"					 // for System
#include "display/animation.hpp"			 // for Animation
#include "display/display.hpp"				 // for Display, DisplayMetrics
#include "display/render.hpp"				 // for Render
#include "display/ui/atlasimage.hpp"		 // for AtlasImage, AtlasDrawMode
#include "display/ui/debugconsole.hpp"
#include "display/ui/mapview.hpp" // for MapGeometry, MapView
#include "display/ui/menunavigation.hpp"
#include "display/ui/popupmanager.hpp"	 // for PopupManager
#include "display/ui/screenrenderer.hpp" // for ScreenRenderer
#include "display/ui/uimetrics.hpp"		 // for UIMetrics
#include "display/ui/uistyle.hpp"		 // for set_text_bright, icon_c...
#include "drawables/frame.hpp"			 // for Frame
#include "drawables/menu.hpp"			 // for Menu
#include "drawables/videoplayer.hpp"	 // for VideoPlayer
#include "engine/define.hpp"			 // for GRAVESTONE_GFX_ID
#include "engine/types.hpp"				 // for Vertex, VertexArray
#include "game/cheat.hpp"				 // for Cheat
#include "game/game.hpp"				 // for Game
#include "imgui.h"						 // for ImVec2, ImVec4, GetMain...
#include "imgui_internal.h"				 // for ImGuiSelectableFlagsPri...
#include "magic/enum.hpp"				 // for SpellType, SpellID
#include "misc/cpp/imgui_stdlib.h"		 // for InputText
#include "resources/componentstore.hpp"	 // for ComponentStore
#include "resources/define.hpp"			 // for MAPS_TEXTURE, ICONS_TEX...
#include "resources/fontstore.hpp"		 // for FontInfo, FontStore
#include "resources/imagehandle.hpp"	 // for Image
#include "resources/imagestore.hpp"		 // for ImageStore
#include "resources/itemstore.hpp"		 // for ItemStore
#include "resources/levelstore.hpp"		 // for LevelStore
#include "resources/monsterstore.hpp"	 // for MonsterStore
#include "resources/spellstore.hpp"		 // for SpellStore
#include "types/character/character.hpp" // for Character
#include "types/character/create.hpp"	 // for CharacterCreate
#include "types/character/inventory.hpp" // for Inventory
#include "types/character/magic.hpp"	 // for ConstCharacterMagic
#include "types/component.hpp"			 // for Component
#include "types/config.hpp"				 // for Config
#include "types/dice.hpp"				 // for Dice
#include "types/enum.hpp"				 // for ComponentType, Font, Class
#include "types/error.hpp"				 // for Error, operator<<
#include "types/item/item.hpp"			 // for Item
#include "types/item/itemtype.hpp"		 // for ItemType
#include "types/meta.hpp"				 // for enum_name, enum_cast
#include "types/monster/monstertype.hpp" // for MonsterType
#include "types/state.hpp"				 // for State
#include "types/world/explore.hpp"		 // for Explore
#include "types/world/level.hpp"		 // for Level
#include "types/world/tile.hpp"			 // for Tile
#include "version.hpp"					 // for DATE, LABEL
#include <SDL.h>						 // for SDL_Quit
#include <SDL_timer.h>					 // for SDL_GetTicks
#include <SDL_video.h>					 // for SDL_SetWindowFullscreen
#include <algorithm>					 // for min, remove_if, __trans...
#include <any>							 // for any
#include <array>						 // for array
#include <cctype>						 // for tolower
#include <chrono>						 // for steady_clock, operator+
#include <cmath>						 // for lerp
#include <compare>						 // for operator>=, strong_orde...
#include <cstdint>						 // for intptr_t, uintptr_t
#include <cstdlib>						 // for exit, EXIT_FAILURE
#include <exception>					 // for exception
#include <filesystem>					 // for path
#include <format>						 // for format
#include <functional>					 // for invoke
#include <imgui_sugar.hpp>				 // for BooleanGuard, with_Window
#include <imgui_toggle.h>				 // for Toggle
#include <iostream>						 // for basic_ostream, cerr
#include <map>							 // for map, operator==
#include <memory>						 // for unique_ptr, shared_ptr
#include <optional>						 // for optional, nullopt, null...
#include <regex>						 // for regex, regex_token_iter...
#include <string>						 // for basic_string, string
#include <string_view>					 // for basic_string_view, stri...
#include <utility>						 // for to_underlying, move, pair
#include <vector>						 // for vector

Sorcery::UI::UI(Context &ctx)
	: _ctx{ctx} {

	// Storage
	components = std::make_unique<ComponentStore>(_ctx.get_file(LAYOUT_FILE));
	images = std::make_unique<ImageStore>(_ctx);
	menubuilder = std::make_unique<MenuBuilder>(_ctx);

	_ctx.components = components.get();
	popup_manager = std::make_unique<PopupManager>(_ctx);
	screens = std::make_unique<ScreenRenderer>(*this, _ctx);
	metrics = std::make_unique<UIMetrics>(_ctx);
	debug_console = std::make_unique<DebugConsole>();

	// Can't create fontstore just yet as it needs IMGUI initialised

	// VFX and SFX players
	vfx_player = std::make_unique<VideoPlayer>();

	// Initialise main menu background vfx
	try {

		auto bg_vfx_path{_ctx.get_file(MAINMENU_VIDEO).string()};
		vfx_player->load(bg_vfx_path.c_str());

	} catch (std::exception &e) {

		Error error{Enums::System::Error::VFX_ERROR, e, "could not load main menu vfx!"};
		std::cerr << error;
		exit(EXIT_FAILURE);
	}

	// Window, Font, and Display Settings
	frame_rd = std::stoi(_ctx.get_config("Frame", "rounding"));
	ui_rd = std::stoi(_ctx.get_config("UI", "rounding"));

	// Updates _font_sz, _adj_grid_w, _adj_grid_h, and _grid_sz
	_ctx.display->resize();
	metrics->update(_ctx.display->get_display_metrics());

	// Render window
	render = std::make_unique<Render>(_ctx, !_ctx.get_config(Enums::Config::Options::CGA_GRAPHICS));

	// Ticks
	ticks = SDL_GetTicks();
};

Sorcery::UI::~UI() {}

auto Sorcery::UI::set_fullscreen(const bool value) -> void {

	const Uint32 flags{value ? static_cast<Uint32>(SDL_WINDOW_FULLSCREEN_DESKTOP) : 0u};

	if (SDL_SetWindowFullscreen(_ctx.display->get_SDL_window(), flags) != 0) {

		DEBUG_LOGF("Unable to change fullscreen mode: {}", SDL_GetError());

		return;
	}

	_ctx.display->resize();
	metrics->update(_ctx.display->get_display_metrics());
	_ctx.controller->set_fullscreen(value);
}

auto Sorcery::UI::start() -> void {

	// DEBUG_LOG("Starting UI...");

	// Initialise ImGUI to use SDL2/OpenGL
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	_io = &ImGui::GetIO();
	_io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	_io->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
	_io->ConfigFlags |= ImGuiConfigFlags_DockingEnable;
	_io->ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

	_imgui_ini_path = _ctx.get_file(IMGUI_INI_FILE).string();
	_io->IniFilename = CSTR(_imgui_ini_path);

	// DEBUG_LOGF("ImGui ini: {}", _imgui_ini_path);

	ImGui::StyleColorsClassic();
	ImGui_ImplSDL2_InitForOpenGL(_ctx.display->get_SDL_window(), _ctx.display->get_GL_context());
	ImGui_ImplOpenGL3_Init(_ctx.display->get_GLSL_version());

	if (_ctx.get_config(Enums::Config::Options::FULLSCREEN))
		set_fullscreen(true);
	else
		set_fullscreen(false);

	// Can create the fontstore now which loads the fonts
	fonts = std::make_unique<FontStore>(_ctx, _io);
	ui_colour = ImVec4{std::stof(_ctx.get_config("Frame", "frame_colour_red")),
					   std::stof(_ctx.get_config("Frame", "frame_colour_green")),
					   std::stof(_ctx.get_config("Frame", "frame_colour_blue")), 1.0};
	ui_bg_colour = ImVec4{std::stof(_ctx.get_config("Frame", "bg_colour_red")),
						  std::stof(_ctx.get_config("Frame", "bg_colour_green")),
						  std::stof(_ctx.get_config("Frame", "bg_colour_blue")), 1.0};
	ui_text_colour = ImVec4{std::stof(_ctx.get_config("Text", "text_colour_red")),
							std::stof(_ctx.get_config("Text", "text_colour_green")),
							std::stof(_ctx.get_config("Text", "text_colour_blue")), 1.0};
	_ui_music_volume_setting = std::stoi(_ctx.get_config("Media", "music_volume"));

	// Set the Default Fonts
	using enum Enums::Layout::Font;
	fonts->set_current_font(TEXT, _ctx.get_config("Font", "text"));
	fonts->set_current_font(DEFAULT, fonts->get_default_font());
	fonts->set_current_font(MONOSPACE, _ctx.get_config("Font", "monospace"));
	fonts->set_current_font(PROPORTIONAL, _ctx.get_config("Font", "proportional"));

	// Set the styles
	ImGuiStyle &style = ImGui::GetStyle();
	style.WindowRounding = ui_rd;
	style.ChildRounding = ui_rd;
	style.FrameRounding = ui_rd;
	style.PopupRounding = ui_rd;
	style.TabRounding = ui_rd;
	style.ChildBorderSize = ui_rd;
	if (_io->ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {

		style.WindowRounding = 0.0f;
		style.Colors[ImGuiCol_WindowBg].w = 1.0f;
	}

	selected.clear();
	highlighted.clear();

	selected["main_menu"] = 0;
	highlighted["main_menu"] = 0;
	selected["compendium_menu"] = 0;
	highlighted["compendium_menu"] = 0;

	selected["bestiary"] = 0;
	highlighted["bestiary"] = 0;
	selected["museum"] = 0;
	highlighted["museum"] = 0;
	selected["spellbook"] = 0;
	highlighted["spellbook"] = 0;
	selected["atlas"] = 0;
	highlighted["atlas"] = 0;
	selected["class_menu"] = 8;
	highlighted["class_menu"] = 8;

	ms_selected.fill(false);
	ps_selected.fill(false);

	_attract_data.clear();
}

auto Sorcery::UI::stop() -> void {

	// DEBUG_LOG("Stopping UI...");

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplSDL2_Shutdown();
	ImGui::DestroyContext();
	SDL_GL_DeleteContext(_ctx.display->get_GL_context());
	SDL_DestroyWindow(_ctx.display->get_SDL_window());
	SDL_Quit();
}

auto Sorcery::UI::display_refresh(std::any payload) -> void {

	// Refresh what we previously drew
	display_screen(_ctx.controller->get_last_screen(), payload);
}

auto Sorcery::UI::close_all_popups() -> void {

	popup_manager->reset();
}

// TODO: Don't move this for now
auto Sorcery::UI::display_engine() -> void {

	const auto gamepad_nav{!debug_console->visible() &&
						   (_ctx.controller->get_gamepad_ui_focus() || popup_manager->active())};

	_set_gamepad_navigation(gamepad_nav);

	// Start a new Rendering Frame
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();

	_setup_windows();

	// Background
	draw_components("engine_base_ui");

	if (!_ctx.controller->get_monochrome()) {
		auto bg_c{components->get("engine_base_ui:background_image")};
		draw_tiled_bg_atlas(&bg_c);
	}

	popup_manager->display();

	if (_ctx.get_flag("interface_ui") && _ctx.get_flag("interface_party_panel"))
		draw_party_panel();
	if (_ctx.get_flag("interface_ui")) {
		draw_compass();
		draw_buffbar();
		draw_minimap();
		draw_level_name();
		draw_icons();
		draw_save();
		draw_help_icon();
		draw_build_info();
		draw_ui_status();
	}

	// Dungeon View
	auto component{components->get("engine_base_ui:wire_frame_view")};
	render->draw(&component);

	// Transient overlay
	draw_transient();

	// And Cursor and Help etc on Top
	draw_debug();
	draw_cheat_tools();
	draw_help_window();
	draw_cursor();

	if (_ctx.controller->get_flag("debug_ui"))
		ImGui::ShowMetricsWindow();

	// Developer console
	debug_console->draw();

	ImGui::Render();

	_ctx.display->present(ImGui::GetDrawData());
}

auto Sorcery::UI::display_screen(const Enums::Screen screen, const std::any &payload) -> void {

	_ctx.controller->set_last_screen(screen);

	_set_gamepad_navigation(!debug_console->visible());

	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();

	if (ImGui::IsKeyPressed(ImGuiKey_GraveAccent, false))
		DEBUG_LOG("Console toggle key detected");

	_setup_windows();

	screens->display(screen, payload);

	// And Cursor and Help etc on Top
	if (screen != Enums::Screen::SPLASH) {
		draw_help_icon();
		draw_help_window();
		draw_cursor();
	}

	// Developer console
	debug_console->draw();

	ImGui::Render();

	_ctx.display->present(ImGui::GetDrawData());
}

// Preset all the (transparent) windows we will need (this should be called before anything else is drawn to the screen
// during each render)
auto Sorcery::UI::_setup_windows() -> void {

	const std::vector<std::string> windows{WINDOW_LAYER_BG,		WINDOW_LAYER_FRAMES, WINDOW_LAYER_VIEW,
										   WINDOW_LAYER_IMAGES, WINDOW_LAYER_TEXTS,	 WINDOW_LAYER_MENUS};

	const auto viewport{ImGui::GetMainViewport()};
	for (const auto &window : windows) {

		ImGui::SetNextWindowViewport(viewport->ID);
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(viewport->Size);
		auto alpha{window != WINDOW_LAYER_BG ? 0.0 : 1.0f};
		ImGui::SetNextWindowBgAlpha(alpha);
		set_StyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0, 0});
		set_StyleVar(ImGuiStyleVar_WindowBorderSize, 0);
		set_StyleVar(ImGuiStyleVar_WindowRounding, 0);
		auto flags{window == WINDOW_LAYER_MENUS ? ImGuiWindowFlags_NoDecoration
												: ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs};

		with_Window(window.c_str(), nullptr, flags){};
	}
}

// Colour Gradient Helper function
auto Sorcery::UI::get_hl_colour(const double percent) const -> ImColor {

	const auto first{ImVec4{0xbf, 0xbf, 0xff, static_cast<float>(_ctx.animation->fade)}};
	const auto second{ImVec4{0x00, 0x00, 0x3f, static_cast<float>(_ctx.animation->fade)}};

	const auto red{static_cast<int>(first.x + percent * (second.x - first.x))};
	const auto green{static_cast<int>(first.y + percent * (second.y - first.y))};
	const auto blue{static_cast<int>(first.z + percent * (second.z - first.z))};

	return ImColor{red, green, blue};
}

auto Sorcery::UI::_get_cursor_colour(const bool busy, const double percent) const -> ImVec4 {

	const auto pulse{static_cast<float>(percent * percent * (3.0 - (2.0 * percent)))};
	const auto dim{busy ? ImVec4{0.65f, 0.05f, 0.05f, 0.80f} : ImVec4{0.05f, 0.60f, 0.15f, 0.80f}};
	const auto bright{busy ? ImVec4{1.00f, 0.55f, 0.40f, 1.00f} : ImVec4{0.60f, 1.00f, 0.70f, 1.00f}};

	return lerp_colour_engine(dim, bright, pulse);
}
// Colour Gradient Helper function
auto Sorcery::UI::lerp_colour_engine(const ImVec4 col_from, const ImVec4 col_to, const double percent) const -> ImVec4 {

	const auto p{static_cast<float>(percent)};

	return ImVec4{std::lerp(col_from.x, col_to.x, p), std::lerp(col_from.y, col_to.y, p),
				  std::lerp(col_from.z, col_to.z, p), static_cast<float>(_ctx.animation->fade)};
}

// Colour Gradient Helper function
auto Sorcery::UI::lerp_colour(const ImVec4 col_from, const ImVec4 col_to, const double percent) const -> ImVec4 {

	const auto first{ImVec4{col_from.x, col_from.y, col_from.z, static_cast<float>(_ctx.animation->fade)}};
	const auto second{ImVec4{col_to.x, col_to.y, col_to.z, static_cast<float>(_ctx.animation->fade)}};

	const auto red{static_cast<int>(first.x + percent * (second.x - first.x))};
	const auto green{static_cast<int>(first.y + percent * (second.y - first.y))};
	const auto blue{static_cast<int>(first.z + percent * (second.z - first.z))};

	return ImVec4(red, green, blue, 1.0f);
}

// Wrapper for next function
auto Sorcery::UI::draw_image(std::string_view source, const int idx, const ImVec2 p_min, const ImVec2 p_sz) -> void {

	draw_fg_image_with_idx(source, idx, p_min, p_sz);
}

auto Sorcery::UI::draw_view_image(std::string_view source, const VertexArray &array) -> void {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_VIEW, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		if (!images->has_loaded(std::string{source}))
			images->load_image(std::string{source});

		auto *draw_list{ImGui::GetWindowDrawList()};
		const auto old_flags{draw_list->Flags};
		draw_list->Flags = ImDrawListFlags_None;
		const auto src_image{images->get(std::string{source})};

		// Vertex positions are Sorcery-local coordinates, but ImDrawList expects screen coordinates
		const auto origin{ImGui::GetWindowPos()};
		const auto screen_pos = [&](const ImVec2 pos) -> ImVec2 {
			return {origin.x + pos.x, origin.y + pos.y};
		};

		draw_list->AddImageQuad(src_image.texture, screen_pos(array.data[0].position),
								screen_pos(array.data[1].position), screen_pos(array.data[2].position),
								screen_pos(array.data[3].position), array.data[0].tex_coord, array.data[1].tex_coord,
								array.data[2].tex_coord, array.data[3].tex_coord,
								ImGui::ColorConvertFloat4ToU32(array.data[0].colour));

		draw_list->Flags = old_flags;
	}
}

// Handle drawing parts of a texture as specified by a tile index
auto Sorcery::UI::draw_fg_image_with_idx(std::string_view layer, std::string_view source, const int idx,
										 const ImVec2 p_min, const ImVec2 p_sz, const ImVec4 tint,
										 std::optional<ImageOffsetEffect> effect) -> void {

	if (!images->show_images) {

		// If we aren't drawing images, draw a suitable placeholder
		const auto *viewport{ImGui::GetMainViewport()};
		ImGui::SetNextWindowViewport(viewport->ID);
		with_Window(std::string(layer).c_str(), nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {
			ImGui::SetCursorPos(p_min);
			ImGui::GetWindowDrawList()->AddRectFilled(p_min, ImVec2(p_min.x + p_sz.x, p_min.y + p_sz.y),
													  ImColor{ImVec4{0.5f, 0.5f, 0.5f, static_cast<float>(_ctx.animation->fade)}});
		}

		return;
	}

	auto tile_row_count{0};
	auto tile_size{0};
	auto image_size{ImVec2{0, 0}};
	auto src_image{images->get(std::string{source})};
	if (source == KNOWN_CREATURES_TEXTURE || source == UNKNOWN_CREATURES_TEXTURE) {
		tile_row_count = CREATURE_TILE_ROW_COUNT;
		tile_size = src_image.width / CREATURE_TILE_ROW_COUNT;
		image_size.x = src_image.width;
		image_size.y = src_image.height;
	} else if (source == ITEMS_TEXTURE) {
		tile_row_count = ITEM_TILE_ROW_COUNT;
		tile_size = src_image.width / ITEM_TILE_ROW_COUNT;
		image_size.x = src_image.width;
		image_size.y = src_image.height;
	} else if (source == BACKGROUNDS_TEXTURE) {
		tile_row_count = BACKGROUNDS_TILE_ROW_COUNT;
		tile_size = src_image.width / BACKGROUNDS_TILE_ROW_COUNT;
		image_size.x = src_image.width;
		image_size.y = src_image.height;
	} else if (source == MAPS_TEXTURE) {
		tile_row_count = MAP_TILE_ROW_COUNT;
		tile_size = src_image.width / MAP_TILE_ROW_COUNT;
		image_size.x = src_image.width;
		image_size.y = src_image.height;
	} else if (source == ICONS_TEXTURE) {
		tile_row_count = ICONS_TILE_ROW_COUNT;
		tile_size = src_image.width / ICONS_TILE_ROW_COUNT;
		image_size.x = src_image.width;
		image_size.y = src_image.height;
	} else if (source == EVENTS_TEXTURE) {
		tile_row_count = EVENTS_TILE_ROW_COUNT;
		tile_size = src_image.width / EVENTS_TILE_ROW_COUNT;
		image_size.x = src_image.width;
		image_size.y = src_image.height;
	} else if (source == CONTROLS_TEXTURE) {
		tile_row_count = CONTROLS_TILE_ROW_COUNT;
		tile_size = src_image.width / CONTROLS_TILE_ROW_COUNT;
		image_size.x = src_image.width;
		image_size.y = src_image.height;
	}

	// Work out the source rect to copy
	const auto from{
		ImVec4(tile_size * (idx % tile_row_count), tile_size * (idx / tile_row_count), tile_size, tile_size)};
	const auto uv_0{ImVec2{from.x / image_size.x, from.y / image_size.y}};
	const auto uv_1{ImVec2{(from.x + tile_size) / image_size.x, (from.y + tile_size) / image_size.y}};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(std::string(layer).c_str(), nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {
		ImGui::SetCursorPos(ImVec2{p_min});
		auto src_image{images->get(std::string{source})};

		const auto texture{ImTextureRef(_to_imgui(src_image.texture))};

		if (effect) {

			const auto &offset_effect{*effect};

			const auto offset_colour{offset_effect.colour.value_or(ImVec4{tint.x * offset_effect.brightness,
																		  tint.y * offset_effect.brightness,
																		  tint.z * offset_effect.brightness, tint.w})};

			const ImVec4 offset_tint{offset_colour.x, offset_colour.y, offset_colour.z,
									 static_cast<float>(offset_colour.w * offset_effect.alpha * _ctx.animation->fade)};

			const ImVec2 offset_pos{p_min.x + offset_effect.offset.x, p_min.y + offset_effect.offset.y};

			ImGui::SetCursorPos(offset_pos);

			ImGui::ImageWithBg(texture, p_sz, uv_0, uv_1, ImVec4{0.0f, 0.0f, 0.0f, 0.0f}, offset_tint);
		}

		ImGui::SetCursorPos(p_min);

		const ImVec4 tint_col{tint.x, tint.y, tint.z, static_cast<float>(tint.w * _ctx.animation->fade)};

		ImGui::ImageWithBg(texture, p_sz, uv_0, uv_1, ImVec4{0.0f, 0.0f, 0.0f, 0.0f}, tint_col);
	}
}

// Handle drawing parts of a texture as specified by a tile index
auto Sorcery::UI::draw_fg_image_with_idx(std::string_view source, const int idx, const ImVec2 p_min, const ImVec2 p_sz,
										 const ImVec4 tint, std::optional<ImageOffsetEffect> effect) -> void {

	draw_fg_image_with_idx(WINDOW_LAYER_IMAGES, source, idx, p_min, p_sz, tint);
}

auto Sorcery::UI::draw_fg_image(Component *component) -> void {

	if (!images->show_images) {

		const auto *viewport{ImGui::GetMainViewport()};
		ImGui::SetNextWindowViewport(viewport->ID);
		with_Window(WINDOW_LAYER_IMAGES, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

			const auto x{std::invoke([&] {
				if (component->x == -1) {
					const auto viewport{ImGui::GetMainViewport()};
					return (viewport->Size.x - 200) / 2;
				} else
					return metrics->grid_pos(component->x, component->y).x;
			})};
			const auto y{std::invoke([&] {
				if (component->y == -1) {
					const auto viewport{ImGui::GetMainViewport()};
					return (viewport->Size.y - 200) / 2;
				} else
					return metrics->grid_pos(component->x, component->y).y;
			})};

			ImGui::SetCursorPos(metrics->grid_pos(x, y));
			const auto scaling{_ctx.display->get_display_metrics().scale};
			ImGui::GetWindowDrawList()->AddRectFilled(metrics->grid_pos(x, y),
													  metrics->grid_pos(x + 200 * scaling, y + 200 * scaling),
													  ImColor{ImVec4{0.5f, 0.5f, 0.5f, static_cast<float>(_ctx.animation->fade)}});
		}

		return;
	}

	if (component->get("source")) {
		const auto source{component->get("source").value()};
		const auto scale{component->get_float("scale")};

		// Load the image if necessary
		if (!images->has_loaded(source))
			images->load_image(source);

		// Work out any scaling if needed
		const auto scaling{_ctx.display->get_display_metrics().scale};
		auto src_image{images->get(source)};
		const auto resized{
			Size((intptr_t)src_image.width * scale * scaling, (intptr_t)src_image.height * scale * scaling)};

		// Work out where to draw the image
		const auto x{std::invoke([&] {
			if (component->x == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				return (viewport->Size.x - resized.w) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).x;
		})};
		const auto y{std::invoke([&] {
			if (component->y == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				return (viewport->Size.y - resized.h) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).y;
		})};

		// Draw the Image (with Alpha as well as Fade!)
		const auto *viewport{ImGui::GetMainViewport()};
		ImGui::SetNextWindowViewport(viewport->ID);
		with_Window(WINDOW_LAYER_IMAGES, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {
			ImGui::SetCursorPos(ImVec2{x, y});
			ImVec4 tint_col{ImVec4(1.0f, 1.0f, 1.0f, component->alpha * _ctx.animation->fade)};
			ImGui::ImageWithBg(_to_imgui(src_image.texture),
							   ImVec2{static_cast<float>(resized.w), static_cast<float>(resized.h)}, ImVec2{0.0f, 0.0f},
							   ImVec2{1.0f, 1.0f}, ImVec4(0.0f, 0.0f, 0.0f, 0.0f), tint_col);
		}
	}
}

auto Sorcery::UI::draw_cursor(const bool value) -> void {

	_ctx.controller->set_busy(value);
	draw_cursor();
}
auto Sorcery::UI::draw_help_icon() -> void {

	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto fade{static_cast<float>(_ctx.animation->fade)};
	const auto font_size{_ctx.ui->metrics->font_sz()};
	const auto icon_depth{UIStyle::icon_depth(scale)};
	const auto viewport{ImGui::GetMainViewport()};

	constexpr auto margin{2.0f};

	const auto size{ImVec2{font_size * scale, font_size * scale}};

	auto pos{ImVec2{margin * scale, viewport->Size.y - size.y - (margin * scale)}};

	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		set_Font(_ctx.ui->fonts->get_current_font(Enums::Layout::Font::TEXT).value(), font_size);

		draw_fg_image_with_idx(WINDOW_LAYER_TEXTS, CONTROLS_TEXTURE,
							   std::to_underlying(Enums::Controls::HelpGlyph::KEY_F1), pos, size,
							   ImVec4{1.0f, 1.0f, 1.0f, fade}, icon_depth);

		pos.x += size.x;
		pos.y += (size.y - ImGui::GetFontSize()) / 3.0f;

		draw_shadowed_text(pos, "Help", ImVec4{1.0f, 1.0f, 1.0f, fade}, scale);
	}
}
auto Sorcery::UI::draw_build_info() -> void {

	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto fade{static_cast<float>(_ctx.animation->fade)};
	const auto font_size{_ctx.ui->metrics->font_sz()};
	const auto viewport{ImGui::GetMainViewport()};

	constexpr auto margin{2.0f};

	const auto text{std::format("{}  {}", Build::LABEL, Build::DATE)};

	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		set_Font(_ctx.ui->fonts->get_current_font(Enums::Layout::Font::TEXT).value(), font_size);

		const auto text_size{ImGui::CalcTextSize(text.c_str())};

		const auto pos{ImVec2{viewport->Size.x - text_size.x - (margin * scale),
							  viewport->Size.y - text_size.y - (margin * scale)}};

		draw_shadowed_text(pos, text, ImVec4{1.0f, 0.843f, 0.0f, fade}, scale);
	}
}

auto Sorcery::UI::draw_shadowed_text(ImVec2 pos, const std::string_view text, const ImVec4 colour, const float scale)
	-> void {

	const auto fade{static_cast<float>(_ctx.animation->fade)};

	const auto shadow_colour{ImGui::ColorConvertFloat4ToU32(ImVec4{0.0f, 0.0f, 0.0f, fade})};
	const auto text_colour{ImGui::ColorConvertFloat4ToU32(colour)};

	auto *draw_list{ImGui::GetWindowDrawList()};

	draw_list->AddText(ImVec2{pos.x + scale, pos.y + scale}, shadow_colour, text.data(), text.data() + text.size());
	draw_list->AddText(pos, text_colour, text.data(), text.data() + text.size());
}
auto Sorcery::UI::draw_ui_status() -> void {

	if (!images->has_loaded(std::string{ICONS_TEXTURE}))
		return;

	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto fade{static_cast<float>(_ctx.animation->fade)};

	const auto viewport{ImGui::GetMainViewport()};

	const auto music_status{_ctx.get_config(Enums::Config::Options::MUSIC)};
	const auto sound_status{_ctx.get_config(Enums::Config::Options::SOUND)};
	const auto music_icon{music_status ? ICON_MUSIC_ON : ICON_MUSIC_OFF};
	const auto sound_icon{sound_status ? ICON_SOUND_ON : ICON_SOUND_OFF};

	struct StatusIcon {
			int icon;
			bool enabled;
	};

	const std::array icons{StatusIcon{music_icon, music_status}, StatusIcon{sound_icon, sound_status}};

	const auto enabled_tint{_ctx.controller->get_monochrome() ? ImVec4{1.0f, 1.0f, 1.0f, fade}
															  : ImVec4{0.5f, 0.5f, 1.0f, fade}};

	const auto disabled_tint{ImVec4{0.40f, 0.40f, 0.40f, fade}};

	const auto icon_depth{UIStyle::icon_depth(scale)};

	constexpr auto icon_size{16.0f};
	constexpr auto spacing{2.0f};
	constexpr auto margin{4.0f};

	const auto size{ImVec2{icon_size * scale, icon_size * scale}};

	const auto total_width{(size.x * static_cast<float>(icons.size())) +
						   ((static_cast<float>(icons.size()) - 1.0f) * spacing * scale)};

	auto pos{ImVec2{viewport->Size.x - total_width - (margin * scale), margin * scale}};

	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		for (const auto &[icon, enabled] : icons) {

			draw_fg_image_with_idx(WINDOW_LAYER_TEXTS, ICONS_TEXTURE, icon, pos, size,
								   enabled ? enabled_tint : disabled_tint, icon_depth);

			pos.x += size.x + (spacing * scale);
		}
	}
}

auto Sorcery::UI::draw_cursor() -> void {

	// Just check if we can draw
	if (!images->has_loaded(std::string{ICONS_TEXTURE})) {
		ImGui::SetMouseCursor(ImGuiMouseCursor_Arrow);
		return;
	} else
		ImGui::SetMouseCursor(ImGuiMouseCursor_None);

	// Get the current mouse position
	const auto pos{ImVec2{_io->MousePos.x, _io->MousePos.y}};
	if (ImGui::IsMousePosValid()) {

		// Grab and extract the image manually and add to the foreground
		// list (we don't use draw_fg_image_with_idx() since that draws to
		// one of the standard layers, whereas we want the cursor to be
		// always visible no matter what)

		// Work out what cursor to draw
		auto src_image{images->get(std::string{ICONS_TEXTURE})};
		const auto icon_sz{src_image.width / ICONS_TILE_ROW_COUNT};
		const auto texture_sz{ImVec2(src_image.width, src_image.height)};
		const auto scale{_ctx.display->get_display_metrics().scale};
		const auto dest_sz{ImVec2{32 * scale, 32 * scale}};
		const auto cursor_idx{_ctx.controller->get_busy() ? ICON_HOURGLASS : ICON_CURSOR};

		// Work out the source rect to copy (normalise to 0.0f - 1.0f)
		const auto from{ImVec4(icon_sz * (cursor_idx % ICONS_TILE_ROW_COUNT),
							   icon_sz * (cursor_idx / ICONS_TILE_ROW_COUNT), icon_sz, icon_sz)};
		const auto uv_0{ImVec2{from.x / texture_sz.x, from.y / texture_sz.y}};
		const auto uv_1{ImVec2{(from.x + icon_sz) / texture_sz.x, (from.y + icon_sz) / texture_sz.y}};

		// Handle the base cursor colour (complete with gentle "pulsing")
		const auto cursor_col{_get_cursor_colour(_ctx.controller->get_busy(), _ctx.animation->lerp)};

		// Get the offset/highlight for the Cursor
		const auto cursor_depth{UIStyle::cursor_depth(scale)};
		const auto offset_colour{cursor_depth.colour.value_or(
			ImVec4{cursor_col.x * cursor_depth.brightness, cursor_col.y * cursor_depth.brightness,
				   cursor_col.z * cursor_depth.brightness, cursor_col.w})};
		const ImVec4 offset_tint{offset_colour.x, offset_colour.y, offset_colour.z,
								 static_cast<float>(offset_colour.w * cursor_depth.alpha * _ctx.animation->fade)};

		auto *draw_list{ImGui::GetForegroundDrawList()};

		// Draw the offset cursor first
		const ImVec2 offset_min{pos.x + cursor_depth.offset.x, pos.y + cursor_depth.offset.y};
		const ImVec2 offset_max{offset_min.x + dest_sz.x, offset_min.y + dest_sz.y};

		draw_list->AddImage((intptr_t)src_image.texture, offset_min, offset_max, uv_0, uv_1,
							ImGui::ColorConvertFloat4ToU32(offset_tint));

		// Then the real cursor
		draw_list->AddImage((intptr_t)src_image.texture, pos, ImVec2{pos.x + dest_sz.x, pos.y + dest_sz.y}, uv_0, uv_1,
							ImGui::ColorConvertFloat4ToU32(cursor_col));
	}
}

// Draw a Frame
auto Sorcery::UI::draw_frame(Component *component) -> void {

	// Note the Frame class calls Gui::->draw_frame() below
	auto frame{std::make_shared<Frame>(_ctx, component)};
	_frames.emplace_back(std::move(frame));
}

// Draw a Menu
auto Sorcery::UI::draw_menu(Component *component) -> void {

	auto menu{std::make_shared<Menu>(_ctx, component, _ctx.game)};
	menu->regenerate();
	menu->draw();
	_menus.emplace_back(std::move(menu));
}

auto Sorcery::UI::draw_debug() -> void {

	if (!_ctx.controller->get_flag("debug_ui"))
		return;

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		set_Font(_io->FontDefault, metrics->font_sz());
		ImGui::SetCursorPos(ImVec2{8, 8});
		set_StyleColor(ImGuiCol_Text, ImVec4{1.0f, 0.0f, 0.0f, 1.0f});
		ImGui::TextUnformatted(_ctx.controller->get_flags().c_str());

		ImGui::SetCursorPos(ImVec2{8, 700});
		ImGui::TextUnformatted(_ctx.controller->get_characters().c_str());

		ImGui::SetCursorPos(ImVec2{1000, 8});
		auto font_list{fonts->get_all_fonts()};
		for (const auto &font : font_list) {
			ImGui::TextUnformatted(font.name.c_str());
			ImGui::SetCursorPosX(1000);
		}
	}
}

// Draw a Paragraph (Wrapped Multiline Text)
auto Sorcery::UI::draw_paragraph(Component *component) -> void {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		set_Font(fonts->get_current_font(component->font).value(), metrics->font_sz());
		const auto wrap{component->get_float("width") * metrics->font_sz()};
		auto p_min{metrics->grid_pos(component->x, component->y)};

		ImGui::SetCursorPos(p_min);
		with_TextWrapPos(p_min.x + wrap) {
			set_StyleColor(ImGuiCol_Text, component->colour);
			ImGui::TextUnformatted(_ctx.get_string(component->string_key).c_str());
		}
	}
}

auto Sorcery::UI::draw_text_with_layer(const std::string string, const ImColor colour, const ImVec2 pos,
									   const Enums::Layout::Font font) -> void {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr,
				ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoBackground) {

		set_Font(fonts->get_current_font(font).value(), metrics->font_sz());

		const auto x{std::invoke([&] {
			if (pos.x == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto width{ImGui::CalcTextSize(string.c_str())};
				return (viewport->Size.x - width.x) / 2;
			} else
				return static_cast<float>(pos.x);
		})};
		const auto y{std::invoke([&] {
			if (pos.y == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto height{ImGui::CalcTextSize(string.c_str())};
				return (viewport->Size.y - height.y) / 2;
			} else
				return static_cast<float>(pos.y);
		})};

		set_StyleColor(ImGuiCol_Text, ImVec4{colour});
		ImGui::SetCursorScreenPos(ImVec2{x, y});
		ImGui::TextUnformatted(string.c_str());
	}
}

auto Sorcery::UI::draw_text(const std::string string, const ImColor colour, const ImVec2 pos,
							const Enums::Layout::Font font) -> void {

	set_Font(fonts->get_current_font(font).value(), metrics->font_sz());

	const auto x{std::invoke([&] {
		if (pos.x == -1) {
			const auto viewport{ImGui::GetMainViewport()};
			const auto width{ImGui::CalcTextSize(string.c_str())};
			return (viewport->Size.x - width.x) / 2;
		} else
			return static_cast<float>(pos.x);
	})};
	const auto y{std::invoke([&] {
		if (pos.y == -1) {
			const auto viewport{ImGui::GetMainViewport()};
			const auto height{ImGui::CalcTextSize(string.c_str())};
			return (viewport->Size.y - height.y) / 2;
		} else
			return static_cast<float>(pos.y);
	})};

	set_StyleColor(ImGuiCol_Text, ImVec4{colour});
	ImGui::SetCursorPos(ImVec2{x, y});
	ImGui::TextUnformatted(string.c_str());
}

auto Sorcery::UI::draw_button_click(Component *component, bool &flag, const bool reverse) -> void {

	// Need to push font first before calculating size else it will
	// assume monospace font size!
	set_Font(fonts->get_current_font(component->font).value(), metrics->font_sz());
	const auto name{component->name};
	const auto col{get_hl_colour(_ctx.animation->lerp)};
	auto x{std::invoke([&] {
		if (component->x == -1) {
			const auto viewport{ImGui::GetMainViewport()};
			const auto width{ImGui::CalcTextSize(CSTR(_ctx.get_string(component->string_key)))};
			return (viewport->Size.x - width.x) / 2;
		} else
			return metrics->grid_pos(component->x, component->y).x;
	})};
	auto y{std::invoke([&] {
		if (component->y == -1) {
			const auto viewport{ImGui::GetMainViewport()};
			const auto height{ImGui::CalcTextSize(CSTR(_ctx.get_string(component->string_key)))};
			return (viewport->Size.y - height.y) / 2;
		} else
			return metrics->grid_pos(component->x, component->y).y;
	})};

	if (component->get("adjust_x"))
		x += component->get_float("adjust_x");
	if (component->get("adjust_y"))
		y += component->get_float("adjust_y");
	UIStyle::set_faded(_ctx);
	set_StyleColor(ImGuiCol_ButtonHovered, (ImVec4)col);
	ImGui::SetCursorPos(ImVec2{x, y});
	with_ID(name.c_str()) {
		if (ImGui::Button(CSTR(_ctx.get_string(component->string_key)))) {
			// Handle buttons being used to switch on AND off the flag
			flag = !reverse;
			_ctx.controller->actions->button(component->name, -1);
		}
	}
}

// Draw a Button
auto Sorcery::UI::draw_button(Component *component, std::optional<bool *> is_clicked) -> void {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration) {

		// Need to push font first before calculating size else it will
		// assume monospace font size!
		set_Font(fonts->get_current_font(component->font).value(), metrics->font_sz());
		const auto name{component->name};
		const auto col{get_hl_colour(_ctx.animation->lerp)};
		auto x{std::invoke([&] {
			if (component->x == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto width{ImGui::CalcTextSize(CSTR(_ctx.get_string(component->string_key)))};
				return (viewport->Size.x - width.x) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).x;
		})};
		auto y{std::invoke([&] {
			if (component->y == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto height{ImGui::CalcTextSize(CSTR(_ctx.get_string(component->string_key)))};
				return (viewport->Size.y - height.y) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).y;
		})};
		if (component->get("adjust_x"))
			x += component->get_float("adjust_x");
		if (component->get("adjust_y"))
			y += component->get_float("adjust_y");

		UIStyle::set_faded(_ctx);
		set_StyleColor(ImGuiCol_ButtonHovered, (ImVec4)col);
		set_StyleColor(ImGuiCol_ButtonActive, (ImVec4)col);
		ImGui::SetCursorPos(ImVec2{x, y});
		with_ID(name.c_str()) {
			if (ImGui::Button(CSTR(_ctx.get_string(component->string_key)))) {
				if (is_clicked)
					*is_clicked.value() = true;

				_ctx.controller->actions->button(component->name, -1);

				if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNone)) {
				}
			}
		}
	}
}

auto Sorcery::UI::draw_character_summary(Component *component, const Character *character) -> void {

	const auto left_col{component->x};
	const auto middle_col{component->x + 13};
	const auto right_col{component->x + 31};

	using enum Enums::Character::Ability;
	using enum Enums::Character::Attribute;
	auto pos{metrics->grid_pos(left_col, component->y)};
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:>8} {:>2}", "Strength", character->get_cur_attr(STRENGTH)).c_str());
	pos = metrics->grid_pos(left_col, component->y + 1);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:>8} {:>2}", "I.Q.", character->get_cur_attr(IQ)).c_str());
	pos = metrics->grid_pos(left_col, component->y + 2);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:>8} {:>2}", "Piety", character->get_cur_attr(PIETY)).c_str());
	pos = metrics->grid_pos(left_col, component->y + 3);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:>8} {:>2}", "Vitality", character->get_cur_attr(VITALITY)).c_str());
	pos = metrics->grid_pos(left_col, component->y + 4);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:>8} {:>2}", "Agility", character->get_cur_attr(AGILITY)).c_str());
	pos = metrics->grid_pos(left_col, component->y + 5);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:>8} {:>2}", "Luck", character->get_cur_attr(LUCK)).c_str());

	pos = metrics->grid_pos(left_col, component->y + 7);
	ImGui::SetCursorPos(pos);
	const auto &sp{character->magic().mage_current_spellpoints()};
	auto mage{
		std::format("{}/{}/{}/{}/{}/{}/{}", sp.at(1), sp.at(2), sp.at(3), sp.at(4), sp.at(5), sp.at(6), sp.at(7))};
	ImGui::TextUnformatted(std::format("Mage {}", mage).c_str());

	pos = metrics->grid_pos(middle_col, component->y);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:<6} {:>10}", "Gold", character->get_gold()).c_str());
	pos = metrics->grid_pos(middle_col, component->y + 1);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:<6} {:>10}", "E.P.", character->get_cur_xp()).c_str());
	pos = metrics->grid_pos(middle_col, component->y + 2);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:<6} {:>10}", "Next", character->get_next_xp()).c_str());
	pos = metrics->grid_pos(middle_col, component->y + 3);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:<6} {:>10}", "Marks", character->abilities().at(MARKS)).c_str());
	pos = metrics->grid_pos(middle_col, component->y + 4);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(
		std::format("{:<4} {}/{}", "H.P.", character->abilities().at(CURRENT_HP), character->abilities().at(MAX_HP))
			.c_str());
	pos = metrics->grid_pos(middle_col, component->y + 5);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("{:<6} {:>18}", "Status", character->get_status_string()).c_str());

	const auto &sp2{character->magic().priest_current_spellpoints()};
	auto priest{std::format("{}/{}/{}/{}/{}/{}/{}", sp2.at(1), sp2.at(2), sp2.at(3), sp2.at(4), sp2.at(5), sp2.at(6),
							sp2.at(7))};

	pos = metrics->grid_pos(component->x + 20, component->y + 7);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("Prst {}", priest).c_str());

	pos = metrics->grid_pos(right_col, component->y);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format("Swim{:>3}", character->abilities().at(SWIM)).c_str());

	pos = metrics->grid_pos(right_col, component->y + 1);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format(" Age{:>3}", character->abilities().at(AGE) / 52).c_str());

	pos = metrics->grid_pos(right_col, component->y + 2);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(std::format(" RIP{:>3}", character->abilities().at(DEATHS)).c_str());

	pos = metrics->grid_pos(right_col, component->y + 4);
	ImGui::SetCursorPos(pos);
	ImGui::TextUnformatted(
		std::format("A.C. {:>2}", character->get_cur_ac_str(_ctx.game->state->get_maporifc())).c_str());

	auto slot{1u};
	pos = metrics->grid_pos(left_col, component->y + 9);
	ImGui::SetCursorPos(pos);
	for (const auto &item : character->inventory.items()) {
		const std::string flag{std::invoke([&] {
			if (!item.get_known())
				return "?";
			else if (item.get_cursed() && item.get_equipped())
				return "-";
			else if (item.get_equipped())
				return "*";
			else if (!item.get_usable())
				return "#";
			else
				return " ";
		})};
		if (slot % 2 == 1)
			pos = metrics->grid_pos(left_col, component->y + 9 + slot / 2);
		else
			pos = metrics->grid_pos(component->x + 17, component->y + 9 + (slot - 1) / 2);
		ImGui::SetCursorPos(pos);
		auto line{std::format("{}){}{}", slot, flag, item.get_display_name())};
		ImGui::TextUnformatted(line.c_str());
		++slot;
	}
}

auto Sorcery::UI::draw_pay_info() -> void {

	// Work out healing cost
	const auto character{_ctx.game->characters.at(_ctx.controller->get_character(Enums::CharacterSlot::HELP))};
	const auto cost(character.get_cure_cost());
	const auto cost_text{
		std::format("{} {} {}", _ctx.get_string("PAY_COST_PREFIX"), cost, _ctx.get_string("PAY_COST_SUFFIX"))};
	auto cmp{components->get("pay:pay_cost")};
	draw_text(&cmp, cost_text);
}

auto Sorcery::UI::draw_current_character([[maybe_unused]] const int mode) -> void {

	auto character{_ctx.game->characters.at(_ctx.controller->get_character(Enums::CharacterSlot::INSPECT))};

	auto title{components->get("inspect:character_title")};
	draw_text(&title, character.summary_text_with_awards());

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoTitleBar) {
		auto prev{components->get("inspect:character_previous")};
		draw_button_click(&prev, _ctx.get_flag_ref("select_previous_character"));
		auto next{components->get("inspect:character_next")};
		draw_button_click(&next, _ctx.get_flag_ref("select_next_character"));

		auto cmp{components->get("inspect:character_data")};
		auto pos{metrics->grid_pos(cmp.x, cmp.y)};

		ImGuiTabBarFlags tb_flags{ImGuiTabBarFlags_None};
		ImGui::SetCursorPos(pos);
		with_Child("character_tab_bar_child", ImVec2(metrics->grid_sz() * cmp.w, metrics->grid_sz() * cmp.h)) {
			UIStyle::set_tab_black(_ctx);
			auto char_cmp{components->get("inspect:character_tab_data")};
			set_Font(fonts->get_current_font(cmp.font).value(), metrics->font_sz());
			with_TabBar("character_tab_bar", tb_flags) {
				with_TabItem("Info") {
					draw_character_summary(&char_cmp, &character);
				}
				with_TabItem("Stats") {
					draw_character_stats(&char_cmp, &character);
				}
				with_TabItem("Arcane") {
					draw_character_spells(&char_cmp, &character, Enums::Magic::SpellType::ARCANE);
				}
				with_TabItem("Divine") {
					draw_character_spells(&char_cmp, &character, Enums::Magic::SpellType::DIVINE);
				}
			}
		}
	}
}

auto Sorcery::UI::draw_stepper(Component *component, const std::string &name, int &value) -> void {

	bool disabled{false};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoTitleBar) {

		auto pos{metrics->grid_pos(component->x, component->y)};
		ImGui::SetCursorPos(pos);

		set_Font(fonts->get_current_font(component->font).value(), metrics->font_sz());

		const auto stepper_name{std::format("##{}", name)};
		const auto stepper_minus{std::format("##{}_minus", name)};
		const auto stepper_plus{std::format("##{}_plus", name)};

		const auto col{get_hl_colour(_ctx.animation->lerp)};
		UIStyle::set_faded(_ctx);
		set_StyleColor(ImGuiCol_ButtonHovered, (ImVec4)col);

		if (component->name == "current_stats") {
			using enum Enums::Character::Attribute;
			const auto mins{_ctx.controller->get_candidate_character()->create().get_start_attributes()};
			if (name == "stepper_attribute_1")
				disabled = !(value > mins.at(STRENGTH));
			else if (name == "stepper_attribute_2")
				disabled = !(value > mins.at(IQ));
			else if (name == "stepper_attribute_3")
				disabled = !(value > mins.at(PIETY));
			else if (name == "stepper_attribute_4")
				disabled = !(value > mins.at(VITALITY));
			else if (name == "stepper_attribute_5")
				disabled = !(value > mins.at(AGILITY));
			else if (name == "stepper_attribute_6")
				disabled = !(value > mins.at(LUCK));
		};

		with_ID(stepper_minus.c_str()) {

			if (disabled)
				ImGui::BeginDisabled();
			if (ImGui::Button("<")) {
				_ctx.controller->actions->stepper(stepper_plus, false, value);
			}
			if (disabled)
				ImGui::EndDisabled();
		}

		pos.x += metrics->grid_delta(1, 0).x;

		ImVec4 alpha_col{ImGui::ColorConvertU32ToFloat4(component->colour)};
		alpha_col.w = _ctx.animation->fade;

		set_StyleColor(ImGuiCol_Text, alpha_col);
		ImGui::SetCursorPos(pos);
		ImGui::TextUnformatted(std::format("{:>2}", value).c_str());

		disabled = false;
		if (component->name == "current_stats") {
			if ((value >= 18) || (_ctx.controller->get_candidate_character()->create().get_points_left() == 0))
				disabled = true;
		};

		pos.x += metrics->grid_delta(2, 0).x;
		ImGui::SetCursorPos(pos);
		with_ID(stepper_plus.c_str()) {
			if (disabled)
				ImGui::BeginDisabled();
			if (ImGui::Button(">")) {
				_ctx.controller->actions->stepper(stepper_minus, true, value);
			}
			if (disabled)
				ImGui::EndDisabled();
		}
	}
}

auto Sorcery::UI::draw_input(Component &component, std::string &input, const ImGuiInputTextFlags input_flags) -> bool {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoTitleBar) {

		const auto pos{metrics->grid_pos(component.x, component.y)};

		ImGui::SetCursorPos(pos);

		set_Font(fonts->get_current_font(component.font).value(), metrics->font_sz());

		const auto flags{input_flags | ImGuiInputTextFlags_AutoSelectAll | ImGuiInputTextFlags_EnterReturnsTrue};

		const auto input_name{std::format("##{}", component.name)};

		const auto button_name{std::format("##{}_ok", component.name)};

		ImGui::SetNextItemWidth(ImGui::GetFontSize() * component.w);

		auto submitted{ImGui::InputText(input_name.c_str(), &input, flags)};

		ImGui::SameLine();

		const auto col{get_hl_colour(_ctx.animation->lerp)};

		UIStyle::set_faded(_ctx);

		set_StyleColor(ImGuiCol_ButtonHovered, ImVec4{col});

		with_ID(button_name.c_str()) {

			if (ImGui::Button(">"))
				submitted = true;
		}

		return submitted;
	}

	return false;
}

auto Sorcery::UI::draw_text(Component *component, const std::string &string) -> void {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		// Need to push font first before calculating size else it will assume monospace font size!
		set_Font(fonts->get_current_font(component->font).value(), metrics->font_sz());

		const auto x{std::invoke([&] {
			if (component->x == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto width{ImGui::CalcTextSize(CSTR(string))};
				return (viewport->Size.x - width.x) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).x;
		})};
		const auto y{std::invoke([&] {
			if (component->y == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto height{ImGui::CalcTextSize(CSTR(string))};
				return (viewport->Size.y - height.y) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).y;
		})};

		// Adjust Alpha of Text
		ImVec4 alpha_col{ImGui::ColorConvertU32ToFloat4(component->colour)};
		alpha_col.w = _ctx.animation->fade;

		set_StyleColor(ImGuiCol_Text, alpha_col);
		ImGui::SetCursorPos(ImVec2{x, y});
		ImGui::TextUnformatted(string.c_str());
	}
}

auto Sorcery::UI::draw_party_wipe() -> void {

	const auto grave_cmp{components->get("graveyard:gravestone")};
	const auto text_cmp{components->get("graveyard:party_members")};

	constexpr auto max_cols{3};

	const auto grave_idx{GRAVESTONE_GFX_ID};
	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto grave_w{grave_cmp.get_float("tile_width") * scale};
	const auto grave_h{grave_cmp.get_float("tile_height") * scale};

	const auto gap{
		metrics->grid_delta(grave_cmp.get_float("spacing_x") * scale, grave_cmp.get_float("spacing_y") * scale)};

	std::vector<std::string> names;

	const auto party{_ctx.game->state->get_party_characters()};
	for (const auto character_id : party) {
		const auto character{_ctx.game->characters.find(character_id)};

		if (character == _ctx.game->characters.end())
			continue;

		names.emplace_back(character->second.get_name());
	}

	if (names.empty())
		return;

	const auto count{static_cast<int>(names.size())};
	const auto layout_cols{std::min(max_cols, count)};
	const auto rows{(count + max_cols - 1) / max_cols};

	const auto cell_w{grave_w + gap.x};
	const auto cell_h{grave_h + gap.y};

	const auto origin_x{metrics->grid_x(grave_cmp.x)};

	// The component's Y coordinate represents the vertical centre of the complete gravestone arrangement
	const auto centre_y{metrics->grid_y(grave_cmp.y)};
	const auto layout_w{(layout_cols * grave_w) + ((layout_cols - 1) * gap.x)};
	const auto layout_h{(rows * grave_h) + ((rows - 1) * gap.y)};

	const auto origin_y{centre_y - (layout_h * 0.5f)};

	for (auto row = 0; row < rows; ++row) {

		const auto first_index{row * max_cols};
		const auto row_count{std::min(max_cols, count - first_index)};

		// Centre each row independently
		const auto row_w{(row_count * grave_w) + ((row_count - 1) * gap.x)};
		const auto row_x{origin_x + ((layout_w - row_w) * 0.5f)};

		for (auto col = 0; col < row_count; ++col) {

			const auto index{first_index + col};

			const ImVec2 grave_pos{row_x + (static_cast<float>(col) * cell_w),
								   origin_y + (static_cast<float>(row) * cell_h)};

			draw_fg_image_with_idx(EVENTS_TEXTURE, grave_idx, grave_pos, ImVec2{grave_w, grave_h});

			const auto &name{names.at(index)};

			set_Font(fonts->get_current_font(text_cmp.font).value(), metrics->font_sz());

			const auto text_size{ImGui::CalcTextSize(name.c_str())};

			const ImVec2 text_pos{grave_pos.x + ((grave_w - text_size.x) * 0.5f),
								  grave_pos.y + grave_h - metrics->grid_delta(0, 1).y};

			draw_text_with_layer(name, text_cmp.colour, text_pos, text_cmp.font);
		}
	}
}

auto Sorcery::UI::draw_automap_legend(Component *component) -> void {

	struct MapLegendItem {
			Enums::DrawMap::Feature feature;
			std::string_view label;
	};

	using enum Enums::DrawMap::Feature;

	static constexpr std::array legend{
		MapLegendItem{FLOOR, "Floor"},
		MapLegendItem{NORTH_WALL, "Wall"},
		MapLegendItem{NORTH_DOOR, "Door"},
		MapLegendItem{NORTH_SECRET, "Secret"},
		MapLegendItem{MAP_DARKNESS, "Darkness"},
		MapLegendItem{MAP_STAIRS_UP, "Stairs Up"},
		MapLegendItem{MAP_STAIRS_DOWN, "Stairs Down"},
		MapLegendItem{MAP_ELEVATOR, "Elevator"},
		MapLegendItem{MAP_PIT, "Pit"},
		MapLegendItem{MAP_SPINNER, "Spinner"},
		MapLegendItem{MAP_CHUTE, "Chute"},
		MapLegendItem{MAP_TELEPORT_FROM, "Teleport From"},
		MapLegendItem{MAP_TELEPORT_TO, "Teleport To"},
		MapLegendItem{EXCLAMATION, "Message"},
	};

	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto icon_size{component->get_int("tile_size") * scale};
	const auto row_gap{component->get_int("row_gap") * scale};

	auto pos{metrics->grid_pos(component->x, component->y)};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration) {

		set_Font(fonts->get_current_font(component->font).value(), metrics->font_sz());

		auto cmp_level{components->get("automap:automap_level")};
		draw_text(&cmp_level, _ctx.game->state->level->name());

		for (const auto &item : legend) {
			draw_fg_image_with_idx(WINDOW_LAYER_MENUS, MAPS_TEXTURE, std::to_underlying(item.feature), pos,
								   ImVec2{static_cast<float>(icon_size), static_cast<float>(icon_size)});

			const auto delta{metrics->grid_delta(1.0f, 0.0f)};
			ImGui::SetCursorPos(ImVec2{pos.x + icon_size + delta.x, pos.y});

			ImGui::TextUnformatted(item.label.data());

			pos.y += icon_size + row_gap;
		}
	}

	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoTitleBar) {
		auto leave{components->get("automap:automap_return")};
		draw_button_click(&leave, _ctx.get_flag_ref("show_automap"), true);
	}
}

// Draw a Text (String)
auto Sorcery::UI::draw_text(Component *component) -> void {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		// Need to push font first before calculating size else it will assume monospace font size!
		set_Font(fonts->get_current_font(component->font).value(), metrics->font_sz());

		const auto x{std::invoke([&] {
			if (component->x == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto width{ImGui::CalcTextSize(CSTR(_ctx.get_string(component->string_key)))};
				return (viewport->Size.x - width.x) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).x;
		})};
		const auto y{std::invoke([&] {
			if (component->y == -1) {
				const auto viewport{ImGui::GetMainViewport()};
				const auto height{ImGui::CalcTextSize(CSTR(_ctx.get_string(component->string_key)))};
				return (viewport->Size.y - height.y) / 2;
			} else
				return metrics->grid_pos(component->x, component->y).y;
		})};

		// Adjust Alpha of Text
		ImVec4 alpha_col{ImGui::ColorConvertU32ToFloat4(component->colour)};
		alpha_col.w = _ctx.animation->fade;

		set_StyleColor(ImGuiCol_Text, alpha_col);
		ImGui::SetCursorPos(ImVec2{x, y});
		ImGui::TextUnformatted(_ctx.get_string(component->string_key).c_str());
	}
}

auto Sorcery::UI::draw_components(std::string_view screen, [[maybe_unused]] const int mode) -> void {

	_frames.clear();
	_menus.clear();

	// Draw every component specified in order
	for (auto cmps{(*components)(screen)}; auto c : cmps.value()) {
		using enum Enums::Layout::ComponentType;
		if (c.type == IMAGE_BG)
			draw_tiled_bg_atlas(&c);
		else if (c.type == FRAME)
			draw_frame(&c);
		else if (c.type == IMAGE_FG)
			draw_fg_image(&c);
		else if (c.type == TEXT)
			draw_text(&c);
		else if (c.type == BUTTON)
			draw_button(&c);
		else if (c.type == PARAGRAPH)
			draw_paragraph(&c);
		else if (c.type == MENU)
			draw_menu(&c);
	}
}

auto Sorcery::UI::draw_item_info() -> void {

	// Custom Rendering
	const auto idx{_ctx.get_selected("museum_selected")};
	if (idx >= 100)
		return;

	const auto item{_ctx.resources->items->get(idx + 1)};
	auto item_c{components->get("museum:item_graphic")};
	auto item_pos{metrics->grid_pos(item_c.x, item_c.y)};
	const auto scale{_ctx.display->get_display_metrics().scale};
	draw_fg_image_with_idx(ITEMS_TEXTURE, idx, item_pos,
						   ImVec2{item_c.get_float("tile_width") * scale, item_c.get_float("tile_width") * scale});

	auto cmp{components->get("museum:item_data")};
	auto pos{metrics->grid_pos(cmp.x, cmp.y)};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration) {

		const auto name{std::format("  {:>03}:{}/{}", idx + 1, item.get_known_name(), item.get_unknown_name())};

		ImGuiTabBarFlags tb_flags{ImGuiTabBarFlags_None};
		ImGui::SetCursorPos(pos);
		with_Child("museum_tab_bar_child", ImVec2(metrics->grid_sz() * cmp.w, metrics->grid_sz() * cmp.h)) {
			UIStyle::set_tab_black(_ctx);
			set_Font(fonts->get_current_font(cmp.font).value(), metrics->font_sz());
			with_TabBar("museum_tab_bar", tb_flags) {
				with_TabItem("Info") {
					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}

					UIStyle::set_text_dim(_ctx);

					std::string item_category{enum_name(item.get_category())};
					if (item_category == "SPECIAL_ITEM")
						item_category = "Quest Item";

					auto it_cat{CAPITALISE(item_category)};
					const std::string it_cursed{item.get_cursed() == true ? "Yes" : "No"};
					const auto cat{std::format(" Type:{}", it_cat)};
					const auto cost{std::format(" Cost:{}", item.get_value())};
					const auto curse{std::format("Curse:{}", it_cursed)};
					const auto allow{std::format("Allow:{}", item.get_equippable_display())};
					ImGui::TextUnformatted(cat.c_str());
					ImGui::TextUnformatted(allow.c_str());
					ImGui::TextUnformatted(cost.c_str());
					ImGui::TextUnformatted(curse.c_str());
				}
				with_TabItem("Stats") {
					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}

					UIStyle::set_text_dim(_ctx);

					const auto ac{std::format("   AC:{}", std::to_string(item.get_ac_mod()))};
					auto value{std::format("{:+d}", item.get_to_hit_mod())};
					auto hit{std::format("  Hit:{:}", value)};
					const auto damage{std::format("  Dam:{}", item.get_damage())};
					const auto atks{std::format(" Atks:{}", std::to_string(item.get_swings()))};

					ImGui::TextUnformatted(atks.c_str());
					ImGui::TextUnformatted(hit.c_str());
					ImGui::TextUnformatted(damage.c_str());
					ImGui::TextUnformatted(ac.c_str());
				}
				with_TabItem("Traits") {
					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}

					UIStyle::set_text_dim(_ctx);

					auto effects{item.get_effects()};
					if (effects.length() > 0) {
						std::vector<std::string> strings;
						const std::regex regex(R"([|]+)");
						std::sregex_token_iterator it{effects.begin(), effects.end(), regex, -1};
						std::vector<std::string> split{it, {}};
						split.erase(std::remove_if(split.begin(), split.end(),
												   [](std::string const &s) {
													   return s.size() == 0;
												   }),
									split.end());
						strings = split;

						for (const auto &each_string : strings)
							ImGui::TextUnformatted(each_string.c_str());
					}
				}
				with_TabItem("Powers") {
					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}
					UIStyle::set_text_dim(_ctx);

					const auto invokage{item.get_invokage()};
					const auto usage{item.get_usage()};

					if (usage.length() > 0)
						ImGui::TextUnformatted(usage.c_str());
					if (invokage.length() > 0)
						ImGui::TextUnformatted(invokage.c_str());
				}
			}
		}
	}
}

auto Sorcery::UI::load_message(const Enums::Map::Event event) -> std::vector<std::string> {

	switch (event) {
		using enum Enums::Map::Event;
	case AREA_OF_OUT_BOUNDS:
		return {
			"GAME_MESSAGE_AREA_OUT_OF_BOUNDS_1",
			"GAME_MESSAGE_AREA_OUT_OF_BOUNDS_2",
		};
		break;
	case MAN_TELEPORT_CASTLE:
		return {
			"GAME_MESSAGE_MAN_TELEPORT_CASTLE_1",  "GAME_MESSAGE_MAN_TELEPORT_CASTLE_2",
			"GAME_MESSAGE_MAN_TELEPORT_CASTLE_3",  "GAME_MESSAGE_MAN_TELEPORT_CASTLE_4",
			"GAME_MESSAGE_MAN_TELEPORT_CASTLE_45", "GAME_MESSAGE_MAN_TELEPORT_CASTLE_5",
			"GAME_MESSAGE_MAN_TELEPORT_CASTLE_6",
		};
		break;
	case OBTAIN_SILVER_KEY:
		return {
			"GAME_MESSAGE_SILVER_KEY_1", "GAME_MESSAGE_SILVER_KEY_2", "GAME_MESSAGE_SILVER_KEY_3",
			"GAME_MESSAGE_SILVER_KEY_4", "GAME_MESSAGE_SILVER_KEY_5", "GAME_MESSAGE_SILVER_KEY_6",
			"GAME_MESSAGE_SILVER_KEY_7", "GAME_MESSAGE_SILVER_KEY_8",
		};
		break;
	case OBTAIN_BRONZE_KEY:
		return {
			"GAME_MESSAGE_BRONZE_KEY_1", "GAME_MESSAGE_BRONZE_KEY_2", "GAME_MESSAGE_BRONZE_KEY_3",
			"GAME_MESSAGE_BRONZE_KEY_4", "GAME_MESSAGE_BRONZE_KEY_5", "GAME_MESSAGE_BRONZE_KEY_6",
		};
		break;
	case MURPHYS_GHOSTS:
		return {
			"GAME_MESSAGE_MURPHYS_GHOSTS_1", "GAME_MESSAGE_MURPHYS_GHOSTS_2", "GAME_MESSAGE_MURPHYS_GHOSTS_3",
			"GAME_MESSAGE_MURPHYS_GHOSTS_4", "GAME_MESSAGE_MURPHYS_GHOSTS_5",
		};
		break;
	case OBTAIN_BEAR_STATUE:
		return {
			"GAME_MESSAGE_BEAR_STATUE_1",
			"GAME_MESSAGE_BEAR_STATUE_2",
			"GAME_MESSAGE_BEAR_STATUE_3",
		};
		break;
	case OBTAIN_FROG_STATUE:
		return {
			"GAME_MESSAGE_FROG_STATUE_1",
			"GAME_MESSAGE_FROG_STATUE_2",
			"GAME_MESSAGE_FROG_STATUE_3",
			"GAME_MESSAGE_FROG_STATUE_4",
		};
		break;
	case OBTAIN_GOLD_KEY:
		return {
			"GAME_MESSAGE_GOLD_KEY_1", "GAME_MESSAGE_GOLD_KEY_2", "GAME_MESSAGE_GOLD_KEY_3",
			"GAME_MESSAGE_GOLD_KEY_4", "GAME_MESSAGE_GOLD_KEY_5", "GAME_MESSAGE_GOLD_KEY_6",
		};
		break;
	case NEED_SILVER_KEY:
		return {
			"GAME_MESSAGE_NEED_SILVER_KEY_1",
			"GAME_MESSAGE_NEED_SILVER_KEY_2",
			"GAME_MESSAGE_NEED_SILVER_KEY_3",
			"GAME_MESSAGE_NEED_SILVER_KEY_4",
		};
		break;
	case NEED_BRONZE_KEY:
		return {
			"GAME_MESSAGE_NEED_BRONZE_KEY_1",
			"GAME_MESSAGE_NEED_BRONZE_KEY_2",
			"GAME_MESSAGE_NEED_BRONZE_KEY_3",
		};
		break;
	case NEED_BEAR_STATUE:
		return {
			"GAME_MESSAGE_NEED_BEAR_STATUE_1",
			"GAME_MESSAGE_NEED_BEAR_STATUE_2",
		};
		break;
	case NEED_GOLD_KEY:
		return {
			"GAME_MESSAGE_NEED_GOLD_KEY_1",
			"GAME_MESSAGE_NEED_GOLD_KEY_2",
		};
		break;
	case NEED_FROG_STATUE:
		return {
			"GAME_MESSAGE_NEED_FROG_STATUE_1",
			"GAME_MESSAGE_NEED_FROG_STATUE_2",
		};
		break;
	case PLACARD_PIT_1:
		return {
			"GAME_MESSAGE_PLACARD_PIT_1_1",
			"GAME_MESSAGE_PLACARD_PIT_1_2",
		};
		break;
	case PLACARD_PIT_2:
		return {
			"GAME_MESSAGE_PLACARD_PIT_2_1",
			"GAME_MESSAGE_PLACARD_PIT_2_2",
		};
		break;
	case PLACARD_PIT_3:
		return {
			"GAME_MESSAGE_PLACARD_PIT_3_1",
			"GAME_MESSAGE_PLACARD_PIT_3_2",
		};
		break;
	case TURN_AROUND:
		return {
			"GAME_MESSAGE_TURN_AROUND_1",
			"GAME_MESSAGE_TURN_AROUND_2",
		};
		break;
	case TURN_LEFT:
		return {
			"GAME_MESSAGE_TURN_LEFT_1",
			"GAME_MESSAGE_TURN_LEFT_2",
		};
		break;
	case TURN_RIGHT:
		return {
			"GAME_MESSAGE_TURN_RIGHT_1",
			"GAME_MESSAGE_TURN_RIGHT_2",
		};
		break;
	case TESTING_GROUNDS:
		return {
			"GAME_MESSAGE_TESTING_GROUNDS_1",
			"GAME_MESSAGE_TESTING_GROUNDS_2",
			"GAME_MESSAGE_TESTING_GROUNDS_3",
			"GAME_MESSAGE_TESTING_GROUNDS_4",
		};
		break;
	case ALARM_BELLS:
		return {
			"GAME_MESSAGE_ALARM_BELLS_1",
			"GAME_MESSAGE_ALARM_BELLS_2",
			"GAME_MESSAGE_ALARM_BELLS_3",
			"GAME_MESSAGE_ALARM_BELLS_4",
		};
		break;
	case TREASURE_REPOSITORY:
		return {
			"GAME_MESSAGE_TREASURE_REPOSITORY_1",
			"GAME_MESSAGE_TREASURE_REPOSITORY_2",
		};
		break;
	case MONSTER_ALLOCATION_CENTRE:
		return {
			"GAME_MESSAGE_MONSTER_ALLOCATION_CENTRE_1",
			"GAME_MESSAGE_MONSTER_ALLOCATION_CENTRE_2",
		};
		break;
	case LARGE_DESK:
		return {
			"GAME_MESSAGE_LARGE_DESK_1", "GAME_MESSAGE_LARGE_DESK_2",	"GAME_MESSAGE_LARGE_DESK_3",
			"GAME_MESSAGE_LARGE_DESK_4", "GAME_MESSAGE_LARGE_DESK_4_5", "GAME_MESSAGE_LARGE_DESK_4_6",
			"GAME_MESSAGE_LARGE_DESK_5", "GAME_MESSAGE_LARGE_DESK_6",	"GAME_MESSAGE_LARGE_DESK_6_5",
			"GAME_MESSAGE_LARGE_DESK_7", "GAME_MESSAGE_LARGE_DESK_8",	"GAME_MESSAGE_LARGE_DESK_9",
		};
		break;
	case TREBOR_VOICE:
		return {
			"GAME_MESSAGE_TREBOR_VOICE_1_1",   "GAME_MESSAGE_TREBOR_VOICE_1_2",	 "GAME_MESSAGE_TREBOR_VOICE_1_3",
			"GAME_MESSAGE_TREBOR_VOICE_1_4",   "GAME_MESSAGE_TREBOR_VOICE_1_5",	 "GAME_MESSAGE_TREBOR_VOICE_2_1",
			"GAME_MESSAGE_TREBOR_VOICE_2_2",   "GAME_MESSAGE_TREBOR_VOICE_2_3",	 "GAME_MESSAGE_TREBOR_VOICE_2_4",
			"GAME_MESSAGE_TREBOR_VOICE_2_5",   "GAME_MESSAGE_TREBOR_VOICE_2_6",	 "GAME_MESSAGE_TREBOR_VOICE_2_7",
			"GAME_MESSAGE_TREBOR_VOICE_2_7_5", "GAME_MESSAGE_TREBOR_VOICE_2_8",	 "GAME_MESSAGE_TREBOR_VOICE_2_9",
			"GAME_MESSAGE_TREBOR_VOICE_2_10",  "GAME_MESSAGE_TREBOR_VOICE_2_11",
		};
		break;
	case SERVICE_ELEVATOR:
		return {
			"GAME_MESSAGE_SERVICE_ELEVATOR_1",
			"GAME_MESSAGE_SERVICE_ELEVATOR_2",
			"GAME_MESSAGE_SERVICE_ELEVATOR_3",
		};
		break;
	case WERDNA_BOAST:
		return {
			"GAME_MESSAGE_WERDNA_BOAST_1_1",  "GAME_MESSAGE_WERDNA_BOAST_1_2", "GAME_MESSAGE_WERDNA_BOAST_1_3",
			"GAME_MESSAGE_WERDNA_BOAST_1_35", "GAME_MESSAGE_WERDNA_BOAST_1_4", "GAME_MESSAGE_WERDNA_BOAST_1_5",
			"GAME_MESSAGE_WERDNA_BOAST_1_6",  "GAME_MESSAGE_WERDNA_BOAST_1_7", "GAME_MESSAGE_WERDNA_BOAST_1_8",
			"GAME_MESSAGE_WERDNA_BOAST_2_1",  "GAME_MESSAGE_WERDNA_BOAST_2_2", "GAME_MESSAGE_WERDNA_BOAST_2_3",
			"GAME_MESSAGE_WERDNA_BOAST_3_1",
		};
		break;
	case TURN_BACK:
		return {
			"GAME_MESSAGE_TURN_BACK_1",
			"GAME_MESSAGE_TURN_BACK_2",
			"GAME_MESSAGE_TURN_BACK_3",
		};
		break;
	case WERDNA_SIGN_IN:
		return {
			"GAME_MESSAGE_WERDNA_SIGN_1_1", "GAME_MESSAGE_WERDNA_SIGN_1_15", "GAME_MESSAGE_WERDNA_SIGN_1_2",
			"GAME_MESSAGE_WERDNA_SIGN_1_3", "GAME_MESSAGE_WERDNA_SIGN_1_4",	 "GAME_MESSAGE_WERDNA_SIGN_1_45",
			"GAME_MESSAGE_WERDNA_SIGN_1_5",
		};
		break;
	case WERDNA_SIGN_OUT:
		return {
			"GAME_MESSAGE_WERDNA_SIGN_2_1", "GAME_MESSAGE_WERDNA_SIGN_2_15", "GAME_MESSAGE_WERDNA_SIGN_2_2",
			"GAME_MESSAGE_WERDNA_SIGN_2_3", "GAME_MESSAGE_WERDNA_SIGN_2_4",	 "GAME_MESSAGE_WERDNA_SIGN_2_45",
			"GAME_MESSAGE_WERDNA_SIGN_2_5",
		};
		break;
	case THREE_HUMANOIDS:
		return {
			"GAME_MESSAGE_THREE_HUMANOIDS_1", "GAME_MESSAGE_THREE_HUMANOIDS_2", "GAME_MESSAGE_THREE_HUMANOIDS_3",
			"GAME_MESSAGE_THREE_HUMANOIDS_4", "GAME_MESSAGE_THREE_HUMANOIDS_5", "GAME_MESSAGE_THREE_HUMANOIDS_6",
			"GAME_MESSAGE_THREE_HUMANOIDS_7", "GAME_MESSAGE_THREE_HUMANOIDS_8",
		};
		break;
	case GETTING_WARM_1:
		return {"GAME_MESSAGE_GETTING_WARM_1_1"};
		break;
	case GETTING_WARM_2:
		return {"GAME_MESSAGE_GETTING_WARM_2_1"};
		break;
	case GETTING_WARM_3:
		return {"GAME_MESSAGE_GETTING_WARM_3_1"};
		break;
	case FIRE_DRAGONS_COMBAT:
		return {};
		break;
	case DEADLY_RING_COMBAT:
		return {};
		break;
	case WERDNA_COMBAT:
		return {};
		break;
	case NEED_BLUE_RIBBON:
		return {
			"GAME_MESSAGE_NEED_BLUE_RIBBON_1",
			"GAME_MESSAGE_NEED_BLUE_RIBBON_2",
			"GAME_MESSAGE_NEED_BLUE_RIBBON_3",
			"GAME_MESSAGE_NEED_BLUE_RIBBON_4",
		};
		break;
	default:
		return {};
	};
}

auto Sorcery::UI::draw_options() -> void {

	using enum Enums::Config::Options;
	using Option = Enums::Config::Options;

	struct OptionEntry {
			Option option;
			std::string_view label;
	};

	static constexpr std::array summary_opts{
		OptionEntry{RECOMMENDED_MODE, "OPT_RECOMMENDED_MODE"},
		OptionEntry{STRICT_MODE, "OPT_STRICT_MODE"},
		OptionEntry{CHEAT_MODE, "OPT_CHEAT_MODE"},
		OptionEntry{AUTO_SAVE, "OPT_AUTO_SAVE"},
		OptionEntry{DICE_ROLLS, "OPT_DICE_ROLLS"},
	};

	static constexpr std::array gameplay_opts{
		OptionEntry{MIXED_ALIGNMENT, "OPT_MIXED_ALIGNMENT"},
		OptionEntry{LEVEL_STAT_LOSS, "OPT_LEVEL_STAT_LOSS"},
		OptionEntry{LEVEL_REROLL_HP, "OPT_LEVEL_REROLL_HP"},
		OptionEntry{CLASS_CHANGE_RESET, "OPT_CLASS_CHANGE_RESET"},
		OptionEntry{CLASS_CHANGE_AGING, "OPT_CLASS_CHANGE_AGING"},
		OptionEntry{AMBUSH_HIDE, "OPT_AMBUSH_HIDE"},
		OptionEntry{SURPRISE_SPELLCASTING, "OPT_SURPRISE_SPELLCASTING"},
		OptionEntry{INN_HEALING, "OPT_INN_HEALING"},
		OptionEntry{REROLL_ONES, "OPT_REROLL_ONES"},
		OptionEntry{LOST_LEGATION, "OPT_LOST_LEGATION"},
		OptionEntry{CURABLE_DRAIN, "OPT_CURABLE_DRAINING"},
		OptionEntry{SHARED_INVENTORY, "OPT_SHARED_INVENTORY"},
		OptionEntry{PROTECT_TELEPORT, "OPT_PROTECT_TELEPORT"},
	};

	static constexpr std::array ui_opts{
		OptionEntry{CGA_GRAPHICS, "OPT_CGA_GRAPHICS"},
		OptionEntry{FULLSCREEN, "OPT_FULLSCREEN"},
		OptionEntry{MUSIC, "OPT_UI_MUSIC"},
		OptionEntry{SOUND, "OPT_UI_SOUND"},
	};

	const auto component{components->get("options:options_info")};

	const auto save_lbl{_ctx.get_string("DIALOG_SAVE")};
	const auto cancel_lbl{_ctx.get_string("DIALOG_CANCEL")};

	set_Font(fonts->get_current_font(component.font).value(), metrics->font_sz());

	const auto col{get_hl_colour(_ctx.animation->lerp)};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration) {

		const auto width{metrics->grid_sz() * component.get_float("grid_width")};

		const auto viewport{ImGui::GetMainViewport()};
		const auto x{(viewport->Size.x - width) / 2.0f};

		const ImVec2 pos{x, metrics->grid_y(component.y)};

		ImGui::SetCursorPos(pos);

		UIStyle::set_faded(_ctx);
		set_StyleColor(ImGuiCol_ButtonHovered, ImVec4{col});

		const auto tabs_width{component.w * metrics->grid_sz()};
		const auto tabs_height{component.h * metrics->grid_sz()};

		with_Child("options_tab_bar_child", ImVec2(tabs_width, tabs_height)) {

			UIStyle::set_tab_black(_ctx);

			set_StyleColor(ImGuiCol_Button, ImVec4{0.16f, 0.66f, 0.45f, static_cast<float>(_ctx.animation->fade)});
			set_StyleColor(ImGuiCol_ButtonHovered, ImVec4{0.0f, 1.0f, 0.57f, static_cast<float>(_ctx.animation->fade)});
			set_StyleColor(ImGuiCol_Text, ImVec4{1.0f, 1.0f, 1.0f, static_cast<float>(_ctx.animation->fade)});

			const auto draw_option_list = [&](const auto &options, const std::string_view tabname) {
				for (const auto &[option, label] : options) {

					const auto text{std::format(" {}", _ctx.get_string(label))};

					if (ImGui::Toggle(text.c_str(), &_ctx.get_config(option))) {

						_ctx.controller->actions->toggle(component.name, tabname, std::to_underlying(option));
					}
				}
			};

			with_TabBar("options_tab_bar", ImGuiTabBarFlags_None) {

				with_TabItem("Options") {

					draw_option_list(summary_opts, "Options");
				}

				with_TabItem("Gameplay") {

					draw_option_list(gameplay_opts, "Gameplay");
				}

				with_TabItem("UI") {

					draw_option_list(ui_opts, "UI");

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + metrics->grid_sz());
					const auto scale{_ctx.display->get_display_metrics().scale};
					ImGui::SetNextItemWidth(200.0f * scale);
					if (ImGui::SliderInt("Music Volume", &_ui_music_volume_setting, 0, 100, "%d%%",
										 ImGuiSliderFlags_AlwaysClamp)) {
						_ctx.audio->set_music_volume(static_cast<float>(_ui_music_volume_setting) / 100.0f);
					}

					ImGui::SetCursorPosY(ImGui::GetCursorPosY() + metrics->grid_sz());
					const auto item_height{ImGui::GetTextLineHeightWithSpacing()};
					constexpr auto max_visible_items{10};

					ImGui::SetNextWindowSize(ImVec2{0.0f, item_height * max_visible_items});

					with_Combo("##font_combobox", "Choose Font...") {

						const auto font_list{fonts->get_all_monospace_fonts()};
						auto font_idx{0u};

						for (const auto &font : font_list) {

							const auto is_selected{font.name == fonts->get_current_monospace_font_name()};
							set_Font(font.font, metrics->font_sz());
							const auto selectable_name{std::format("{}##{}", font.name, font_idx)};

							if (ImGui::Selectable(selectable_name.c_str(), is_selected)) {
								fonts->set_current_font(Enums::Layout::Font::MONOSPACE, font.name);
							}

							++font_idx;
						}
					}

					ImGui::NewLine();

					constexpr ImGuiColorEditFlags flags{ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoInputs |
														ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoOptions};

					ImGui::SetNextItemWidth(28.0f);
					ImGui::ColorEdit3("Frame Colour##1", reinterpret_cast<float *>(&ui_colour), flags);

					ImGui::SetNextItemWidth(28.0f);
					ImGui::ColorEdit3("Panel Colour##2", reinterpret_cast<float *>(&ui_bg_colour), flags);

					// ImGui::SetNextItemWidth(28.0f);
					// ImGui::ColorEdit3("Text Colour##1", reinterpret_cast<float *>(&ui_text_colour), flags);
				}
			}

			set_Font(fonts->get_current_font(component.font).value());

			const auto centre{tabs_width / 2.0f};
			const auto button_y{std::stoi(component.get("button_y").value())};

			const ImVec2 btn_size{ImGui::GetFontSize() * 7.0f, 0.0f};

			UIStyle::set_faded(_ctx);
			set_StyleColor(ImGuiCol_ButtonHovered, ImVec4{col});
			set_StyleColor(ImGuiCol_ButtonActive, ImVec4{col});

			ImGui::SetCursorPos(ImVec2(centre - (btn_size.x + metrics->grid_sz()), button_y * metrics->grid_sz()));

			if (ImGui::Button(save_lbl.c_str(), btn_size)) {

				_ctx.system->config->save();

				_ctx.controller->go_to(_ctx.get_flag("in_engine") ? Enums::Screen::ENGINE : Enums::Screen::MAINMENU);
			}

			ImGui::SetCursorPos(ImVec2(centre + metrics->grid_sz(), button_y * metrics->grid_sz()));

			if (ImGui::Button(cancel_lbl.c_str(), btn_size)) {

				_ctx.system->config->load();

				_ctx.controller->go_to(_ctx.get_flag("in_engine") ? Enums::Screen::ENGINE : Enums::Screen::MAINMENU);
			}
		}
	}
}

auto Sorcery::UI::draw_level_name() -> void {

	auto text_cmp{components->get("engine_base_ui:level_name")};
	auto frame_cmp{components->get("engine_base_ui:level_name_frame")};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration) {

		draw_frame(&frame_cmp);
		draw_text(&text_cmp, _ctx.game->state->level->name());
	}
}
auto Sorcery::UI::draw_buffbar() -> void {

	auto cmp{components->get("engine_base_ui:buffbar")};
	auto frame_cmp{components->get("engine_base_ui:buffbar_frame")};

	const auto x{metrics->grid_x(cmp.x)};
	auto y{metrics->grid_y(cmp.y)};

	const auto width{static_cast<float>(cmp.w * metrics->grid_sz())};
	const auto height{static_cast<float>(cmp.h * metrics->grid_sz())};
	const auto scale{_ctx.display->get_display_metrics().scale};

	// Get Icon Effects
	const auto icon_depth{UIStyle::icon_depth(scale)};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration) {

		draw_frame(&frame_cmp);

		ImGui::SetCursorPos(ImVec2{x, y});
		auto light_idx{_ctx.game->state->get_lit() ? ICON_BUFF_EXTRA_LIGHT : ICON_BUFF_LIGHT};
		auto tint{_ctx.controller->get_monochrome() ? ImVec4{1.0f, 1.0f, 1.0f, 1.0f} : UIStyle::icon_colour(light_idx)};

		draw_fg_image_with_idx(WINDOW_LAYER_TEXTS, ICONS_TEXTURE, light_idx, ImVec2{x, y}, ImVec2{width, height}, tint,
							   icon_depth);

		y += height;

		if (_ctx.game->state->get_latumapic()) {
			tint = _ctx.controller->get_monochrome() ? ImVec4{1.0f, 1.0f, 1.0f, 1.0f}
													 : UIStyle::icon_colour(ICON_BUFF_KNOWLEDGE);
			draw_fg_image_with_idx(WINDOW_LAYER_TEXTS, ICONS_TEXTURE, ICON_BUFF_KNOWLEDGE, ImVec2{x, y},
								   ImVec2{width, height}, tint, icon_depth);
		}

		y += height;
		if (_ctx.game->state->get_maporifc()) {
			tint = _ctx.controller->get_monochrome() ? ImVec4{1.0f, 1.0f, 1.0f, 1.0f}
													 : UIStyle::icon_colour(ICON_BUFF_SHIELD);
			draw_fg_image_with_idx(WINDOW_LAYER_TEXTS, ICONS_TEXTURE, ICON_BUFF_SHIELD, ImVec2{x, y},
								   ImVec2{width, height}, tint, icon_depth);
		}
	}
}

auto Sorcery::UI::draw_icons() -> void {

	auto cmp{components->get("engine_base_ui:icons")};
	auto frame_cmp{components->get("engine_base_ui:icons_frame")};

	constexpr std::array icons{
		ICON_CAMP, ICON_PARTY, ICON_MAP, ICON_LOOK, ICON_CAST, ICON_USE,
	};

	const auto x{metrics->grid_x(cmp.x)};
	const auto start_y{metrics->grid_y(cmp.y)};

	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto width{static_cast<float>(cmp.w * metrics->grid_sz())};
	const auto height{static_cast<float>(cmp.h * metrics->grid_sz())};

	const ImVec2 icon_size{width, height};

	const auto hovered_tint{ImVec4{get_hl_colour(_ctx.animation->lerp)}};

	// Passive frame
	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		draw_frame(&frame_cmp);
	}

	// Get Icon Effects
	const auto icon_depth{UIStyle::icon_depth(scale)};

	// Interactive icons
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoTitleBar) {

		auto y{start_y};

		for (const auto icon_idx : icons) {
			const ImVec2 icon_pos{x, y};

			ImGui::SetCursorPos(icon_pos);
			ImGui::PushID(icon_idx);

			const auto activated{ImGui::InvisibleButton("##icon", icon_size)};

			const auto colour{UIStyle::icon_colour(icon_idx)};

			const auto normal_tint{_ctx.controller->get_monochrome()
									   ? ImVec4{1.0f, 1.0f, 1.0f, static_cast<float>(_ctx.animation->fade)}
									   : ImVec4{colour.x, colour.y, colour.z, static_cast<float>(_ctx.animation->fade)}};

			const auto hovered{ImGui::IsItemHovered()};
			const auto tint{hovered ? hovered_tint : normal_tint};

			draw_fg_image_with_idx(WINDOW_LAYER_MENUS, ICONS_TEXTURE, icon_idx, icon_pos, icon_size, tint, icon_depth);

			if (activated)
				_ctx.controller->actions->icon(icon_idx);

			ImGui::PopID();

			y += height + (3.0f * scale);
		}
	}
}

auto Sorcery::UI::draw_save() -> void {

	auto cmp{components->get("engine_base_ui:save")};
	auto frame_cmp{components->get("engine_base_ui:save_frame")};

	const auto x{metrics->grid_x(cmp.x)};
	const auto y{metrics->grid_y(cmp.y)};

	const auto width{static_cast<float>(cmp.w * metrics->grid_sz())};
	const auto height{static_cast<float>(cmp.h * metrics->grid_sz())};

	const ImVec2 save_pos{x, y};
	const ImVec2 save_size{width, height};

	// Get Icon Effects
	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto icon_depth{UIStyle::icon_depth(scale)};
	const auto normal_tint{_ctx.controller->get_monochrome() ? ImVec4{1.0f, 1.0f, 1.0f, 1.0f}
															 : UIStyle::icon_colour(ICON_SAVE_AND_QUIT)};
	const auto hovered_tint{ImVec4{get_hl_colour(_ctx.animation->lerp)}};

	// Passive frame
	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		draw_frame(&frame_cmp);
	}

	// Interactive save icon
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoTitleBar) {

		ImGui::SetCursorPos(save_pos);

		const auto activated{ImGui::InvisibleButton("##save_and_quit", save_size)};

		const auto hovered{ImGui::IsItemHovered()};
		const auto tint{hovered ? hovered_tint : normal_tint};

		draw_fg_image_with_idx(WINDOW_LAYER_MENUS, ICONS_TEXTURE, ICON_SAVE_AND_QUIT, save_pos, save_size, tint,
							   icon_depth);

		if (activated)
			_ctx.game->save_game();
	}
}
auto Sorcery::UI::draw_compass() -> void {

	auto cmp{components->get("engine_base_ui:compass")};
	auto frame_cmp{components->get("engine_base_ui:compass_frame")};

	const auto x{metrics->grid_x(cmp.x)};
	const auto y{metrics->grid_y(cmp.y)};

	const auto width{static_cast<float>(cmp.w * metrics->grid_sz())};
	const auto height{static_cast<float>(cmp.h * metrics->grid_sz())};
	const auto scale{_ctx.display->get_display_metrics().scale};

	// Get Icon Effects
	const auto icon_depth{UIStyle::icon_depth(scale)};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration) {

		draw_frame(&frame_cmp);

		ImGui::SetCursorPos(ImVec2{x, y});

		with_Child("compass_child", ImVec2{width, height}) {

			auto icon_idx{ICON_COMPASS_NORTH};

			switch (_ctx.game->state->get_player_facing()) {

				using enum Enums::Map::Direction;

			case NORTH:
				icon_idx = ICON_COMPASS_NORTH;
				break;

			case SOUTH:
				icon_idx = ICON_COMPASS_SOUTH;
				break;

			case EAST:
				icon_idx = ICON_COMPASS_EAST;
				break;

			case WEST:
				icon_idx = ICON_COMPASS_WEST;
				break;

			default:
				icon_idx = ICON_COMPASS_NORTH;
				break;
			}

			const auto tint{_ctx.controller->get_monochrome() ? ImVec4{1.0f, 1.0f, 1.0f, 1.0f}
															  : UIStyle::icon_colour(icon_idx)};

			draw_fg_image_with_idx(WINDOW_LAYER_TEXTS, ICONS_TEXTURE, icon_idx, ImVec2{x, y}, ImVec2{width, height},
								   tint, icon_depth);
		}
	}
}

auto Sorcery::UI::draw_party_panel() -> void {

	auto cmp{components->get("global:party_panel")};
	auto frame_cmp{components->get("engine_base_ui:party_frame")};

	const auto width{static_cast<float>(cmp.w * metrics->grid_sz())};
	const auto height{static_cast<float>(cmp.h * metrics->grid_sz())};

	const auto x{cmp.x == -1 ? (ImGui::GetMainViewport()->Size.x - width) / 2.0f : metrics->grid_x(cmp.x)};

	const auto y{metrics->grid_y(cmp.y)};
	const ImVec2 panel_pos{x, y};
	const ImVec2 panel_size{width, height};

	// The frame itself is passive
	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		draw_frame(&frame_cmp);
	}

	// Interactive panel content must be on the menu/input layer
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoTitleBar) {

		ImGui::SetCursorPos(panel_pos);

		with_Child("party_panel_child", panel_size, ImGuiChildFlags_None,
				   ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse) {

			const auto font{fonts->get_current_font(cmp.font).value()};

			set_Font(font, metrics->font_sz());

			UIStyle::set_text_bright(_ctx);

			ImGui::TextUnformatted(_ctx.get_string("PARTY_PANEL_LEGEND").c_str());

			if (!_ctx.game->state->party_has_members())
				return;

			const auto row_height{static_cast<float>(metrics->grid_sz())};
			const auto highlight_colour{ImVec4{get_hl_colour(_ctx.animation->lerp)}};

			set_StyleColor(ImGuiCol_HeaderHovered, highlight_colour);

			set_StyleColor(ImGuiCol_HeaderActive, highlight_colour);

			auto position{1u};

			for (const auto party{_ctx.game->state->get_party_characters()}; const auto character_id : party) {

				auto &character{_ctx.game->characters.at(character_id)};

				const auto summary{character.get_party_panel_text(position, _ctx.game->state->get_maporifc())};

				const auto text_colour{_get_status_color(&character)};

				// Preserve the original fixed row positions
				ImGui::SetCursorPosY(static_cast<float>(position) * row_height);

				const auto row_screen_pos{ImGui::GetCursorScreenPos()};

				ImGui::PushID(character_id);

				const auto activated{ImGui::Selectable("##party_member", false, ImGuiSelectableFlags_SpanAvailWidth,
													   ImVec2{0.0f, row_height})};

				ImGui::PopID();

				// Draw after the Selectable so the text appears above its hover background
				const auto text_size{ImGui::CalcTextSize(summary.c_str())};

				const ImVec2 text_pos{row_screen_pos.x, row_screen_pos.y + ((row_height - text_size.y) / 2.0f)};

				ImGui::GetWindowDrawList()->AddText(font, metrics->font_sz(), text_pos,
													ImGui::ColorConvertFloat4ToU32(ImVec4{text_colour}),
													summary.c_str());

				if (activated)
					_ctx.controller->actions->inspect(character_id);

				++position;
			}
		}
	}
}

auto Sorcery::UI::_get_status_color(Character *character) const -> ImVec4 {

	if (character->get_current_hp() <= 0)
		return ImVec4{1.0f, 0.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};

	switch (character->get_status()) {
		using enum Enums::Character::Status;
	case OK:
		if (character->get_poisoned_rate() > 0)
			return ImVec4{0.0f, 1.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		else if (character->get_max_hp() / character->get_current_hp() > 10)
			return ImVec4{1.0f, 0.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		else if (character->get_max_hp() / character->get_current_hp() > 5)
			return ImVec4{1.0f, 1.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		else
			return ImVec4{1.0f, 1.0f, 1.0f, static_cast<float>(_ctx.animation->fade)};
		break;
	case AFRAID:
		[[fallthrough]];
	case SILENCED:
		[[fallthrough]];
	case ASLEEP:
		if (character->get_max_hp() / character->get_current_hp() > 10)
			return ImVec4{1.0f, 0.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		else if (character->get_max_hp() / character->get_current_hp() > 5)
			return ImVec4{1.0f, 1.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		else
			return ImVec4{1.0f, 1.0f, 1.0f, static_cast<float>(_ctx.animation->fade)};
		break;
	case ASHES:
		return ImVec4{1.0f, 0.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		break;
	case DEAD:
		return ImVec4{1.0f, 0.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		break;
	case HELD:
		return ImVec4{0.5f, 0.0f, 0.5f, static_cast<float>(_ctx.animation->fade)};
		break;
	case LOST:
		return ImVec4{1.0f, 0.0f, 0.0f, static_cast<float>(_ctx.animation->fade)};
		break;
	case STONED:
		return ImVec4{0.5f, 0.5f, 0.5f, static_cast<float>(_ctx.animation->fade)};
		break;
	default:
		return ImVec4{1.0f, 1.0f, 1.0f, static_cast<float>(_ctx.animation->fade)};
		break;
	}
}

auto Sorcery::UI::draw_spell_info() -> void {

	const auto idx{_ctx.get_selected("spellbook_selected")};

	if (idx == 50)
		return;

	const auto spell_id{enum_cast<Enums::Magic::SpellID>(idx).value()};
	auto cmp{components->get("spellbook:spell_data")};
	const auto pos{metrics->grid_pos(cmp.x, cmp.y)};
	const auto *viewport{ImGui::GetMainViewport()};

	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_TEXTS, nullptr, ImGuiWindowFlags_NoDecoration) {

		ImGui::SetCursorPos(pos);
		with_Child("spell_child", ImVec2(metrics->grid_sz() * cmp.w, metrics->grid_sz() * cmp.h)) {
			draw_spell_info_contents(spell_id, cmp.font);
		}
	}
}
auto Sorcery::UI::draw_monster_info() -> void {
	// Custom Rendering

	const auto idx{_ctx.get_selected("bestiary_selected")};
	const auto mon{_ctx.resources->monsters->get(idx)};
	const auto k_gfx{mon.get_known_gfx()};
	const auto u_gfx{mon.get_unknown_gfx()};
	auto k_mg_c{components->get("bestiary:known_monster_graphic")};
	auto u_mg_c{components->get("bestiary:unknown_monster_graphic")};
	auto k_mg_pos{metrics->grid_pos(k_mg_c.x, k_mg_c.y)};
	auto u_mg_pos{metrics->grid_pos(u_mg_c.x, u_mg_c.y)};
	const auto scale{_ctx.display->get_display_metrics().scale};
	draw_fg_image_with_idx(KNOWN_CREATURES_TEXTURE, k_gfx, k_mg_pos,
						   ImVec2{k_mg_c.get_float("tile_width") * scale, k_mg_c.get_float("tile_width") * scale});
	draw_fg_image_with_idx(UNKNOWN_CREATURES_TEXTURE, u_gfx, u_mg_pos,
						   ImVec2{u_mg_c.get_float("tile_width") * scale, u_mg_c.get_float("tile_width") * scale});

	auto cmp{components->get("bestiary:monster_data")};
	auto pos{metrics->grid_pos(cmp.x, cmp.y)};

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_MENUS, nullptr, ImGuiWindowFlags_NoDecoration) {
		const auto name{std::format("  {:>03}:{}/{}", idx, mon.get_known_name(), mon.get_unknown_name())};
		ImGui::SetCursorPos(pos);
		with_Child("bestiary_tab_bar_child", ImVec2(metrics->grid_sz() * cmp.w, metrics->grid_sz() * cmp.h)) {
			UIStyle::set_tab_black(_ctx);
			set_Font(fonts->get_current_font(cmp.font).value(), metrics->font_sz());
			ImGuiTabBarFlags tb_flags{ImGuiTabBarFlags_None};
			with_TabBar("bestiary_tab_bar", tb_flags) {
				with_TabItem("Info") {
					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}

					UIStyle::set_text_dim(_ctx);

					const std::string mon_type{enum_name(mon.get_category())};
					auto mon_t{CAPITALISE(mon_type)};
					const std::string mon_class{
						mon.get_class() != Enums::Monsters::Class::NO_CLASS ? enum_name(mon.get_class()) : ""};
					auto mon_c{CAPITALISE(mon_class)};
					std::string type;
					if (mon_c.length() > 0)
						type = std::format(" Type:{} ({})", mon_t, mon_c);
					else
						type = std::format(" Type:{}", mon_t);
					const auto level{std::format("Level:{}", mon.get_level())};
					const auto xp{std::format("   XP:{}", mon.get_xp())};
					const auto group{std::format("Group:{}", mon.get_group_size().str())};
					ImGui::TextUnformatted(type.c_str());
					ImGui::TextUnformatted(level.c_str());
					ImGui::TextUnformatted(xp.c_str());
					ImGui::TextUnformatted(group.c_str());
				}
				with_TabItem("Stats") {

					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}

					UIStyle::set_text_dim(_ctx);

					const auto atks{std::format(" Atks:{}", mon.get_attacks_str())};
					const auto ac{std::format("   Ac:{}", mon.get_armour_class())};
					const auto sr{std::format("   SR:{}%", mon.get_spell_resistance())};
					const auto hd{std::format("   HD:{}", mon.get_hit_dice().str())};

					ImGui::TextUnformatted(atks.c_str());
					ImGui::TextUnformatted(ac.c_str());
					ImGui::TextUnformatted(hd.c_str());
					ImGui::TextUnformatted(sr.c_str());
				}
				with_TabItem("Traits") {
					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}

					UIStyle::set_text_dim(_ctx);

					auto traits{mon.get_traits()};
					if (traits.length() > 0) {
						// TRIM(traits);

						std::vector<std::string> strings;
						const std::regex regex(R"([|]+)");
						std::sregex_token_iterator it{traits.begin(), traits.end(), regex, -1};
						std::vector<std::string> split{it, {}};
						split.erase(std::remove_if(split.begin(), split.end(),
												   [](std::string const &s) {
													   return s.size() == 0;
												   }),
									split.end());
						strings = split;

						for (const auto &each_string : strings)
							ImGui::TextUnformatted(each_string.c_str());
					}
				}
				with_TabItem("Weaknesses") {

					{
						UIStyle::set_text_bright(_ctx);
						ImGui::TextUnformatted(name.c_str());
					}

					UIStyle::set_text_dim(_ctx);

					auto weaknesses{mon.get_weaknesses()};
					ImGui::TextUnformatted(weaknesses.c_str());
				}
			}
		}
	}
}

auto Sorcery::UI::draw_current_level_map() -> void {

	const auto level{_ctx.game->state->level.get()};

	if (!level)
		return;

	const auto component{components->get("automap:map_graphic")};

	const auto geometry{draw_level_map(*level, component, MapView{.visibility = MapVisibility::EXPLORED})};

	draw_map_player(geometry);
}

auto Sorcery::UI::draw_level_no_player() -> void {

	// Menu selection B1F..B10F is 0..9
	if (_ctx.get_selected("atlas_selected") == 10)
		return;

	const auto depth{-1 - _ctx.get_selected("atlas_selected")};

	const auto level{_ctx.resources->levels->get(depth).value()};

	const auto component{components->get("atlas:map_graphic")};

	draw_level_map(level, component, MapView{.visibility = MapVisibility::ALL});
}

auto Sorcery::UI::draw_loading_progress() -> void {

	auto pb_c{components->get("splash:progress_bar")};

	const auto width{pb_c.w * metrics->grid_sz()};
	const float progress{static_cast<float>(images->progress - 1) / static_cast<float>(images->capacity)};
	const auto viewport{ImGui::GetMainViewport()};
	const auto x{std::invoke([&] {
		if (pb_c.x == -1) {

			return (viewport->Size.x - width) / 2;
		} else
			return metrics->grid_x(pb_c.x);
	})};
	const auto y{metrics->grid_y(pb_c.y)};

	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(WINDOW_LAYER_IMAGES, nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoTitleBar) {
		set_Font(fonts->get_default_font(), metrics->font_sz());
		set_StyleColor(ImGuiCol_PlotHistogram, ImGui::GetColorU32(ImGuiCol_ButtonHovered));
		ImGui::SetCursorPos(ImVec2{x, y});

		ImGui::ProgressBar(progress, ImVec2(width, 4), "");
	}
}

auto Sorcery::UI::draw_minimap() -> void {

	const auto level{_ctx.game->state->level.get()};

	if (!level)
		return;

	const auto player_pos{_ctx.game->state->get_player_pos()};

	const auto component{components->get("engine_base_ui:minimap")};

	auto frame_cmp{components->get("engine_base_ui:minimap_frame")};

	draw_frame(&frame_cmp);

	const auto geometry{draw_level_map(
		*level, component, MapView{.centre = player_pos, .radius = 1, .visibility = MapVisibility::EXPLORED})};

	draw_map_player(geometry);
}

auto Sorcery::UI::draw_bg_video() -> void {

	// if (_ctx.controller->get_monochrome())
	//	return;

	auto elapsed_sec{(SDL_GetTicks() - ticks) / 1000.0};
	vfx_player->update(elapsed_sec);
	vfx_player->render(WINDOW_LAYER_BG);
}

auto Sorcery::UI::draw_attract_mode() -> void {

	// Get the Attract Data
	const auto attract{components->get("main_menu:attract_mode")};
	_attract_data = _ctx.animation->get_attract_data();

	// Work out the size and this where to draw it- (as its centred)!
	const auto scale{_ctx.display->get_display_metrics().scale};
	auto am_size{_attract_data.size() * std::stoi(attract.get("tile_width").value()) * scale};
	am_size += (_attract_data.size() - 1) * std::stoi(attract.get("tile_spacing").value()) * scale;
	const auto viewport{ImGui::GetMainViewport()};
	auto tile_pos{ImVec2{(viewport->Size.x - am_size) / 2, metrics->grid_y(attract.y)}};

	// And draw each tile (this will draw to the correct layer)
	for (auto idx : _attract_data) {

		draw_fg_image_with_idx(
			KNOWN_CREATURES_TEXTURE, idx, tile_pos,
			ImVec2{attract.get_float("tile_width") * scale, attract.get_float("tile_width") * scale});
		tile_pos.x += (attract.get_float("tile_width") * scale + attract.get_float("tile_spacing") * scale);
	}
}

// Draw a Frame (a Rect) to the current window
auto Sorcery::UI::draw_frame(const ImVec2 p_min, const ImVec2 p_max, const ImVec4 colour, const int rounding) -> void {

	draw_frame_background(p_min, p_max, ImVec4{0.0f, 0.0f, 0.0f, 1.0f}, rounding);
	draw_frame_border(p_min, p_max, colour, rounding);
}

// Draw a Frame (a Rect) to the current window
auto Sorcery::UI::draw_frame(const ImVec2 p_min, const ImVec2 p_max, const ImVec4 colour, const ImVec4 bg_colour,
							 const int rounding) -> void {

	draw_frame_background(p_min, p_max, bg_colour, rounding);
	draw_frame_border(p_min, p_max, colour, rounding);
}

auto Sorcery::UI::draw_frame_border(const ImVec2 p_min, const ImVec2 p_max, const ImVec4 colour, const int rounding)
	-> void {

	const auto adj{rounding / 2.0f};
	const ImVec2 fr_min{p_min.x + adj, p_min.y + adj};
	const ImVec2 fr_max{p_max.x - adj, p_max.y - adj};
	const ImU32 col{ImColor{colour}};

	ImGui::GetWindowDrawList()->AddRect(fr_min, fr_max, col, static_cast<float>(rounding), ImDrawFlags_None,
										static_cast<float>(rounding));
}

auto Sorcery::UI::draw_frame_background(const ImVec2 p_min, const ImVec2 p_max, const ImVec4 colour, const int rounding)
	-> void {

	const ImU32 bg{_ctx.controller->get_monochrome()
					   ? ImColor{0.0f, 0.0f, 0.0f, 1.0f}
					   : ImColor{colour.x, colour.y, colour.z, static_cast<float>(colour.w * _ctx.animation->fade)}};

	// std::println("window=({}, {}) p_min=({}, {}) p_max=({}, {})", ImGui::GetWindowPos().x, ImGui::GetWindowPos().y,
	//			 p_min.x, p_min.y, p_max.x, p_max.y);

	ImGui::GetWindowDrawList()->AddRectFilled(p_min, p_max, bg, static_cast<float>(rounding * 2));
}

auto Sorcery::UI::_handle_menu_reordering(const std::string_view name, std::vector<std::string> &items,
										  std::vector<int> &data, const std::size_t index, const int data_item)
	-> void {

	if (name != "reorder_menu" || data_item == -1)
		return;

	const auto source_index{static_cast<int>(index)};

	with_DragDropSource(ImGuiDragDropFlags_None) {
		ImGui::SetDragDropPayload("REORDER_CELL", &source_index, sizeof(source_index));
	}

	with_DragDropTarget {
		const auto payload{ImGui::AcceptDragDropPayload("REORDER_CELL")};

		if (payload == nullptr)
			return;

		const auto payload_index{*static_cast<const int *>(payload->Data)};

		const auto from{static_cast<std::size_t>(payload_index)};

		if (from >= items.size() || from >= data.size() || index >= data.size())
			return;

		std::swap(items[index], items[from]);
		std::swap(data[index], data[from]);

		_ctx.controller->clear_candidate_party();

		for (const auto character_id : data)
			_ctx.controller->add_to_candidate_party(character_id);

		_ctx.controller->set_flag("party_order_changed");
	}
}

auto Sorcery::UI::_activate_menu_item(const std::string_view name, const int selection, const int data_item,
									  const std::vector<std::string> &items) -> void {

	if (_ctx.controller->menus->handle_actions(name, selection, data_item))
		return;

	if (_ctx.controller->menus->handle_dynamic(name, items, data_item, selection))
		return;

	_ctx.controller->menus->handle_standard(name, items, data_item, selection);
}

auto Sorcery::UI::draw_menu(const std::string name, const ImColor sel_color, const ImVec2 pos, const ImVec2 sz,
							const Enums::Layout::Font font, std::vector<std::string> &items, std::vector<int> &data,
							const bool reorder, const bool across, [[maybe_unused]] const bool numeric_shortcuts)
	-> void {

	// Work out size and positon of the menu, and the display name (which is used for the ImGui ID)
	const std::string display_name{"##" + name};

	// Note that pos is in grid units, whereas sz is in pixels
	const auto x{pos.x == -1.0f ? (ImGui::GetMainViewport()->Size.x - sz.x) / 2.0f : metrics->grid_x(pos.x)};

	const auto y{pos.y == -1.0f ? (ImGui::GetMainViewport()->Size.y - sz.y) / 2.0f : metrics->grid_y(pos.y)};

	// Set the Style for the Menu (this is a bit of a hack, but it works)
	set_StyleColor(ImGuiCol_FrameBg, ImVec4{0.0f, 0.0f, 0.0f, static_cast<float>(1.0f - _ctx.animation->fade)});
	set_StyleColor(ImGuiCol_HeaderActive, ImVec4{sel_color});
	set_StyleColor(ImGuiCol_HeaderHovered, ImVec4{sel_color});
	UIStyle::set_faded_with_disabled(_ctx);
	set_Font(fonts->get_current_font(font).value(), metrics->font_sz());

	const ImVec2 menu_pos{x, y};
	ImGui::SetCursorPos(menu_pos);

	// Look for a Key Selection (if numeric_shortcuts is true, then we will consume a key from the controller) (TODO:
	// remove this?)
	const auto key_selection{numeric_shortcuts ? _ctx.controller->input->consume_menu_key(items.size()) : std::nullopt};

	// Draw the Menu (as a ListBox)
	with_ListBox(display_name.c_str(), sz) {

		const auto item_width{std::invoke([&] {
			if (!across || items.empty())
				return 0.0f;

			const auto available{ImGui::GetContentRegionAvail().x};
			const auto spacing{ImGui::GetStyle().ItemSpacing.x};
			const auto gaps{spacing * static_cast<float>(items.size() - 1)};

			return (available - gaps) / static_cast<float>(items.size());
		})};

		for (std::size_t i{0}; i < items.size(); ++i) {

			// DEBUG_LOGF("menu={} available={} item_width={} items={}", name,
			//		   ImGui::GetContentRegionAvail().x, item_width,
			//		   items.size());

			// DEBUG_LOGF("{} text width={}", items[i],
			//		   ImGui::CalcTextSize(items[i].c_str()).x);

			const auto display_item{std::invoke([&] {
				if (!across)
					return items[i];

				const std::string_view item{items[i]};

				const auto first{item.find_first_not_of(' ')};

				if (first == std::string_view::npos)
					return std::format("##{}_{}", name, i);

				const auto last{item.find_last_not_of(' ')};

				return std::format("{}##{}_{}", item.substr(first, last - first + 1), name, i);
			})};

			const auto index{static_cast<int>(i)};

			const auto is_selected{selected[name] == index};

			const auto flags{is_selected ? ImGuiSelectableFlags_Highlight : ImGuiSelectableFlags_None};

			const auto data_item{i < data.size() ? data[i] : -1};

			const auto disabled{_ctx.controller->menus->item_disabled(name, index, data_item)};

			if (disabled)
				ImGui::BeginDisabled();

			if (across)
				ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2{0.5f, 0.5f});

			const auto clicked{ImGui::Selectable(display_item.c_str(), is_selected, flags, ImVec2{item_width, 0.0f})};

			if (across)
				ImGui::PopStyleVar();

			const auto keyed{key_selection && *key_selection == i};

			const auto activated{clicked || keyed};

			if (activated && !disabled) {

				if (reorder) {

					_ctx.controller->menus->handle_standard(name, items, data_item, index);

				} else {

					_activate_menu_item(name, index, data_item, items);
				}
			}

			if (update_menu_navigation(is_selected, disabled)) {

				selected[name] = index;
				highlighted[name] = index;
			}

			if (reorder && !disabled)
				_handle_menu_reordering(name, items, data, i, data_item);

			if (disabled)
				ImGui::EndDisabled();

			if (across && i + 1 < items.size())
				ImGui::SameLine();
		}
	}
}

auto Sorcery::UI::draw_map_tile(const Tile &tile, const ImVec2 pos, const ImVec2 sz) -> void {
	using enum Enums::DrawMap::Feature;
	using enum Enums::Tile::Features;
	using enum Enums::Tile::Properties;

	// Background Graphic
	draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(FLOOR), pos, sz);

	// Darkness
	if (tile.is(Enums::Tile::Properties::DARKNESS))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_DARKNESS), pos, sz);

	// Walls for all 4 directions
	using enum Enums::Tile::Edge;
	using enum Enums::Map::Direction;
	if (tile.has(NORTH, SECRET_DOOR) || tile.has(NORTH, ONE_WAY_HIDDEN_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(NORTH_SECRET), pos, sz);
	else if (tile.has(NORTH, UNLOCKED_DOOR) || tile.has(NORTH, ONE_WAY_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(NORTH_DOOR), pos, sz);
	else if (tile.has(NORTH, ONE_WAY_WALL))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(NORTH_ONE_WAY_WALL), pos, sz);
	else if (tile.has(NORTH))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(NORTH_WALL), pos, sz);

	if (tile.has(SOUTH, SECRET_DOOR) || tile.has(SOUTH, ONE_WAY_HIDDEN_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(SOUTH_SECRET), pos, sz);
	else if (tile.has(SOUTH, UNLOCKED_DOOR) || tile.has(SOUTH, ONE_WAY_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(SOUTH_DOOR), pos, sz);
	else if (tile.has(SOUTH, ONE_WAY_WALL))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(SOUTH_ONE_WAY_WALL), pos, sz);
	else if (tile.has(SOUTH))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(SOUTH_WALL), pos, sz);

	if (tile.has(EAST, SECRET_DOOR) || tile.has(EAST, ONE_WAY_HIDDEN_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(EAST_SECRET), pos, sz);
	else if (tile.has(EAST, UNLOCKED_DOOR) || tile.has(EAST, ONE_WAY_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(EAST_DOOR), pos, sz);
	else if (tile.has(EAST, ONE_WAY_WALL))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(EAST_ONE_WAY_WALL), pos, sz);
	else if (tile.has(EAST))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(EAST_WALL), pos, sz);

	if (tile.has(WEST, SECRET_DOOR) || tile.has(WEST, ONE_WAY_HIDDEN_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(WEST_SECRET), pos, sz);
	else if (tile.has(WEST, UNLOCKED_DOOR) || tile.has(WEST, ONE_WAY_DOOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(WEST_DOOR), pos, sz);
	else if (tile.has(WEST, ONE_WAY_WALL))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(WEST_ONE_WAY_WALL), pos, sz);
	else if (tile.has(WEST))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(WEST_WALL), pos, sz);

	// And Tile Contents
	if (tile.has(STAIRS_UP) || tile.has(LADDER_UP))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_STAIRS_UP), pos, sz);
	else if (tile.has(STAIRS_DOWN) || tile.has(LADDER_DOWN))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_STAIRS_DOWN), pos, sz);
	else if (tile.has(ELEVATOR))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_ELEVATOR), pos, sz);
	else if (tile.has(SPINNER))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_SPINNER), pos, sz);
	else if (tile.has(PIT))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_PIT), pos, sz);
	else if (tile.has(CHUTE))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_CHUTE), pos, sz);
	else if (tile.has(TELEPORT_TO))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_TELEPORT_TO), pos, sz);
	else if (tile.has(TELEPORT_FROM))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(MAP_TELEPORT_FROM), pos, sz);
	else if (tile.has(MESSAGE) || tile.has(NOTICE))
		draw_fg_image_with_idx(MAPS_TEXTURE, std::to_underlying(EXCLAMATION), pos, sz);
}

auto Sorcery::UI::_to_imgui(GLuint tex) -> ImTextureID {

	return (ImTextureID)(uintptr_t)tex;
}

auto Sorcery::UI::_mage_spell_index(Enums::Magic::SpellID id) -> std::size_t {
	return static_cast<std::size_t>(std::to_underlying(id));
}

auto Sorcery::UI::_priest_spell_index(Enums::Magic::SpellID id) -> std::size_t {
	return static_cast<std::size_t>(std::to_underlying(id) - std::to_underlying(Enums::Magic::SpellID::BADIOS));
}

auto Sorcery::UI::show_transient(std::string text, const std::chrono::milliseconds duration, const TransientWidth width,
								 const TransientMode mode) -> void {

	// Ordinary messages retain the existing replace behaviour.
	_transient_queue.clear();
	_transient_message = TransientMessage{
		.text = std::move(text), .expires = std::chrono::steady_clock::now() + duration, .width = width, .mode = mode};
}

// Add a message without replacing the one currently displayed.
auto Sorcery::UI::queue_transient(std::string text, const std::chrono::milliseconds duration, const TransientWidth width,
								  const TransientMode mode) -> void {

	if (!_transient_message && _transient_queue.empty()) {
		_transient_message = TransientMessage{
			.text = std::move(text),
			.expires = std::chrono::steady_clock::now() + duration,
			.width = width,
			.mode = mode};
		return;
	}

	_transient_queue.push_back(QueuedTransient{
		.text = std::move(text), .duration = duration, .width = width, .mode = mode});
}

auto Sorcery::UI::clear_transient_on_action() -> void {

	if (!_transient_message)
		return;

	if (_transient_message->mode == TransientMode::DISMISS_ON_ACTION) {

		_transient_message.reset();
	}
}

auto Sorcery::UI::clear_transient() -> void {

	_transient_message.reset();
	_transient_queue.clear();
}

auto Sorcery::UI::transient_blocks_input() const -> bool {

	if (_transient_message)
		return _transient_message->mode == TransientMode::UNTIL_EXPIRY;

	return !_transient_queue.empty() && _transient_queue.front().mode == TransientMode::UNTIL_EXPIRY;
}

auto Sorcery::UI::has_transient() const -> bool {

	return _transient_message.has_value() || !_transient_queue.empty();
}

auto Sorcery::UI::draw_transient() -> void {

	const auto now{std::chrono::steady_clock::now()};

	if (_transient_message && now >= _transient_message->expires)
		_transient_message.reset();

	if (!_transient_message && !_transient_queue.empty()) {
		auto next{std::move(_transient_queue.front())};
		_transient_queue.pop_front();
		_transient_message = TransientMessage{
			.text = std::move(next.text), .expires = now + next.duration, .width = next.width, .mode = next.mode};
	}

	if (!_transient_message)
		return;

	const auto &message{*_transient_message};
	const auto component{components->get("engine_base_ui:transient_message")};

	set_Font(fonts->get_current_font(component.font).value(), metrics->font_sz());

	const auto text_size{ImGui::CalcTextSize(message.text.c_str())};
	const auto padding{metrics->grid_sz() * 2.0f};
	const auto *viewport{ImGui::GetMainViewport()};
	const auto width{message.width == TransientWidth::FULL ? viewport->Size.x : text_size.x + (padding * 2.0f)};
	const auto height{component.h * metrics->grid_sz() + (padding * 2.0f)};

	// This is a real top-level window, so screen-space positioning is appropriate. Pin it to Sorcery's main viewport
	ImGui::SetNextWindowViewport(viewport->ID);
	ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2{0.5f, 0.5f});
	ImGui::SetNextWindowSize(ImVec2{width, height});
	ImGui::SetNextWindowBgAlpha(1.0f);

	set_StyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0, 0});
	set_StyleVar(ImGuiStyleVar_WindowBorderSize, 0);
	set_StyleVar(ImGuiStyleVar_WindowRounding, frame_rd);
	set_StyleColor(ImGuiCol_WindowBg, component.background);

	with_Window("##transient_message", nullptr,
				ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoInputs |
					ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking) {

		const auto p_min{ImGui::GetWindowPos()};
		const auto p_max{ImVec2{p_min.x + width, p_min.y + height}};

		draw_frame(p_min, p_max, ImVec4{ui_colour.x, ui_colour.y, ui_colour.z, static_cast<float>(_ctx.animation->fade)},
				   ImVec4{ui_bg_colour.x, ui_bg_colour.y, ui_bg_colour.z, static_cast<float>(_ctx.animation->fade)}, frame_rd);

		ImGui::SetCursorPos(ImVec2{padding, padding});
		ImGui::TextUnformatted(message.text.c_str());
	}
}

auto Sorcery::UI::draw_atlas_image(const std::string_view layer, const AtlasImage &image) -> void {

	const auto *viewport{ImGui::GetMainViewport()};
	ImGui::SetNextWindowViewport(viewport->ID);
	with_Window(std::string{layer}.c_str(), nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs) {

		draw_atlas_image(ImGui::GetWindowDrawList(), image);
	}
}

auto Sorcery::UI::draw_atlas_image(ImDrawList *draw_list, const AtlasImage &image) -> void {

	// Draw a placeholder when images are disabled
	if (!images->show_images) {

		draw_list->AddRectFilled(image.p_min, image.p_max, ImColor{ImVec4{0.2f, 0.2f, 0.2f, static_cast<float>(_ctx.animation->fade)}});

		return;
	}

	// Load the atlas if necessary
	const std::string source{image.source};

	if (!images->has_loaded(source))
		images->load_image(source);

	const auto src_image{images->get(source)};

	const auto tile_width{static_cast<int>(image.source_tile_size.x)};

	const auto tile_height{static_cast<int>(image.source_tile_size.y)};

	if (tile_width <= 0 || tile_height <= 0)
		return;

	const auto tiles_per_row{src_image.width / tile_width};

	if (tiles_per_row <= 0)
		return;

	const auto tile_x{image.idx % tiles_per_row};

	const auto tile_y{image.idx / tiles_per_row};

	// UV coordinates of the requested atlas cell
	const ImVec2 uv_0{static_cast<float>(tile_x * tile_width) / static_cast<float>(src_image.width),

					  static_cast<float>(tile_y * tile_height) / static_cast<float>(src_image.height)};

	const ImVec2 uv_1{static_cast<float>((tile_x + 1) * tile_width) / static_cast<float>(src_image.width),

					  static_cast<float>((tile_y + 1) * tile_height) / static_cast<float>(src_image.height)};

	const auto texture{ImTextureRef(_to_imgui(src_image.texture))};

	const ImU32 tint{ImColor{image.tint.x, image.tint.y, image.tint.z, static_cast<float>(image.tint.w * _ctx.animation->fade)}};

	switch (image.mode) {

	case AtlasDrawMode::STRETCH:

		draw_list->AddImage(texture, image.p_min, image.p_max, uv_0, uv_1, tint);

		break;

	case AtlasDrawMode::TILE: {

		const auto scale{_ctx.display->get_display_metrics().scale};

		const auto draw_tile_size{image.draw_tile_size.x > 0.0f && image.draw_tile_size.y > 0.0f
									  ? image.draw_tile_size
									  : ImVec2{image.source_tile_size.x * scale, image.source_tile_size.y * scale}};

		if (draw_tile_size.x <= 0.0f || draw_tile_size.y <= 0.0f)
			break;

		draw_list->PushClipRect(image.p_min, image.p_max, true);

		for (auto y{image.p_min.y}; y < image.p_max.y; y += draw_tile_size.y) {

			for (auto x{image.p_min.x}; x < image.p_max.x; x += draw_tile_size.x) {

				draw_list->AddImage(texture, ImVec2{x, y}, ImVec2{x + draw_tile_size.x, y + draw_tile_size.y}, uv_0,
									uv_1, tint);
			}
		}

		draw_list->PopClipRect();

		break;
	}
	}
}

auto Sorcery::UI::draw_tiled_bg_atlas([[maybe_unused]] Component *component) -> void {

	const auto viewport{ImGui::GetMainViewport()};

	draw_atlas_image(WINDOW_LAYER_BG,
					 AtlasImage{.source = BACKGROUNDS_TEXTURE,
								.idx = static_cast<int>(_ctx.animation->wp_idx),
								.source_tile_size = ImVec2{400.0f, 400.0f},
								.draw_tile_size = ImVec2{400.0f, 400.0f},
								.p_min = viewport->Pos,
								.p_max = ImVec2{viewport->Pos.x + viewport->Size.x, viewport->Pos.y + viewport->Size.y},
								.mode = AtlasDrawMode::TILE,
								.tint = ImVec4{1.0f, 1.0f, 1.0f, 1.0f}});
}

auto Sorcery::UI::draw_level_map(const Level &level, const Component &component, const MapView &view) -> MapGeometry {

	constexpr int level_size{20};

	const auto scale{_ctx.display->get_display_metrics().scale};

	const auto spacing{component.get_int("tile_spacing") * scale};

	const ImVec2 tile_size{component.get_int("tile_size") * scale, component.get_int("tile_size") * scale};

	const ImVec2 top_left{metrics->grid_pos(component.x, component.y)};

	// Default: complete 20×20 level
	auto min_x{0};
	auto min_y{0};
	auto max_x{level_size - 1};
	auto max_y{level_size - 1};

	// Local view around a supplied centre
	if (view.centre && view.radius) {

		min_x = view.centre->x - *view.radius;
		min_y = view.centre->y - *view.radius;

		max_x = view.centre->x + *view.radius;
		max_y = view.centre->y + *view.radius;
	}

	const auto columns{max_x - min_x + 1};

	const auto rows{max_y - min_y + 1};

	const MapGeometry geometry{.origin = Coordinate{min_x, min_y},
							   .columns = columns,
							   .rows = rows,
							   .top_left = top_left,
							   .tile_size = tile_size,
							   .spacing = spacing};

	// Resolve explored-state once
	const auto depth{_ctx.game->state->get_depth()};

	const auto explored_it{_ctx.game->state->explored.find(depth)};

	for (auto world_y{min_y}; world_y <= max_y; ++world_y) {

		for (auto world_x{min_x}; world_x <= max_x; ++world_x) {

			// Outside the actual level: leave this minimap cell blank
			if (world_x < 0 || world_x >= level_size || world_y < 0 || world_y >= level_size)
				continue;

			const Coordinate loc{world_x, world_y};

			if (view.visibility == MapVisibility::EXPLORED) {

				if (explored_it == _ctx.game->state->explored.end())
					continue;

				if (!explored_it->second.at(loc))
					continue;
			}

			// Coordinates relative to the displayed region
			const auto local_x{world_x - min_x};

			const auto local_y{world_y - min_y};

			const auto tile_x{local_x * (tile_size.x + spacing)};

			// Y is reversed because dungeon coordinates start at the bottom-left
			const auto tile_y{(rows - 1 - local_y) * (tile_size.y + spacing)};

			const ImVec2 tile_pos{top_left.x + tile_x, top_left.y + tile_y};

			draw_map_tile(level.at(world_x, world_y), tile_pos, tile_size);
		}
	}

	return geometry;
}

auto Sorcery::UI::_map_position(const MapGeometry &geometry, const Coordinate location) const -> ImVec2 {

	const auto local_x{location.x - geometry.origin.x};

	const auto local_y{location.y - geometry.origin.y};

	return ImVec2{geometry.top_left.x + (local_x * (geometry.tile_size.x + geometry.spacing)),

				  geometry.top_left.y + ((geometry.rows - 1 - local_y) * (geometry.tile_size.y + geometry.spacing))};
}

auto Sorcery::UI::draw_map_player(const MapGeometry &geometry) -> void {

	using enum Enums::Map::Direction;

	const auto player_icon{[&] {
		switch (_ctx.game->state->get_player_facing()) {

		case NORTH:
			return ICON_COMPASS_NORTH;

		case SOUTH:
			return ICON_COMPASS_SOUTH;

		case EAST:
			return ICON_COMPASS_EAST;

		case WEST:
			return ICON_COMPASS_WEST;

		default:
			return ICON_COMPASS_NORTH;
		}
	}()};

	const auto player_pos{_ctx.game->state->get_player_pos()};

	const auto draw_pos{_map_position(geometry, player_pos)};

	const auto tint{_ctx.controller->get_monochrome() ? ImVec4{1.0f, 1.0f, 1.0f, 1.0f}
													  : UIStyle::icon_colour(player_icon)};

	draw_fg_image_with_idx(WINDOW_LAYER_TEXTS, ICONS_TEXTURE, player_icon, draw_pos, geometry.tile_size, tint);
}

auto Sorcery::UI::draw_spell_info_contents(const Enums::Magic::SpellID spell_id, const Enums::Layout::Font font)
	-> void {

	const auto spell{_ctx.resources->spells->get(spell_id)};

	const auto spell_name{std::format("{} \"{}\"", spell.name, spell.translated_name)};

	const auto spell_type{spell.type == Enums::Magic::SpellType::ARCANE ? "Mage" : "Priest"};

	auto spell_cat{std::string{enum_name(spell.category)}};

	std::ranges::transform(spell_cat, spell_cat.begin(), [](const unsigned char ch) {
		return static_cast<char>(std::tolower(ch));
	});

	const auto summary{std::format("Level {} {} {} spell", spell.level, spell_type, spell_cat)};

	{
		UIStyle::set_text_bright(_ctx);

		set_Font(fonts->get_current_font(font).value(), metrics->font_sz());

		ImGui::TextUnformatted(spell_name.c_str());
		ImGui::NewLine();

		ImGui::TextUnformatted(summary.c_str());
		ImGui::NewLine();
	}

	UIStyle::set_text_dim(_ctx);

	set_Font(fonts->get_current_font(font).value(), metrics->font_sz());

	ImGui::TextWrapped("%s", spell.details.c_str());
}
auto Sorcery::UI::draw_character_spells(Component *component, const Character *character,
										const Enums::Magic::SpellType spell_type) -> void {

	const auto pos{metrics->grid_pos(component->x, component->y)};
	ImGui::SetCursorPos(pos);

	const auto tab_id{spell_type == Enums::Magic::SpellType::ARCANE ? "arcane_spell_levels" : "divine_spell_levels"};

	auto &reset_tab{spell_type == Enums::Magic::SpellType::ARCANE ? _reset_arcane_spell_tab : _reset_divine_spell_tab};

	with_TabBar(tab_id, ImGuiTabBarFlags_None) {

		for (auto level = 1u; level <= 7u; ++level) {

			const auto label{std::format("Lv.{}", level)};

			const auto tab_flags{reset_tab && level == 1u ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None};

			with_TabItem(label.c_str(), nullptr, tab_flags) {

				ImGui::NewLine();

				with_Table("spell_level", 2, ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_SizingStretchProp) {

					ImGui::TableSetupColumn("Spells", ImGuiTableColumnFlags_WidthStretch, 0.30f);

					ImGui::TableSetupColumn("Information", ImGuiTableColumnFlags_WidthStretch, 0.70f);

					ImGui::TableNextColumn();

					const Spell *selected_spell{nullptr};

					for (const auto &spell : character->magic().get_spells()) {

						if (spell.type != spell_type || spell.level != level)
							continue;

						const auto selected{_character_spell_selected && *_character_spell_selected == spell.id};

						if (!spell.known)
							ImGui::BeginDisabled();

						if (ImGui::Selectable(spell.name.c_str(), selected)) {

							_character_spell_selected = spell.id;
						}

						if (!spell.known)
							ImGui::EndDisabled();

						if (_character_spell_selected && *_character_spell_selected == spell.id)
							selected_spell = &spell;
					}

					reset_tab = false;

					ImGui::TableNextColumn();

					if (selected_spell) {
						draw_spell_info_contents(selected_spell->id, component->font);
					}
				}
			}
		}
	}
}

auto Sorcery::UI::reset_character_spell_view() -> void {

	_character_spell_selected.reset();

	_reset_arcane_spell_tab = true;
	_reset_divine_spell_tab = true;
}

auto Sorcery::UI::draw_character_stats(Component *component, const Character *character) -> void {

	const auto pos{metrics->grid_pos(component->x, component->y)};
	ImGui::SetCursorPos(pos);

	with_TabBar("character_stats_tabs", ImGuiTabBarFlags_None) {

		with_TabItem("Str") {
			draw_character_strength(component, character);
		}

		with_TabItem("IQ") {
			draw_character_iq(component, character);
		}

		with_TabItem("Pie") {
			draw_character_piety(component, character);
		}

		with_TabItem("Vit") {
			draw_character_vitality(component, character);
		}

		with_TabItem("Agi") {
			draw_character_agility(component, character);
		}

		with_TabItem("Lk") {
			draw_character_luck(component, character);
		}

		with_TabItem("Res") {
			draw_character_res(component, character);
		}
	}
}

auto Sorcery::UI::draw_stat_heading(const std::string_view name, const unsigned value) -> void {

	UIStyle::set_text_bright(_ctx);

	ImGui::TextUnformatted(std::format("{:>14} {:>2}", name, value).c_str());
}

auto Sorcery::UI::draw_stat_value(const std::string_view name, const int value) -> void {

	UIStyle::set_text_dark(_ctx);

	ImGui::TextUnformatted(std::format("{:>14} {:>2}", name, value).c_str());
}

auto Sorcery::UI::draw_stat_percent(const std::string_view name, const int value) -> void {

	UIStyle::set_text_dark(_ctx);

	ImGui::TextUnformatted(std::format("{:>14} {:>2}%", name, value).c_str());
}

auto Sorcery::UI::draw_stat_modifier(const std::string_view name, const int value) -> void {

	UIStyle::set_text_dark(_ctx);

	ImGui::TextUnformatted(std::format("{:>14} {:+2}", name, value).c_str());
}

auto Sorcery::UI::draw_character_strength([[maybe_unused]] Component *component, const Character *character) -> void {

	using enum Enums::Character::Ability;
	using enum Enums::Character::Attribute;

	ImGui::NewLine();

	draw_stat_heading("Strength", character->get_cur_attr(STRENGTH));

	ImGui::NewLine();

	draw_stat_modifier("Atk Mod", character->abilities().at(ATTACK_MODIFIER));
	draw_stat_modifier("Hit Prob", character->abilities().at(HIT_PROBABILITY));
	draw_stat_modifier("Bonus Damg", character->abilities().at(BONUS_DAMAGE));
	draw_stat_value("Num Attacks", character->abilities().at(BASE_NUMBER_OF_ATTACKS));
	draw_stat_value("Unarmed Damg", character->abilities().at(UNARMED_DAMAGE));
}

auto Sorcery::UI::draw_character_vitality([[maybe_unused]] Component *component, const Character *character) -> void {

	using enum Enums::Character::Ability;
	using enum Enums::Character::Attribute;

	ImGui::NewLine();

	draw_stat_heading("Vitality", character->get_cur_attr(VITALITY));

	ImGui::NewLine();

	draw_stat_modifier("Vit Bonus", character->abilities().at(VITALITY_BONUS));
	draw_stat_modifier("Bonus HP", character->abilities().at(BONUS_HIT_POINTS));
	draw_stat_percent("Ress / Dead", character->abilities().at(DEAD_RESURRECT));
	draw_stat_percent("Ress / Ashes", character->abilities().at(ASHES_RESURRECT));
	draw_stat_percent("Ress / Spell", character->abilities().at(DI_KADORTO_RESURRECT));
}

auto Sorcery::UI::draw_character_iq([[maybe_unused]] Component *component, const Character *character) -> void {

	using enum Enums::Character::Ability;
	using enum Enums::Character::Attribute;

	ImGui::NewLine();

	draw_stat_heading("I.Q.", character->get_cur_attr(IQ));

	ImGui::NewLine();

	draw_stat_percent("Spell Learn", character->abilities().at(MAGE_SPELL_LEARN));
	draw_stat_percent("ID Items", character->abilities().at(IDENTIFY_ITEMS));
	draw_stat_percent("ID Curse", character->abilities().at(IDENTIFY_CURSE));
	draw_stat_percent("ID Foes", character->abilities().at(IDENTIFY_FOES));
}

auto Sorcery::UI::draw_character_agility([[maybe_unused]] Component *component, const Character *character) -> void {

	using enum Enums::Character::Ability;
	using enum Enums::Character::Attribute;

	ImGui::NewLine();

	draw_stat_heading("Agility", character->get_cur_attr(AGILITY));

	ImGui::NewLine();

	draw_stat_modifier("Int Mod", character->abilities().at(INITIATIVE_MODIFIER));
	draw_stat_percent("Crit Hit", character->abilities().at(BASE_CRITICAL_HIT));
	draw_stat_percent("ID Trap", character->abilities().at(IDENTIFY_TRAP));
	draw_stat_percent("Disarm Trap", character->abilities().at(BASE_DISARM_TRAP));
	draw_stat_percent("Avoid Trap", 100 - character->abilities().at(ACTIVATE_TRAP));
	draw_stat_percent("Avoid Pit", character->abilities().at(BASE_AVOID_PIT));
}

auto Sorcery::UI::draw_character_piety([[maybe_unused]] Component *component, const Character *character) -> void {

	using enum Enums::Character::Ability;
	using enum Enums::Character::Attribute;

	ImGui::NewLine();

	draw_stat_heading("Piety", character->get_cur_attr(PIETY));

	ImGui::NewLine();

	draw_stat_percent("Spell Learn", character->abilities().at(PRIEST_SPELL_LEARN));
	draw_stat_percent("Rec Chance", character->abilities().at(LOKTOFELT_SUCCESS));
	draw_stat_percent("Base Dispell", character->abilities().at(BASE_DISPELL));
}

auto Sorcery::UI::draw_character_luck([[maybe_unused]] Component *component, const Character *character) -> void {

	using enum Enums::Character::Ability;
	using enum Enums::Character::Attribute;

	ImGui::NewLine();

	draw_stat_heading("Luck", character->get_cur_attr(LUCK));

	ImGui::NewLine();

	draw_stat_percent("Res Bonus", character->abilities().at(BASE_RESIST_BONUS));
	draw_stat_percent("Wipe Rec", character->abilities().at(EQUIPMENT_INTACT_ON_WIPE));
}
auto Sorcery::UI::draw_character_res([[maybe_unused]] Component *component, const Character *character) -> void {

	using enum Enums::Character::Ability;

	ImGui::NewLine();

	ImGui::TextUnformatted("Resistances");

	ImGui::NewLine();

	with_Table("character_resistances", 2, ImGuiTableFlags_NoSavedSettings | ImGuiTableFlags_SizingStretchSame) {

		ImGui::TableNextColumn();
		draw_stat_percent("vs Crit Hit", character->abilities().at(RESISTANCE_VS_CRITICAL_HIT) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("vs Sleep", character->abilities().at(RESISTANCE_VS_KATINO));

		ImGui::TableNextColumn();
		draw_stat_percent("vs Pois / Para", character->abilities().at(RESISTANCE_VS_POISON_PARALYSIS) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("vs Death", character->abilities().at(RESISTANCE_VS_BADI));

		ImGui::TableNextColumn();
		draw_stat_percent("vs Stoning", character->abilities().at(RESISTANCE_VS_STONING) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("vs Statue", character->abilities().at(RESISTANCE_VS_MANIFO));

		ImGui::TableNextColumn();
		draw_stat_percent("vs Breath", character->abilities().at(RESISTANCE_VS_BREATH_ATTACKS) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("Rec / Sleep", character->abilities().at(RECOVER_FROM_SLEEP) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("vs Gas Trap", character->abilities().at(RESISTANCE_VS_POISON_GAS_TRAP) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("Rec / Fear", character->abilities().at(RECOVER_FROM_FEAR) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("vs Spell Trap", character->abilities().at(RESISTANCE_VS_MAGE_PRIEST_TRAP) * 5);

		ImGui::TableNextColumn();
		draw_stat_percent("vs Silence", character->abilities().at(RESISTANCE_VS_SILENCE) * 5);
	}
}

auto Sorcery::UI::draw_cheat_tools() -> void {

	if (!_ctx.controller->get_flag("cheat_tools"))
		return;

	constexpr auto popup_name{"Cheat Tools"};

	if (!ImGui::IsPopupOpen(popup_name))
		ImGui::OpenPopup(popup_name);

	const auto centre{ImGui::GetMainViewport()->GetCenter()};

	ImGui::SetNextWindowPos(centre, ImGuiCond_Always, ImVec2{0.5f, 0.5f});
	ImGui::SetNextWindowSize(ImVec2{360.0f, 0.0f}, ImGuiCond_Appearing);

	if (ImGui::BeginPopupModal(popup_name, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {

		ImGui::TextUnformatted("Sorcery Cheat Tools");
		ImGui::Separator();

		for (const auto &action : _ctx.game->cheat().actions()) {

			if (ImGui::Button(action.label.data(), ImVec2{-FLT_MIN, 0.0f})) {

				_ctx.game->cheat().execute(action);
			}
		}

		ImGui::Separator();

		if (ImGui::Button("Close", ImVec2{-FLT_MIN, 0.0f})) {

			_ctx.controller->unset_flag("cheat_tools");

			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}

/// @brief Draw the context-sensitive help window
/// @return
auto Sorcery::UI::draw_help_window() -> void {

	static constexpr auto HELP_GFX_ID{110};

	if (!_ctx.controller->has_flag("want_help"))
		return;

	const auto *viewport{ImGui::GetMainViewport()};
	const auto scale{_ctx.display->get_display_metrics().scale};
	const ImVec2 glyph_size{32.0f * scale, 32.0f * scale};
	const auto font_size{_ctx.ui->metrics->font_sz()};

	// Full-screen dimmer
	ImGui::SetNextWindowViewport(viewport->ID);
	ImGui::SetNextWindowPos(viewport->Pos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(viewport->Size, ImGuiCond_Always);

	const auto dimmer_flags{ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
							ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs |
							ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_Tooltip};

	ImGui::Begin("##help_dimmer", nullptr, dimmer_flags);
	const auto p_min{ImGui::GetWindowPos()};
	const auto p_max{ImVec2{p_min.x + ImGui::GetWindowSize().x, p_min.y + ImGui::GetWindowSize().y}};
	ImGui::GetWindowDrawList()->AddRectFilled(p_min, p_max, IM_COL32(0, 0, 0, 153));
	ImGui::End();

	// Help window
	ImGui::SetNextWindowViewport(viewport->ID);
	ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2{0.5f, 0.5f});

	set_StyleColor(ImGuiCol_WindowBg, ImVec4{0.0f, 0.0f, 0.0f, 1.0f});
	set_StyleColor(ImGuiCol_Border, ImVec4{ui_colour.x, ui_colour.y, ui_colour.z, 1.0f});
	set_StyleColor(ImGuiCol_Text, ImVec4{ui_text_colour.x, ui_text_colour.y, ui_text_colour.z, 1.0f});
	set_StyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f * scale);
	set_StyleVar(ImGuiStyleVar_WindowRounding, static_cast<float>(ui_rd));

	const auto flags{ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
					 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
					 ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_Tooltip};

	set_Font(_ctx.ui->fonts->get_current_font(Enums::Layout::Font::MONOSPACE).value(), font_size);

	ImGui::Begin("##help_window", nullptr, flags);

	const auto mode{_ctx.controller->get_input_mode()};
	const auto entries{Help::entries(mode)};

	// Heading
	const auto heading_x{ImGui::GetCursorPosX()};
	const auto heading_y{ImGui::GetCursorPosY()};

	draw_atlas_tile(ICONS_TEXTURE, HELP_GFX_ID, glyph_size);

	ImGui::SetCursorPos(ImVec2{heading_x + glyph_size.x + (12.0f * scale),
							   heading_y + ((glyph_size.y - ImGui::GetTextLineHeight()) / 2.0f)});
	ImGui::TextUnformatted("HELP");

	const auto heading_width{glyph_size.x + (12.0f * scale) + ImGui::CalcTextSize("HELP").x};

	ImGui::SetCursorPos(ImVec2{heading_x, heading_y});

	ImGui::Dummy(ImVec2{heading_width, glyph_size.y + (6.0f * scale)});

	ImGui::Separator();
	ImGui::Spacing();

	// Context-specific controls
	for (const auto &entry : entries) {
		draw_help_row(Help::glyphs(entry.control), _ctx.get_string(entry.string_key), glyph_size);
	}

	// Global controls
	if (!entries.empty()) {
		ImGui::Spacing();
		ImGui::Separator();
		ImGui::Spacing();
	}

	for (const auto &entry : Help::always()) {
		draw_help_row(Help::glyphs(entry.control), _ctx.get_string(entry.string_key), glyph_size);
	}

	ImGui::End();
}

auto Sorcery::UI::draw_help_row(const std::span<const Enums::Controls::HelpGlyph> glyphs, const std::string_view text,
								const ImVec2 &glyph_size) -> void {

	const auto scale{_ctx.display->get_display_metrics().scale};
	const auto row_x{ImGui::GetCursorPosX()};
	const auto row_y{ImGui::GetCursorPosY()};

	const auto glyph_spacing{6.0f * scale};
	const auto text_spacing{12.0f * scale};

	// Keep rows fairly tight vertically; the glyph itself provides most of the visual separation we need
	const auto row_spacing{1.5f * scale};

	const auto glyph_column_width{(static_cast<float>(Help::MAX_GLYPHS) * glyph_size.x) +
								  (static_cast<float>(Help::MAX_GLYPHS - 1) * glyph_spacing)};

	auto glyph_x{row_x};

	for (const auto glyph : glyphs.first(std::min(glyphs.size(), Help::MAX_GLYPHS))) {

		ImGui::SetCursorPos(ImVec2{glyph_x, row_y});

		draw_help_glyph(glyph, glyph_size);

		glyph_x += glyph_size.x + glyph_spacing;
	}

	const auto text_y{row_y + ((glyph_size.y - ImGui::GetTextLineHeight()) / 2.0f)};

	ImGui::SetCursorPos(ImVec2{row_x + glyph_column_width + text_spacing, text_y});

	ImGui::TextUnformatted(text.data(), text.data() + text.size());

	const auto text_width{ImGui::CalcTextSize(text.data(), text.data() + text.size()).x};

	const ImVec2 row_size{glyph_column_width + text_spacing + text_width, glyph_size.y + row_spacing};

	ImGui::SetCursorPos(ImVec2{row_x, row_y});
	ImGui::Dummy(row_size);
}

auto Sorcery::UI::draw_help_glyph(const Enums::Controls::HelpGlyph glyph, const ImVec2 &size) -> void {

	draw_atlas_tile(CONTROLS_TEXTURE, static_cast<int>(glyph), size);
}

auto Sorcery::UI::draw_atlas_tile(const std::string_view source, const int idx, const ImVec2 &size, const ImVec4 &tint)
	-> void {

	if (!images->show_images) {
		ImGui::Dummy(size);
		return;
	}

	const auto src_image{images->get(std::string{source})};

	int tile_row_count{0};

	if (source == CONTROLS_TEXTURE)
		tile_row_count = CONTROLS_TILE_ROW_COUNT;
	else if (source == ICONS_TEXTURE)
		tile_row_count = ICONS_TILE_ROW_COUNT;
	else if (source == EVENTS_TEXTURE)
		tile_row_count = EVENTS_TILE_ROW_COUNT;
	else if (source == ITEMS_TEXTURE)
		tile_row_count = ITEM_TILE_ROW_COUNT;
	else if (source == MAPS_TEXTURE)
		tile_row_count = MAP_TILE_ROW_COUNT;
	else
		return;

	if (tile_row_count <= 0)
		return;

	const auto tile_size{src_image.width / tile_row_count};
	const auto from{ImVec4{static_cast<float>(tile_size * (idx % tile_row_count)),
						   static_cast<float>(tile_size * (idx / tile_row_count)), static_cast<float>(tile_size),
						   static_cast<float>(tile_size)}};

	const ImVec2 uv_0{from.x / static_cast<float>(src_image.width), from.y / static_cast<float>(src_image.height)};
	const ImVec2 uv_1{(from.x + from.z) / static_cast<float>(src_image.width),
					  (from.y + from.w) / static_cast<float>(src_image.height)};

	const auto texture{ImTextureRef{_to_imgui(src_image.texture)}};

	ImGui::ImageWithBg(texture, size, uv_0, uv_1, ImVec4{0.0f, 0.0f, 0.0f, 0.0f}, tint);
}

auto Sorcery::UI::_set_gamepad_navigation(const bool enabled) -> void {

	if (debug_console && debug_console->visible()) {
		_io->ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
		return;
	}

	if (enabled)
		_io->ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
	else
		_io->ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
}