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

#include "types/world/level.hpp"
#include "core/debug.hpp"
#include "core/macro.hpp" // for SPLIT
#include <array>
#include <cstdlib>	  // for abs
#include <format>	  // for format
#include <functional> // for invoke
#include <utility>
#include <vector> // for vector

// Default Constructor
Sorcery::Level::Level() {

	_size.w = 20;
	_size.h = 20;
	_create();
}

// Standard Constructor
Sorcery::Level::Level(const Enums::Map::Type type, const std::string dungeon, const int depth,
					  const Coordinate bottom_left, const Size size)
	: _type{type},
	  _dungeon{dungeon},
	  _depth{depth},
	  _bottom_left{bottom_left},
	  _size{size} {

	_create();
}

// Copy Constructors
Sorcery::Level::Level(const Level &other)
	: _type{other._type},
	  _dungeon{other._dungeon},
	  _depth{other._depth},
	  _bottom_left{other._bottom_left},
	  _size{other._size} {

	_tiles = other._tiles;
	_room_ids = other._room_ids;
	_rooms = other._rooms;
}

auto Sorcery::Level::operator=(const Level &other) -> Level & {

	_type = other._type;
	_dungeon = other._dungeon;
	_depth = other._depth;
	_bottom_left = other._bottom_left;
	_size = other._size;
	_tiles = other._tiles;
	_room_ids = other._room_ids;
	_rooms = other._rooms;

	return *this;
}

auto Sorcery::Level::operator[](Coordinate loc) -> Tile & {

	return _tiles.at(loc);
}

auto Sorcery::Level::reset() -> void {

	_create();
}

auto Sorcery::Level::depth() const -> int {

	return _depth;
}

auto Sorcery::Level::bottom_left() const -> Coordinate {

	return _bottom_left;
}

auto Sorcery::Level::top_right() const -> Coordinate {

	return Coordinate{_bottom_left.x + static_cast<int>(_size.w), _bottom_left.y + static_cast<int>(_size.h)};
}

auto Sorcery::Level::wrap_bottom_left() const -> Coordinate {

	const auto padding{_bottom_left.x < 0 ? -_bottom_left.x : 0};

	return Coordinate{_bottom_left.x + padding, _bottom_left.y};
}

auto Sorcery::Level::wrap_size() const -> Size {

	const auto origin{wrap_bottom_left()};
	const auto x_padding{static_cast<unsigned int>(origin.x - _bottom_left.x)};
	const auto y_padding{_size.h > 20 ? _size.h - 20 : 0u};

	return Size{_size.w - x_padding, _size.h - y_padding};
}

auto Sorcery::Level::wrap_top_right() const -> Coordinate {

	const auto origin{wrap_bottom_left()};
	const auto dimensions{wrap_size()};

	return Coordinate{origin.x + static_cast<int>(dimensions.w) - 1, origin.y + static_cast<int>(dimensions.h) - 1};
}

auto Sorcery::Level::size() const -> Size {

	return _size;
}

auto Sorcery::Level::type() const -> Enums::Map::Type {

	return _type;
}

auto Sorcery::Level::in(const Coordinate loc) const -> bool {

	return (loc.x >= _bottom_left.x) && (loc.x <= _bottom_left.x + static_cast<int>(_size.w)) &&
		   (loc.y >= _bottom_left.y) && (loc.y <= _bottom_left.y + static_cast<int>(_size.h));
}

auto Sorcery::Level::load(const Json::Value row_data, const Json::Value note_data) -> bool {

	_create();

	_load_simple_walls(row_data);
	_fill_in_simple_walls();
	_set_complicated_walls(row_data);

	_load_markers(row_data);

	_load_metadata(note_data);

	_identify_rooms();

	return true;
}

auto Sorcery::Level::set(const Level *other) -> void {

	_type = other->_type;
	_dungeon = other->_dungeon;
	_depth = other->_depth;
	_bottom_left = other->_bottom_left;
	_size = other->_size;

	_tiles = other->_tiles;

	_room_ids = other->_room_ids;
	_rooms = other->_rooms;
}

