#include "LongShot.h"
#include "Field.h"
#include "Robot.h"
#include "RobotStorage.h"
#include "Burning.h"

#include <memory>

LongShot::LongShot(Robot& owner, const Field& field, const RobotStorage& robot_storage)
	: owner_(owner), 
    field_(field), 
    robot_storage_(robot_storage) 
{}

bool LongShot::apply(std::optional<Position> target){
	if(!target || !field_.is_visible(robot_storage_.position_of(&owner_), *target, kRadius)){
		return false;
	}
	Robot* target_robot = robot_storage_.robot_at(*target);
	if(target_robot == nullptr || target_robot == &owner_ || owner_.is_ally_with(target_robot->type())){
		return false;
	}
	target_robot->take_damage(damage_);
	target_robot->apply_status(std::make_unique<Burning>(kBurningDuration));
	return true;
}

std::string LongShot::description() const {
    return "Дальний удар (урон: " + std::to_string(damage_) + ", радиус: " + std::to_string(kRadius) + ", энергия: " + std::to_string(kEnergyCost) + ")";
}