#pragma once

#include "Status.h"

class Overload : public Status {
public:
	bool intercept_ability();
	bool try_merge(const Status& other) override;
	bool is_expired() const override { return is_triggered_; }
	std::string description() const override { return "Перегрузка"; }
	std::unique_ptr<Status> clone() const override { return std::make_unique<Overload>(*this); }

private:
	bool is_triggered_ = false;
};