auto Sorcery::Level::at(const Coordinate loc) -> Tile & {

	return const_cast<Tile &>(std::as_const(*this).at(loc));
}

auto Sorcery::Level::at(const Coordinate loc) const -> const Tile & {

	return _tiles.at(loc);
}

auto Sorcery::Level::at(const Coordinate loc, const Enums::Map::Direction direction, const int x, const int z) const
	-> const Tile & {

	// Needs to be done separately since levels have an extra row/column, and we must also remember that N/E is actually
	// y/x
	Coordinate dest{loc};

	switch (direction) {
		using enum Enums::Map::Direction;

	case NORTH:
		dest.x = loc.x + x;
		dest.y = loc.y + z;
		break;

	case SOUTH:
		dest.x = loc.x - x;
		dest.y = loc.y - z;
		break;

	case EAST:
		dest.x = loc.x + z;
		dest.y = loc.y - x;
		break;

	case WEST:
		dest.x = loc.x - z;
		dest.y = loc.y + x;
		break;

	default:
		return _tiles.at(loc);
	}

	const auto wrapped_x{std::invoke([&] {
		if (dest.x < wrap_bottom_left().x)
			return dest.x + static_cast<int>(wrap_size().w);

		if (dest.x > wrap_top_right().x)
			return dest.x - static_cast<int>(wrap_size().w);

		return dest.x;
	})};

	const auto wrapped_y{std::invoke([&] {
		if (dest.y < wrap_bottom_left().y)
			return dest.y + static_cast<int>(wrap_size().h);

		if (dest.y > wrap_top_right().y)
			return dest.y - static_cast<int>(wrap_size().h);

		return dest.y;
	})};

	return _tiles.at(Coordinate{wrapped_x, wrapped_y});
}
auto Sorcery::Level::at(const Coordinate loc, const Enums::Map::Direction direction, const int x, const int z)
	-> Tile & {

	return const_cast<Tile &>(std::as_const(*this).at(loc, direction, x, z));
}

auto Sorcery::Level::at(const int x, const int y) -> Tile & {

	return _tiles.at(Coordinate{x, y});
}

auto Sorcery::Level::get_delta_x(const int x, const int delta) const -> int {

	auto new_x{x + delta};
	if (new_x < wrap_bottom_left().x)
		return new_x + static_cast<int>(wrap_size().w);
	else if (new_x > wrap_top_right().x)
		return new_x - static_cast<int>(wrap_size().w);
	else
		return new_x;
}

auto Sorcery::Level::get_delta_y(const int y, const int delta) const -> int {

	auto new_y{y + delta};
	if (new_y < wrap_bottom_left().y)
		return new_y + static_cast<int>(wrap_size().h);
	else if (new_y > wrap_top_right().y)
		return new_y - static_cast<int>(wrap_size().h);
	else
		return new_y;
}

auto Sorcery::Level::_create() -> void {

	_tiles.clear();
	_room_ids.clear();
	_rooms.clear();

	// Create the blank tiles because GC export data doesn't always include
	// empty tiles to save space in the export
	for (auto y = _bottom_left.y; y <= _bottom_left.y + static_cast<int>(_size.h); y++) {
		for (auto x = _bottom_left.x; x <= _bottom_left.x + static_cast<int>(_size.w); x++) {
			_add_tile(Coordinate{x, y});
		}
	}

	_add_event_mappings();
}

