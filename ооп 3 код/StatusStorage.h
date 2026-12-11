#pragma once

#include "Status.h"

#include <memory>
#include <vector>
#include <cstddef>

class Robot;

class StatusStorage {
public:
	void add(std::unique_ptr<Status> status, Robot& owner);
	void clear() { statuses_.clear(); }
	bool blocks_movement() const;
	bool intercept_ability();
	int absorb_damage(int damage);
	int modify_attack(int attack) const;
	void on_turn_end(Robot& robot);

	std::size_t size() const { return statuses_.size(); }
	const Status& status(std::size_t index) const { return *statuses_.at(index); }
	std::string description() const;

private:
	void remove_expired();

	std::vector<std::unique_ptr<Status>> statuses_;
};