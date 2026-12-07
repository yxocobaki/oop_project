#pragma once

#include "Status.h"

#include <memory>
#include <vector>

class Robot;

class StatusStorage {
public:
	void add(std::unique_ptr<Status> status, Robot& owner);
	bool blocks_movement() const;
	bool intercept_ability();
	int absorb_damage(int damage);
	int modify_attack(int attack) const;
	void on_turn_end(Robot& robot);
	std::string description() const;

private:
	void remove_expired();

	std::vector<std::unique_ptr<Status>> statuses_;
};