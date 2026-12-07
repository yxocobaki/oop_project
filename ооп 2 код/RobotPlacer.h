#pragma once

#include "FactoryStorage.h"
#include "Field.h"
#include "Robot.h"
#include "RobotFactory.h"
#include "RobotStorage.h"

#include <random>
#include <vector>
#include <cstdlib>

class RobotPlacer {
public:
    explicit RobotPlacer(unsigned int seed);
    Robot* place(const Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage);

private:
    static constexpr int kEnemyDivisor = 15;
    static constexpr int kAllyDivisor = 25;
    static constexpr int kMinEnemyDistance = 3;
    static constexpr int kPlayerRank = 3;
    static constexpr int kAllyRank = 2;
    static constexpr int kEnemyRank = 1;
    static constexpr int kFactorySpawnInterval = 5;
    static constexpr int kFactoryHealth = 100;

    int number_of_enemies(int number_of_passable_cells) const { return std::max(number_of_passable_cells / kEnemyDivisor, 1); }
    int number_of_allies(int number_of_passable_cells) const { return number_of_passable_cells / kAllyDivisor; }
    bool is_far_enough(Position candidate, const std::vector<Position>& cells, std::size_t taken_count) const;
    bool can_place_factory(const Field& field, Position top_left, const std::vector<Position>& cells, std::size_t taken_count) const;
    std::mt19937 generator_;
};