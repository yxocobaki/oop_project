#include "RobotFactory.h"
#include "Robot.h"
#include "FactoryStorage.h"

#include <memory>
#include <stdexcept>
#include <utility>

int RobotFactory::require_positive_interval(int interval) {
    if(interval <= 0){
        throw std::invalid_argument("Интервал создания врагов должен быть больше 0");
    }
    return interval;
}

int RobotFactory::require_positive_health(int health) {
    if(health <= 0){
        throw std::invalid_argument("Здоровье завода должно быть больше 0");
    }
    return health;
}

bool RobotFactory::occupies(Position position) const {
    return position.x >= top_left_cell_.x && position.x < top_left_cell_.x + kSize && position.y >= top_left_cell_.y && position.y < top_left_cell_.y + kSize;
}

void RobotFactory::update(const Field& field, RobotStorage& robot_storage, const FactoryStorage& factory_storage, int spawned_robot_rank) {
    if(is_destroyed()){
        return;
    }
    round_counter_++;
    if(round_counter_ < spawn_interval_) {
        return;
    }
    round_counter_ = 0;
    std::optional<Position> spawn_position = find_free_adjacent_cell(field, robot_storage, factory_storage);
    if(spawn_position.has_value()) {
        robot_storage.place_robot(std::make_unique<Robot>(spawned_robot_rank, RobotType::Enemy), *spawn_position);
    }
}

std::optional<Position> RobotFactory::find_free_adjacent_cell(const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage) const {
    for(int y = top_left_cell_.y - 1; y <= top_left_cell_.y + kSize; ++y){
        for(int x = top_left_cell_.x - 1; x <= top_left_cell_.x + kSize; ++x){
            Position position{x, y};
			if(factory_storage.has_factory_at(position)){
				continue;
			}
            if(field.is_inside(position) && field.get_cell(position).is_passable()
               && robot_storage.robot_at(position) == nullptr){
                return position;
            }
        }
    }
    return std::nullopt;
}

RobotFactory::RobotFactory(Position top_left_cell, int spawn_interval, int health, int round_counter)
	: top_left_cell_(top_left_cell),
	spawn_interval_(require_positive_interval(spawn_interval)),
	round_counter_(round_counter),
	health_(require_positive_health(health))
{
	if(round_counter_ < 0 || round_counter_ >= spawn_interval_){
		throw std::invalid_argument("Некорректный счётчик раундов завода");
	}
}