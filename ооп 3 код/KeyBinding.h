#pragma once

#include "PlayerCommand.h"

#include <string_view>

struct KeyBinding {
	std::string_view name;
	std::string_view label;
	char key;
	PlayerCommand command;
};