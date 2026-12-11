#include "FactoryStorage.h"

#include <utility>

std::size_t FactoryStorage::find_index_or_end(Position position) const {
    for(std::size_t i = 0; i < factories_.size(); ++i){
        if(factories_[i].occupies(position) && !factories_[i].is_destroyed()){
            return i;
        }
    }
    return factories_.size();
}

void FactoryStorage::add_factory(RobotFactory factory) {
    factories_.push_back(std::move(factory));
}

RobotFactory* FactoryStorage::factory_at(Position position) {
    std::size_t index = find_index_or_end(position);
    if(index == factories_.size()){
        return nullptr;
    }
    return &factories_[index];
}

bool FactoryStorage::has_factory_at(Position position) const {
    return find_index_or_end(position) != factories_.size();
}

bool FactoryStorage::has_alive() const {
    for(const RobotFactory& factory : factories_){
        if(!factory.is_destroyed()){
            return true;
        }
    }
    return false;
}

void FactoryStorage::update_all(const Field& field, RobotStorage& robot_storage, int spawned_robot_rank){
	for(RobotFactory& factory : factories_){
		factory.update(field, robot_storage, *this, spawned_robot_rank);
	}
}