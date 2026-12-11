#include "RobotStorage.h"

#include <memory>
#include <stdexcept>
#include <utility>

Robot* RobotStorage::robot_at(Position position) const {
    for(const RobotPositionPair& pair : pairs_){
        if(pair.position == position){
            return pair.robot.get();
        }
    }
    return nullptr;
}

bool RobotStorage::place_robot(std::unique_ptr<Robot> robot, Position position) {
    if(robot == nullptr){
        throw std::invalid_argument("Передан неверый указатель");
    }
    
    if(robot_at(position) != nullptr){
        return false;
    }
    pairs_.push_back({std::move(robot), position});
    return true;
    
}

std::size_t RobotStorage::find_index(const Robot* robot) const {
    std::size_t index = find_index_or_end(robot);
    if(index == pairs_.size()){
        throw std::invalid_argument("Робот не существует");
    }
    return index;
}

std::size_t RobotStorage::find_index_or_end(const Robot* robot) const {
    for(std::size_t i = 0; i < pairs_.size(); ++i) {
        if(pairs_[i].robot.get() == robot){
            return i;
        }
    }
    return pairs_.size();
}

Position RobotStorage::position_of(const Robot* robot) const {
    return pairs_[find_index(robot)].position;
}

void RobotStorage::remove_robot(const Robot* robot){
    pairs_.erase(pairs_.begin() + find_index(robot));
}

void RobotStorage::move_robot(const Robot* robot, Position new_position){
    if(robot_at(new_position) != nullptr && robot_at(new_position) != robot){
        throw std::invalid_argument("Клетка уже занята");
    }
    pairs_[find_index(robot)].position = new_position;
}

bool RobotStorage::contains(const Robot* robot) const {
    return find_index_or_end(robot) != pairs_.size();
}

std::vector<Robot*> RobotStorage::all_robots() const {
    std::vector<Robot*> result;
    for(const RobotPositionPair& pair : pairs_){
        result.push_back(pair.robot.get());
    }
    return result;
}

void RobotStorage::swap_robots(const Robot* robot, RobotStorage& other, const Robot* other_robot){
	RobotPositionPair& current = pairs_[find_index(robot)];
	RobotPositionPair& replacement = other.pairs_[other.find_index(other_robot)];
	current.robot.swap(replacement.robot);
}