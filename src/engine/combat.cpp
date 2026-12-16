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
#include "core/context.hpp"
#include "core/debug.hpp"
#include "display/ui/ui.hpp"
#include <chrono>
#include <stdexcept>
#include <utility>

namespace {

// Module requires a Context reference; enforce the pointer contract first.
auto require_context(Sorcery::Context *ctx) -> Sorcery::Context & {

	if (!ctx)
		throw std::invalid_argument{"Combat requires a Context"};

	return *ctx;
}

} // namespace

Sorcery::Combat::Combat(Engine *engine, Context *ctx)
	: Module{require_context(ctx)},
	  _engine{engine} {

	if (!_engine)
		throw std::invalid_argument{"Combat requires an Engine"};
}

Sorcery::Combat::~Combat() = default;

// Placeholder lifecycle: real friendly/surprise/round logic will run here.
auto Sorcery::Combat::start(CombatRequest request) -> CombatOutcome {

	DEBUG_LOGF("Starting combat: origin={}, groups={}", std::to_underlying(request.origin),
			   request.encounter.groups().size());

	for (const auto &group : request.encounter.groups())
		DEBUG_LOGF("Combat group: monster type={}, count={}", std::to_underlying(group.type_id()),
				   group.monsters().size());

	_ctx.ui->queue_transient("An encounter!", std::chrono::seconds{2}, TransientWidth::FIT_TEXT,
							 TransientMode::UNTIL_EXPIRY);
	_ctx.ui->queue_transient("Combat placeholder: victory!", std::chrono::seconds{2}, TransientWidth::FIT_TEXT,
							 TransientMode::UNTIL_EXPIRY);

	// No XP or treasure until combat outcomes can select the actual rewards.
	return CombatOutcome{.result = CombatResult::VICTORY, .reward_id = std::nullopt, .gold_multiplier = 1};
}

auto Sorcery::Combat::stop() -> void {

	// No dedicated combat screen or resources to release yet.
}