auto Sorcery::Level::_add_event_mappings() -> void {

	using enum Enums::Map::Event;

	_event_mappings.clear();

	_event_mappings["AREA_OUT_OF_BOUNDS"] = AREA_OF_OUT_BOUNDS;

	_event_mappings["MAN_TELEPORT_CASTLE"] = MAN_TELEPORT_CASTLE;
	_event_mappings["SILVER_KEY"] = OBTAIN_SILVER_KEY;
	_event_mappings["BRONZE_KEY"] = OBTAIN_BRONZE_KEY;
	_event_mappings["MURPHYS_GHOSTS"] = MURPHYS_GHOSTS;
	_event_mappings["BEAR_STATUE"] = OBTAIN_BEAR_STATUE;
	_event_mappings["FROG_STATUE"] = OBTAIN_FROG_STATUE;
	_event_mappings["GOLD_KEY"] = OBTAIN_GOLD_KEY;
	_event_mappings["NEED_SILVER_KEY"] = NEED_SILVER_KEY;
	_event_mappings["NEED_BRONZE_KEY"] = NEED_BRONZE_KEY;
	_event_mappings["NEED_BEAR_STATUE"] = NEED_BEAR_STATUE;

	_event_mappings["NEED_FROG_STATUE"] = NEED_FROG_STATUE;
	_event_mappings["PLACARD_PIT_1"] = PLACARD_PIT_1;
	_event_mappings["PLACARD_PIT_2"] = PLACARD_PIT_2;
	_event_mappings["PLACARD_PIT_3"] = PLACARD_PIT_3;
	_event_mappings["TURN_AROUND"] = TURN_AROUND;
	_event_mappings["TURN_LEFT"] = TURN_LEFT;
	_event_mappings["TURN_RIGHT"] = TURN_RIGHT;
	_event_mappings["NEED_GOLD_KEY"] = NEED_GOLD_KEY;
	_event_mappings["TESTING_GROUNDS"] = TESTING_GROUNDS;
	_event_mappings["ALARM_BELLS"] = ALARM_BELLS;

	_event_mappings["TREASURE_REPOSITORY"] = TREASURE_REPOSITORY;
	_event_mappings["MONSTER_ALLOCATION_CENTRE"] = MONSTER_ALLOCATION_CENTRE;
	_event_mappings["LARGE_DESK"] = LARGE_DESK;
	_event_mappings["TREBOR_VOICE"] = TREBOR_VOICE;
	_event_mappings["SERVICE_ELEVATOR"] = SERVICE_ELEVATOR;
	_event_mappings["WERDNA_BOAST"] = WERDNA_BOAST;
	_event_mappings["TURN_BACK"] = TURN_BACK;
	_event_mappings["WERDNA_SIGN_IN"] = WERDNA_SIGN_IN;
	_event_mappings["WERDNA_SIGN_OUT"] = WERDNA_SIGN_OUT;
	_event_mappings["THREE_HUMANOIDS"] = THREE_HUMANOIDS;
	_event_mappings["GETTING_WARM_1"] = GETTING_WARM_1;

	_event_mappings["GETTING_WARM_2"] = GETTING_WARM_2;
	_event_mappings["GETTING_WARM_3"] = GETTING_WARM_3;
	_event_mappings["FIRE_DRAGONS_COMBAT"] = FIRE_DRAGONS_COMBAT;
	_event_mappings["DEADLY_RING_COMBAT"] = DEADLY_RING_COMBAT;
	_event_mappings["WERDNA_COMBAT"] = WERDNA_COMBAT;
	_event_mappings["NEED_BLUE_RIBBON"] = NEED_BLUE_RIBBON;

	_event_mappings["TOP_ELEVATOR"] = TOP_ELEVATOR;
}

auto Sorcery::Level::clear_event(const Coordinate loc) -> void {
	_tiles.at(loc).clear_event();
}

