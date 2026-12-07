#pragma once

#include "Direction.h"
#include "PlayerActionType.h"
#include "Position.h"

#include <string>

class InputReader {
public:
    bool read_action(PlayerActionType& action_type, Direction& direction);
    bool read_number(const std::string& prompt, int min_value, int max_value, int& result);
    bool read_position(int width, int height, Position& result);
};