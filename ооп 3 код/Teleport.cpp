#include "Teleport.h"
#include "FactoryStorage.h"
#include "Field.h"
#include "Robot.h"
#include "RobotStorage.h"

#include <algorithm>

Teleport::Teleport(Robot& owner, const Field& field, RobotStorage& robot_storage, const FactoryStorage& factory_storage)
	: owner_(owner), 
    field_(field), 
    robot_storage_(robot_storage), 
    factory_storage_(factory_storage) 
{}

bool Teleport::apply(std::optional<Position> target){
	if(!target || !field_.is_inside(*target) || !field_.is_visible(robot_storage_.position_of(&owner_), *target, kRadius)){
		return false;
	}
	if(!field_.get_cell(*target).is_passable() || robot_storage_.robot_at(*target) != nullptr || factory_storage_.has_factory_at(*target)){
		return false;
	}
	robot_storage_.move_robot(&owner_, *target);
	return true;
}

void Teleport::upgrade(){
	energy_cost_ = std::max(kMinEnergyCost, energy_cost_ - kEnergyCostPerUpgrade);
	++upgrade_count_;
}

std::string Teleport::description() const {
    return "Телепортация (радиус: " + std::to_string(kRadius) + ", энергия: " + std::to_string(energy_cost_) + ")";
}