auto Sorcery::Level::_load_metadata(const Json::Value note_data) -> bool {

	for (auto j = 0u; j < note_data.size(); j++) {

		const auto x{static_cast<int>(note_data[j]["x"].asInt())};
		const auto y{static_cast<int>(note_data[j]["y"].asInt())};
		const auto text{note_data[j]["__data"].asString()};
		const auto found_pos{text.find("METADATA")};
		if (found_pos != std::string::npos) {

			if (const auto metadata{text.substr(found_pos)}; metadata.starts_with("METADATA")) {

				auto data{SPLIT(metadata)};
				if (data.at(1) == "TELEPORT" && data.at(2) == "TO") {
					Teleport teleport{std::stoi(data.at(3)), Coordinate{std::stoi(data.at(4)), std::stoi(data.at(5))}};
					_tiles.at(Coordinate{x, y}).set_teleport(teleport);
				} else if (data.at(1) == "CHUTE" && data.at(2) == "TO") {

					Chute chute{std::stoi(data.at(3)), Coordinate{std::stoi(data.at(4)), std::stoi(data.at(5))}};

					_tiles.at(Coordinate{x, y}).set_chute(chute);
				} else if (data.at(1) == "STAIRS" && data.at(2) == "TO") {
					Teleport stairs{std::stoi(data.at(3)), Coordinate{std::stoi(data.at(4)), std::stoi(data.at(5))}};
					_tiles.at(Coordinate{x, y}).set_stairs(stairs);
				} else if (data.at(1) == "ELEVATOR") {
					const auto up{data.at(2) == "UP"};
					const auto down{data.at(3) == "DOWN"};
					const auto up_loc{up ? Coordinate{x, y} : Coordinate{0, 0}};
					const auto down_loc{down ? Coordinate{x, y} : Coordinate{0, 0}};
					Elevator elevator{up, up_loc, down, down_loc, std::stoi(data.at(4)), std::stoi(data.at(5))};
					_tiles.at(Coordinate{x, y}).set_elevator(elevator);
					if (up)
						_tiles.at(Coordinate{x, y}).set(Enums::Tile::Features::ELEVATOR_UP);
					if (down)
						_tiles.at(Coordinate{x, y}).set(Enums::Tile::Features::ELEVATOR_DOWN);
				} else if (data.at(1) == "EVENT") {
					const auto &what{data.at(2)};
					const auto event{_map_event_types(what)};
					_tiles.at(Coordinate{x, y}).set(event);
				}
			}
		}
	}

	return true;
}

auto Sorcery::Level::_map_event_types(const std::string &string) const -> std::optional<Enums::Map::Event> {

	if (_event_mappings.contains(string))
		return _event_mappings.at(string);

	return std::nullopt;
}

auto Sorcery::Level::_load_markers(const Json::Value row_data) -> bool {

	for (auto j = 0u; j < row_data.size(); j++) {

		// Get the top level data items
		auto tile_data{row_data[j]["tdata"]};
		const auto start{static_cast<int>(row_data[j]["start"].asInt())};
		const auto absolute_x{static_cast<int>(_bottom_left.x + start)};
		const auto absolute_y{static_cast<int>(_bottom_left.y)};
		const auto current_y{static_cast<int>(row_data[j]["y"].asInt())};
		auto x{0};
		auto y{current_y + absolute_y};

		// First pass through - build the tiles needed
		for (auto i = 0u; i < tile_data.size(); i++) {

			// For each cell
			x = absolute_x + i;
			auto tile{tile_data[i]};

			auto darkness{std::invoke([&] {
				if (tile.isMember("d"))
					return static_cast<std::string>(tile["d"].asString()) == "1";
				else
					return false;
			})};
			auto marker{std::invoke([&] {
				if (tile.isMember("m"))
					return static_cast<unsigned int>(tile["m"].asUInt());
				else
					return 0u;
			})};
			auto terrain{std::invoke([&] {
				if (tile.isMember("t"))
					return static_cast<unsigned int>(tile["t"].asUInt());
				else
					return 0u;
			})};

			_update_tile_markers(Coordinate{x, y}, darkness, marker, terrain);

			// Grid Cartographer red field indicates a room square
			if (tile.isMember("fx") && tile["fx"].asString().contains('r'))
				_tiles.at(Coordinate{x, y}).set(Enums::Tile::Properties::ROOM);
		}
	}

	return true;
}

auto Sorcery::Level::is_room(const Coordinate loc) const -> bool {

	return _tiles.at(loc).is(Enums::Tile::Properties::ROOM);
}

