#pragma once

#include "Status.h"

class Robot;

class Slow : public Status {
public:
	explicit Slow(int duration = 1);

	StatusType type() const override { return StatusType::Slow; }
	int state_value() const override { return remaining_turns_; }
	bool blocks_movement() const { return true; }
	void on_turn_end(Robot& robot);
	bool try_merge(const Status& other) override;
	bool is_expired() const override { return remaining_turns_ <= 0; }
	std::string description() const override;
	std::unique_ptr<Status> clone() const override { return std::make_unique<Slow>(*this); }

private:
	int remaining_turns_;
};