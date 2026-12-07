#pragma once

#include "Position.h"

#include <optional>
#include <string>

class Ability {
public:
	virtual ~Ability() = default;

	virtual int energy_cost() const = 0;
	virtual bool needs_target() const = 0;
	virtual bool apply(std::optional<Position> target) = 0;
	virtual void upgrade() = 0;
	virtual std::string description() const = 0;
};