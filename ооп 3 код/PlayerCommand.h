#pragma once

#include "Direction.h"
#include "PlayerActionType.h"
#include "Position.h"

#include <cstddef>
#include <optional>

struct PlayerCommand {
    PlayerActionType type = PlayerActionType::Invalid;
    Direction direction = Direction::Up;
    std::size_t index = 0;
	std::optional<Position> target = std::nullopt;
};