auto Sorcery::Level::_set_complicated_walls(const Json::Value row_data) -> bool {

	for (auto j = 0u; j < row_data.size(); j++) {

		// Get the top level data items
		auto tile_data{row_data[j]["tdata"]};
		const auto start{static_cast<int>(row_data[j]["start"].asInt())};
		const auto absolute_x{static_cast<int>(_bottom_left.x + start)};
		const auto absolute_y{static_cast<int>(_bottom_left.y)};
		const auto current_y{static_cast<int>(row_data[j]["y"].asInt())};
		auto x{0};
		auto y{current_y + absolute_y};

		// First pass through - build the tiles needed
		for (auto i = 0u; i < tile_data.size(); i++) {

			// For each cell
			x = absolute_x + i;
			auto tile{tile_data[i]};

			// Get the bottom and right walls and cell properties
			auto south_wall{std::invoke([&] {
				if (tile.isMember("b"))
					return static_cast<unsigned int>(tile["b"].asUInt());
				else
					return 0u;
			})};
			auto east_wall{std::invoke([&] {
				if (tile.isMember("r"))
					return static_cast<unsigned int>(tile["r"].asUInt());
				else
					return 0u;
			})};

			_fill_in_complicated_walls(Coordinate{x, y}, south_wall, east_wall);
		}
	}

	return true;
}

auto Sorcery::Level::_load_simple_walls(const Json::Value row_data) -> bool {

	for (auto j = 0u; j < row_data.size(); j++) {

		// Get the top level data items
		auto tile_data{row_data[j]["tdata"]};
		const auto start{static_cast<int>(row_data[j]["start"].asInt())};
		const auto absolute_x{static_cast<int>(_bottom_left.x + start)};
		const auto absolute_y{static_cast<int>(_bottom_left.y)};
		const auto current_y{static_cast<int>(row_data[j]["y"].asInt())};
		auto x{0};
		auto y{current_y + absolute_y};

		// First pass through - build the tiles needed
		for (auto i = 0u; i < tile_data.size(); i++) {

			// For each cell
			x = absolute_x + i;
			auto tile{tile_data[i]};

			// Get the bottom and right walls and cell properties
			auto south_wall{std::invoke([&] {
				if (tile.isMember("b"))
					return static_cast<unsigned int>(tile["b"].asUInt());
				else
					return 0u;
			})};
			auto east_wall{std::invoke([&] {
				if (tile.isMember("r"))
					return static_cast<unsigned int>(tile["r"].asUInt());
				else
					return 0u;
			})};

			_update_tile_walls_simple(Coordinate{x, y}, south_wall, east_wall);
		}
	}

	return true;
}

// Since Grid Cartographer only defines s/e walls in our format, we do two
// updates, first with the tile in question, and then from the adjacent tile
// on another pass - but for now only update simple walls
auto Sorcery::Level::_update_tile_walls_simple(const Coordinate location, const unsigned int south_wall,
											   const unsigned int east_wall) -> void {

	auto south_edge{_convert_edge_se(south_wall)};
	auto east_edge{_convert_edge_se(east_wall)};

	auto &tile{_tiles.at(location)};
	tile.set(Enums::Map::Direction::SOUTH, south_edge.value());
	tile.set(Enums::Map::Direction::EAST, east_edge.value());
}

// Check for single normal walls and double them as we are using dual walls
// so for each side, check if its a normal wall/door and if the other side
// is empty then give the other side the same wall/door
auto Sorcery::Level::_fill_in_simple_walls() -> bool {

	// Use the Wrapping "View" to guarantee tiles exist
	for (auto y = wrap_bottom_left().y; y <= wrap_top_right().y; y++)
		for (auto x = wrap_bottom_left().x; x <= wrap_top_right().x; x++)
			_set_other_simple_edges(Coordinate{x, y});

	return true;
}

