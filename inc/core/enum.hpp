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

#include "common/windows.hpp"
#include <algorithm>
#include <chrono>

namespace Sorcery::Enums {

enum class Screen {
	NONE = 0,

	SPLASH,

	MAINMENU,
	OPTIONS,
	LICENSE,
	COMPENDIUM,
	ATLAS,
	BESTIARY,
	MUSEUM,
	SPELLBOOK,
	CASTLE,
	EDGEOFTOWN,
	TAVERN,
	INN,
	TEMPLE,
	SHOP,
	TRAINING,
	RESTART,
	ADD,
	REMOVE,

	ENGINE,
	INSPECT,
	REORDER,
	AUTOMAP,
	GRAVEYARD,
	VICTORY,
	CHEST,

	STAY,
	CHOOSE,
	RECOVERY,
	LEVELUP,
	NOLEVELUP,
	PAY,
	HEAL,
	RESULTS,
	STORE,
	BUY,
	SELL,
	IDENTIFY,
	UNCURSE,

	CREATE,
	ROSTER,
	SELECT,
	RETRAIN,
	EDIT,
	RECLASS,
	RENAME,
	LEGATE,
	RITE,
	DELETE,

	CREATE_NAME,
	CREATE_RACE,
	CREATE_ALIGNMENT,
	CREATE_CLASS,
	CREATE_CONFIRM,

	// Quicksaves store the current and previous screen numbers. Append new screens here.
	COMBAT,
};

enum class CharacterSlot {
	INSPECT,
	STAY,
	CHOOSE,
	HELP,
	RESTART,
	STORE,
	TITHE,
	PAY,
	EDIT,
	LEGATE,
	DELETE,
	TRAP
};

}
