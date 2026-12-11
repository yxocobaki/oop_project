#pragma once

#include "Position.h"
#include "Field.h"
#include "RobotStorage.h"
#include "RobotType.h"

#include <algorithm>
#include <optional>

class FactoryStorage;

class RobotFactory {
public:
    static constexpr int kSize = 2;

    RobotFactory(Position top_left_cell, int spawn_interval, int health, int round_counter = 0);

    bool occupies(Position position) const;
	void update(const Field& field, RobotStorage& robot_storage, const FactoryStorage& factory_storage, int spawned_robot_rank);
    void take_damage(int quantity) { health_ = std::max(0, health_ - quantity); }

    bool is_destroyed() const { return health_ <= 0; }
    int spawn_interval() const { return spawn_interval_; }
	int round_counter() const { return round_counter_; }
    RobotType team_type() const { return RobotType::Factory; }
    Position top_left_cell() const { return top_left_cell_; }
    int health() const { return health_; }

private:
    static int require_positive_interval(int interval);
    static int require_positive_health(int health);
    std::optional<Position> find_free_adjacent_cell(const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage) const;

    Position top_left_cell_;
    int spawn_interval_;
    int round_counter_;
    int health_;
    
};