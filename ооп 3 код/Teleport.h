#pragma once

#include "Ability.h"

class Robot;
class Field;
class RobotStorage;
class FactoryStorage;

class Teleport : public Ability {
public:
	Teleport(Robot& owner, const Field& field, RobotStorage& robot_storage, const FactoryStorage& factory_storage);

	AbilityType type() const override { return AbilityType::Teleport; }
	int energy_cost() const override { return energy_cost_; }
	bool needs_target() const override { return true; }
	bool apply(std::optional<Position> target) override;
	
	std::string description() const override;

private:
	static constexpr int kRadius = 5;
	static constexpr int kBaseEnergyCost = 30;
	static constexpr int kEnergyCostPerUpgrade = 5;
	static constexpr int kMinEnergyCost = 10;
	
	void upgrade() override;
	int upgrade_count() const override { return upgrade_count_; }

	Robot& owner_;
	const Field& field_;
	RobotStorage& robot_storage_;
	const FactoryStorage& factory_storage_;
	int energy_cost_ = kBaseEnergyCost;
	int upgrade_count_ = 0;
};