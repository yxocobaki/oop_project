#pragma once

#include "GameMode.h"
#include "Level.h"
#include "Difficulty.h"
#include "GameModifier.h"

#include <cstddef>
#include <memory>
#include <random>
#include <vector>

struct SavedGame {
	GameMode mode;
	std::size_t level_number;
	unsigned int seed;
	std::unique_ptr<Level> level;
	std::mt19937 session_engine;
	Difficulty difficulty = Difficulty::Easy;
	std::vector<GameModifier> modifiers;
	bool ability_used_this_turn = false;
};