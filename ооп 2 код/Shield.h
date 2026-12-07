#pragma once

#include "Status.h"

class Shield : public Status {
public:
	explicit Shield(int blocked_damage);

	int absorb_damage(int damage);
	bool try_merge(const Status& other) override;
	bool is_expired() const override { return is_broken_; }
	std::string description() const override;
	std::unique_ptr<Status> clone() const override { return std::make_unique<Shield>(*this); }

private:
	static constexpr int kMaxBlockedDamage = 20;

	int blocked_damage_;
	bool is_broken_ = false;
};