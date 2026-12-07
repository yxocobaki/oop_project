#pragma once

#include "Ability.h"

class Robot;
class Field;
class RobotStorage;

class RoundStrike : public Ability {
public:
	RoundStrike(Robot& owner, const Field& field, const RobotStorage& robot_storage);

	int energy_cost() const override { return kEnergyCost; }
	bool needs_target() const override { return false; }
	bool apply(std::optional<Position> target) override;
	void upgrade() override { radius_ += kRadiusPerUpgrade; }
	std::string description() const override;

private:
	static constexpr int kEnergyCost = 25;
	static constexpr int kBaseRadius = 1;
	static constexpr int kRadiusPerUpgrade = 1;

	Robot& owner_;
	const Field& field_;
	const RobotStorage& robot_storage_;
	int radius_ = kBaseRadius;
};