#pragma once

#include "Ability.h"

#include <memory>

class Level;
class Robot;

class AbilityFactory {
public:
	explicit AbilityFactory(Level& level) : level_(level) {}

	std::unique_ptr<Ability> create(Robot& owner, AbilityType type, int upgrades = 0) const;

private:
	Level& level_;
};