auto Sorcery::Level::_set_other_simple_edges(const Coordinate location) -> void {

	using enum Enums::Map::Direction;
	using enum Enums::Tile::Edge;

	auto &tile{_tiles.at(location)};

	const auto fill_if_missing = [&](const Enums::Map::Direction direction, const Enums::Map::Direction opposite,
									 const Coordinate adjacent) -> void {
		if (tile.wall(direction) != NO_EDGE)
			return;

		const auto edge{_tiles.at(adjacent).wall(opposite)};

		if (edge != NO_EDGE)
			tile.set(direction, edge);
	};

	fill_if_missing(NORTH, SOUTH, Coordinate{location.x, get_delta_y(location.y, 1)});

	fill_if_missing(SOUTH, NORTH, Coordinate{location.x, get_delta_y(location.y, -1)});

	fill_if_missing(EAST, WEST, Coordinate{get_delta_x(location.x, 1), location.y});

	fill_if_missing(WEST, EAST, Coordinate{get_delta_x(location.x, -1), location.y});
}

auto Sorcery::Level::name() const -> std::string {

	return _depth < 0 ? std::format("{} B{}F", _dungeon, std::abs(_depth))
					  : std::format("{} {}F", _dungeon, std::abs(_depth));
}

auto Sorcery::Level::_add_tile(const Coordinate location) -> void {

	Tile tile{location};
	_tiles[location] = tile;
}

auto Sorcery::Level::_update_tile_markers(const Coordinate location, const bool darkness, const unsigned int marker,
										  [[maybe_unused]] const unsigned int terrain) -> void {

	// https://docs.gridcartographer.com/ref/table/marker
	auto &tile{_tiles.at(location)};

	if (darkness)
		tile.set(Enums::Tile::Properties::DARKNESS);
	switch (marker) {
		using enum Enums::Tile::Features;
	case 1:
		tile.set(STAIRS_UP);
		break;
	case 2:
		tile.set(STAIRS_DOWN);
		break;
	case 4:
		tile.set(TELEPORT_FROM);
		break;
	case 5:
		tile.set(TELEPORT_TO);
		break;
	case 7:
		tile.set(PIT);
		break;
	case 10:
		tile.set(PORTAL);
		break;
	case 11:
		tile.set(SPINNER);
		break;
	case 21:
		tile.set(ELEVATOR);
		break;
	case 25:
		tile.set(MESSAGE);
		break;
	case 26:
		tile.set(LADDER_UP);
		break;
	case 27:
		tile.set(LADDER_DOWN);
		break;
	case 50:
		tile.set(CHUTE);
		break;
	case 108:
		tile.set(NOTICE);
		break;

	default:
		break;
	}

	switch (terrain) {
		using enum Enums::Tile::Properties;
	case 34:
		tile.set(ANTIMAGIC);
		break;
	case 35:
		tile.set(ROCK);
		tile.reset(WALKABLE);
		break;
	default:
		break;
	}
}

auto Sorcery::Level::elevator_at(const Coordinate loc) -> bool {

	const auto &tile{_tiles.at(loc)};
	return tile.has(Enums::Tile::Features::ELEVATOR);
}

auto Sorcery::Level::stairs_at(const Coordinate loc) -> bool {

	const auto &tile{_tiles.at(loc)};
	using enum Enums::Tile::Features;
	return ((tile.has(LADDER_UP)) || (tile.has(LADDER_DOWN)) || (tile.has(STAIRS_UP)) || (tile.has(STAIRS_DOWN)));
}

