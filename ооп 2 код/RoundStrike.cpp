#include "RoundStrike.h"
#include "Field.h"
#include "Robot.h"
#include "RobotStorage.h"
#include "Overload.h"

#include <memory>

RoundStrike::RoundStrike(Robot& owner, const Field& field, const RobotStorage& robot_storage)
	: owner_(owner), 
    field_(field), 
    robot_storage_(robot_storage) 
{}

bool RoundStrike::apply(std::optional<Position>){
	Position center = robot_storage_.position_of(&owner_);
	bool has_hit = false;
	for(Robot* robot : robot_storage_.all_robots()){
		if(robot == &owner_ || owner_.is_ally_with(robot->type())){
			continue;
		}
		if(field_.is_visible(center, robot_storage_.position_of(robot), radius_)){
			robot->take_damage(owner_.attack());
			robot->apply_status(std::make_unique<Overload>());
			has_hit = true;
		}
	}
	return has_hit;
}

std::string RoundStrike::description() const {
    return "Удар вокруг (радиус: " + std::to_string(radius_) + ", энергия: " + std::to_string(kEnergyCost) + ")";
}