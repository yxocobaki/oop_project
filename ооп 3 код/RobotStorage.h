#pragma once

#include "Robot.h"
#include "Position.h"

#include <memory>
#include <vector>

class RobotStorage {
public:
    bool place_robot(std::unique_ptr<Robot> robot, Position position);
    void remove_robot(const Robot* robot);
    void move_robot(const Robot* robot, Position new_position);
    void swap_robots(const Robot* robot, RobotStorage& other, const Robot* other_robot);

    Robot* robot_at(Position position) const;
    Position position_of(const Robot* robot) const;
    bool contains(const Robot* robot) const;
    std::vector<Robot*> all_robots() const;
private:
    struct RobotPositionPair{
        std::unique_ptr<Robot> robot;
        Position position;
    };
    std::vector<RobotPositionPair> pairs_;
    std::size_t find_index(const Robot* robot) const;
    std::size_t find_index_or_end(const Robot* robot) const;
};