auto Sorcery::Level::_fill_in_complicated_walls(const Coordinate location, const unsigned int south_wall,
												const unsigned int east_wall) -> void {

	// OK, so this is a bit complicated due to GC only storing one set of
	// walls per tile - we have to back fill in complicated walls (walls
	// that differ on each side)

	// Fortunately, the only walls that we need to worry about are:
	//
	// ONE_WAY_DOOR, HIDDEN_DOOR, ONE_WAY_WALL - in both direction
	//
	// We need to not only handle the walls in question but set the
	// correspinding walls on adjacent tiles as needed

	// https://docs.gridcartographer.com/ref/table/edge
	auto &tile{_tiles.at(location)};

	// Do South/North Walls
	auto &adj_south{_tiles.at(Coordinate{location.x, get_delta_y(location.y, -1)})};

	switch (south_wall) {
		using enum Enums::Tile::Edge;
		using enum Enums::Map::Direction;
	case 5:
		// One-way door (exiting left or up)

		// Set south wall of current tile to wall
		// Set north wall of adjacent tile to One-way door
		tile.set(SOUTH, WALL);
		adj_south.set(NORTH, ONE_WAY_DOOR);
		break;
	case 6:
		// One-way hidden door (exiting left or up)

		// Set south wall of current tile to wall
		// Set north wall of adjacent tile to One-way hidden door
		tile.set(SOUTH, WALL);
		adj_south.set(NORTH, ONE_WAY_HIDDEN_DOOR);
		break;
	case 7:
		// One-way wall (exiting left or up)

		// Set south wall of current tile to wall
		// Set north wall of adjacent tile to One-way wall
		tile.set(SOUTH, WALL);
		adj_south.set(NORTH, ONE_WAY_WALL);
		break;

	case 8:
		// One-way door (exiting right or down)

		// Set south wall of current tile to One-way door
		// Set north wall of adjacent tile to wall
		tile.set(SOUTH, ONE_WAY_DOOR);
		adj_south.set(NORTH, WALL);
		break;
	case 9:
		// One-way hidden door (exiting right or down)

		// Set south wall of current tile to One-way hidden door
		// Set north wall of adjacent tile to wall
		tile.set(SOUTH, ONE_WAY_HIDDEN_DOOR);
		adj_south.set(NORTH, WALL);
		break;
	case 10:
		// One-way wall (exiting right or down)

		// Set south wall of current tile to One-way wall
		// Set north wall of adjacent tile to wall
		tile.set(SOUTH, ONE_WAY_WALL);
		adj_south.set(NORTH, WALL);
		break;
	default:
		break;
	}

	// Do East/West Walls
	auto &adj_east{_tiles.at(Coordinate{get_delta_x(location.x, 1), location.y})};

	switch (east_wall) {
		using enum Enums::Tile::Edge;
		using enum Enums::Map::Direction;
	case 5:
		// One-way door (exiting left or up)

		// Set east wall of current tile to wall
		// Set west wall of adjacent tile to One-way door
		tile.set(EAST, WALL);
		adj_east.set(WEST, ONE_WAY_DOOR);
		break;
	case 6:
		// One-way hidden door (exiting left or up)

		// Set east wall of current tile to wall
		// Set west wall of adjacent tile to One-way hidden door
		tile.set(EAST, WALL);
		adj_east.set(WEST, ONE_WAY_HIDDEN_DOOR);
		break;
	case 7:
		// One-way wall (exiting left or up)

		// Set east wall of current tile to wall
		// Set west wall of adjacent tile to One-way wall
		tile.set(EAST, WALL);
		adj_east.set(WEST, ONE_WAY_WALL);
		break;

	case 8:
		// One-way door (exiting right or down)

		// Set east wall of current tile to One-way door
		// Set west wall of adjacent tile to wall
		tile.set(EAST, ONE_WAY_DOOR);
		adj_east.set(WEST, WALL);
		break;
	case 9:
		// One-way hidden door (exiting right or down)

		// Set east wall of current tile to One-way hidden door
		// Set west wall of adjacent tile to wall
		tile.set(EAST, ONE_WAY_HIDDEN_DOOR);
		adj_east.set(WEST, WALL);
		break;
	case 10:
		// One-way wall (exiting right or down)

		// Set east wall of current tile to One-way wall
		// Set west wall of adjacent tile to wall
		tile.set(EAST, ONE_WAY_WALL);
		adj_east.set(WEST, WALL);
		break;
	default:
		break;
	}
}

// Due to the way GC defines levels, we need to handle different edges
// differently so this is the inner function - this only works for simple
// non-directional wall-types - the complicated walls we handle later
auto Sorcery::Level::_convert_edge_simple(const unsigned int wall) const -> std::optional<Enums::Tile::Edge> {

	std::optional<Enums::Tile::Edge> edge{std::nullopt};
	switch (wall) { // NOLINT(clang-diagnostic-switch)
		using enum Enums::Tile::Edge;
	case 0:
		edge = NO_EDGE;
		break;
	case 1:
		edge = WALL;
		break;
	case 2:
		[[fallthrough]];
	case 12:
		[[fallthrough]];
	case 33:
		edge = UNLOCKED_DOOR;
		break;
	case 3:
		edge = LOCKED_DOOR;
		break;
	case 4:
		edge = HIDDEN_DOOR;
		break;
	case 13:
		edge = SECRET_WALL;
		break;
	case 29:
		edge = SECRET_DOOR;
		break;
	default:
		break;
	}

	return edge;
}

