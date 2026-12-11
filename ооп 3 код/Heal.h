#pragma once

#include "Ability.h"

class Robot;

class Heal : public Ability {
public:
	explicit Heal(Robot& owner);

	AbilityType type() const override { return AbilityType::Heal; }
	int energy_cost() const override { return kEnergyCost; }
	bool needs_target() const override { return false; }
	bool apply(std::optional<Position> target) override;
	
	std::string description() const override;

private:
	static constexpr int kEnergyCost = 20;
	static constexpr int kBaseHealAmount = 30;
	static constexpr int kHealAmountPerUpgrade = 10;

	void upgrade() override { heal_amount_ += kHealAmountPerUpgrade; }
	int upgrade_count() const override { return (heal_amount_ - kBaseHealAmount) / kHealAmountPerUpgrade; }

	Robot& owner_;
	int heal_amount_ = kBaseHealAmount;
};