#pragma once

#include "Status.h"

class Robot;

class Burning : public Status {
public:
	explicit Burning(int duration);

	StatusType type() const override { return StatusType::Burning; }
	int state_value() const override { return remaining_turns_; }
	void on_turn_end(Robot& robot);
	bool try_merge(const Status& other) override;
	bool is_expired() const override { return remaining_turns_ <= 0; }
	std::string description() const override;
	std::unique_ptr<Status> clone() const override { return std::make_unique<Burning>(*this); }

private:
	static constexpr int kDamagePerTurn = 5;

	int remaining_turns_;
};