auto Sorcery::Level::_convert_edge_se(const unsigned int wall) const -> std::optional<Enums::Tile::Edge> {

	std::optional<Enums::Tile::Edge> standard_edge{_convert_edge_simple(wall)};
	return standard_edge.value_or(Enums::Tile::Edge::NO_EDGE);
}

// Only populate walls that we need to populate at this point - those ones
// that have some meaning for N or W (i.e. types 5/6/7)
auto Sorcery::Level::_convert_edge_nw(const unsigned int wall) const -> std::optional<Enums::Tile::Edge> {

	std::optional<Enums::Tile::Edge> edge{std::nullopt};
	switch (wall) { // NOLINT(clang-diagnostic-switch)
		using enum Enums::Tile::Edge;
	case 5:
		edge = ONE_WAY_DOOR;
		break;
	case 6:
		edge = HIDDEN_DOOR;
		break;
	case 7:
		edge = ONE_WAY_WALL;
		break;
	default:
		break;
	}

	return edge;
}

auto Sorcery::Level::at(const int x, const int y) const -> const Tile & {

	return _tiles.at(Coordinate{x, y});
}

auto Sorcery::Level::_identify_rooms() -> void {

	using Direction = Enums::Map::Direction;
	using Edge = Enums::Tile::Edge;

	constexpr std::array<std::pair<Direction, Direction>, 4> directions{{
		{Direction::NORTH, Direction::SOUTH},
		{Direction::SOUTH, Direction::NORTH},
		{Direction::EAST, Direction::WEST},
		{Direction::WEST, Direction::EAST},
	}};

	_room_ids.clear();
	_rooms.clear();

	const auto first{wrap_bottom_left()};
	const auto last{wrap_top_right()};

	// Scan the playable area, bottom-left to top-right.
	for (auto y{first.y}; y <= last.y; ++y) {
		for (auto x{first.x}; x <= last.x; ++x) {

			const Coordinate start{x, y};

			// Ignore corridors and previously identified room squares.
			if (!is_room(start) || _room_ids.contains(start))
				continue;

			// Create a new room.
			const auto room_id{_rooms.size()};

			_rooms.emplace_back();

			std::vector<Coordinate> pending{start};
			_room_ids.emplace(start, room_id);

			// Iterative flood-fill.
			while (!pending.empty()) {

				const auto current{pending.back()};
				pending.pop_back();

				_rooms[room_id].push_back(current);

				const auto &tile{at(current)};

				for (const auto &[direction, opposite] : directions) {

					// Walls and doors always separate rooms.
					if (tile.wall(direction) != Edge::NO_EDGE)
						continue;

					// Level::at() already handles map wrapping.
					const auto &adjacent{at(current, direction, 0, 1)};

					const auto next{adjacent.loc()};

					// The neighbouring square must also be a room.
					if (!adjacent.is(Enums::Tile::Properties::ROOM))
						continue;

					// Check the opposite edge for asymmetric geometry.
					if (adjacent.wall(opposite) != Edge::NO_EDGE)
						continue;

					// Avoid processing the same square twice.
					if (_room_ids.contains(next))
						continue;

					_room_ids.emplace(next, room_id);
					pending.push_back(next);
				}
			}
		}
	}
}

auto Sorcery::Level::room_at(const Coordinate loc) const -> std::optional<std::size_t> {

	const auto it{_room_ids.find(loc)};

	if (it == _room_ids.end())
		return std::nullopt;

	return it->second;
}

auto Sorcery::Level::room_count() const -> std::size_t {

	return _rooms.size();
}