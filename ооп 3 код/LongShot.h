#pragma once

#include "Ability.h"

class Robot;
class Field;
class RobotStorage;

class LongShot : public Ability {
public:
	LongShot(Robot& owner, const Field& field, const RobotStorage& robot_storage);

	AbilityType type() const override { return AbilityType::LongShot; }
	int energy_cost() const override { return kEnergyCost; }
	bool needs_target() const override { return true; }
	bool apply(std::optional<Position> target) override;
	
	std::string description() const override;

private:
	static constexpr int kEnergyCost = 20;
	static constexpr int kRadius = 3;
	static constexpr int kBaseDamage = 25;
	static constexpr int kDamagePerUpgrade = 10;
	static constexpr int kBurningDuration = 3;
	
	void upgrade() override { damage_ += kDamagePerUpgrade; }
	int upgrade_count() const override { return (damage_ - kBaseDamage) / kDamagePerUpgrade; }

	Robot& owner_;
	const Field& field_;
	const RobotStorage& robot_storage_;
	int damage_ = kBaseDamage;
};