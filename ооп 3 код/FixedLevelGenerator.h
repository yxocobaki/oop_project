#pragma once

#include "Level.h"
#include "Difficulty.h"

#include <cstddef>
#include <iosfwd>
#include <string>
#include <vector>

class FixedLevelGenerator {
public:
	explicit FixedLevelGenerator(std::vector<std::string> paths);

	bool has_level(std::size_t level_number) const;
	Level generate(std::size_t level_number, unsigned int seed, Difficulty difficulty = Difficulty::Easy) const;

private:
	Field read_field(std::istream& input, unsigned int seed) const;
	void read_factory(std::istream& input, Position position, const Field& field, const RobotStorage& robots, FactoryStorage& factories) const;

	std::vector<std::string> paths_;
};