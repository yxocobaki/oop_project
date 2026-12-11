#pragma once

#include "FactoryStorage.h"
#include "Field.h"
#include "RobotStorage.h"

class Level {
public:
	Level(Field field, RobotStorage robot_storage, FactoryStorage factory_storage, Robot* player);

	void carry_player_from(Level& previous, bool keep_statuses = false);

	Field& field() { return field_; }
	RobotStorage& robot_storage() { return robot_storage_; }
	FactoryStorage& factory_storage() { return factory_storage_; }
	Robot* player() { return robot_storage_.contains(player_) ? player_ : nullptr; }
    
	const Field& field() const { return field_; }
	const RobotStorage& robot_storage() const { return robot_storage_; }
	const FactoryStorage& factory_storage() const { return factory_storage_; }

private:
	Field field_;
	RobotStorage robot_storage_;
	FactoryStorage factory_storage_;
	Robot* player_;
};