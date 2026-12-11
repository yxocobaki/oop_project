#pragma once

#include "Position.h"
#include "AbilityType.h"

#include <optional>
#include <string>

class Ability {
public:
	virtual ~Ability() = 0;

	virtual AbilityType type() const = 0;
	virtual int energy_cost() const = 0;
	virtual bool needs_target() const = 0;
	virtual bool apply(std::optional<Position> target) = 0;
	virtual std::string description() const = 0;
	virtual void upgrade() = 0;
	virtual int upgrade_count() const = 0;
};

inline Ability::~Ability() = default;