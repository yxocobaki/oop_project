#pragma once

#include "Ability.h"

class Robot;

class Heal : public Ability {
public:
	explicit Heal(Robot& owner);

	int energy_cost() const override { return kEnergyCost; }
	bool needs_target() const override { return false; }
	bool apply(std::optional<Position> target) override;
	void upgrade() override { heal_amount_ += kHealAmountPerUpgrade; }
	std::string description() const override;

private:
	static constexpr int kEnergyCost = 20;
	static constexpr int kBaseHealAmount = 30;
	static constexpr int kHealAmountPerUpgrade = 10;

	Robot& owner_;
	int heal_amount_ = kBaseHealAmount;
};