#pragma once

#include "Status.h"

class Robot;

class AttackBooster : public Status {
public:
	explicit AttackBooster(int duration);

	StatusType type() const override { return StatusType::AttackBooster; }
	int state_value() const override { return remaining_turns_; }
	int modify_attack(int attack) const { return attack + kAttackBonus; }
	void on_turn_end(Robot&) { remaining_turns_--; }
	bool try_merge(const Status& other) override;
	bool is_expired() const override { return remaining_turns_ <= 0; }
	std::unique_ptr<Status> clone() const override { return std::make_unique<AttackBooster>(*this); }
	std::string description() const override;

private:
	static constexpr int kAttackBonus = 15;

	int remaining_turns_;
};