#pragma once

#include "Level.h"
#include "Difficulty.h"

#include <cstddef>
#include <stdexcept>

template<std::size_t LevelCount>
class RandomLevelGenerator {
public:
	bool has_level(std::size_t level_number) const {
		return level_number > 0 && (LevelCount == 0 || level_number <= LevelCount);
	}

	Level generate(std::size_t level_number, unsigned int seed,
		Difficulty difficulty = Difficulty::Easy) const;
};

template<>
Level RandomLevelGenerator<0>::generate(std::size_t level_number, unsigned int seed,
	Difficulty difficulty) const;

template<std::size_t LevelCount>
Level RandomLevelGenerator<LevelCount>::generate(std::size_t level_number, unsigned int seed,
	Difficulty difficulty) const
{
	if(!has_level(level_number)){
		throw std::out_of_range("Уровня с таким номером нет");
	}

	return RandomLevelGenerator<0>{}.generate(level_number, seed, difficulty);
}