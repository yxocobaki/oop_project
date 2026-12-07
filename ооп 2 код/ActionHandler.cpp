#include "ActionHandler.h"

#include <memory>
#include <utility>

Position ActionHandler::neighboring_cell(Position position, Direction direction) const {
    Position result;
    result.x = position.x;
    result.y = position.y;
    switch (direction){
        case Direction::Up:
            result.y--;
            break;
        case Direction::Left:
            result.x--;
            break;
        case Direction::Down:
            result.y++;
            break;
        case Direction::Right:
            result.x++;
            break;
    }
    return result;
}

ActionResult ActionHandler::step(Robot* robot, Position target_position, int move_cost){
	if(!robot->can_move()){
		return ActionResult::MovementBlocked;
	}
	if(!robot->consume_speed(move_cost)){
		return ActionResult::NotEnoughSpeed;
	}
	robot_storage_.move_robot(robot, target_position);
	apply_cell_statuses(robot);
	return ActionResult::Moved;
}

ActionResult ActionHandler::interact_with_robot(Robot* robot, Robot& target){
	const bool is_ally = robot->is_ally_with(target.type());
	if(!robot->interact(target, is_ally)){
		return ActionResult::NotEnoughEnergy;
	}
	if(reward_for_destroyed(robot) > 0){
		return ActionResult::TargetDestroyed;
	}
	if(is_ally){
		return ActionResult::Healed;
	}
	return ActionResult::Attacked;
}

ActionResult ActionHandler::attack_factory(Robot* robot, RobotFactory& factory){
    if(robot->is_ally_with(factory.team_type())){
        return ActionResult::HitByWall;
    }
    if(!robot->consume_interaction_energy()){
        return ActionResult::NotEnoughEnergy;
    }
    factory.take_damage(robot->attack());
    if(factory.is_destroyed()){
        return ActionResult::FactoryDestroyed;
    }
    return ActionResult::FactoryAttacked;
}

int ActionHandler::reward_for_destroyed(Robot* killer){
    int destroyed_count = 0;
    int reward = 0;
    for(Robot* robot : robot_storage_.all_robots()){
        if(!robot->is_alive()){
            reward += robot->rank() * kExperiencePerRank;
            robot_storage_.remove_robot(robot);
            destroyed_count++;
        }
    }
    killer->gain_experience(reward);
    return destroyed_count;
}

ActionResult ActionHandler::use_ability(Robot* robot, std::size_t ability_index, std::optional<Position> target){
	Ability& ability = robot->ability(ability_index);
	int cost = ability.energy_cost();
	if(robot->energy() < cost){
		return ActionResult::NotEnoughEnergy;
	}
	if(robot->intercept_ability()){
		robot->consume_energy(cost);
		return ActionResult::AbilityBlocked;
	}
	Position position_before = robot_storage_.position_of(robot);
	if(!ability.apply(target)){
		return ActionResult::AbilityFailed;
	}
	robot->consume_energy(cost);
	if(robot_storage_.position_of(robot) != position_before){
		apply_cell_statuses(robot);
	}
	reward_for_destroyed(robot);
	return ActionResult::AbilityUsed;
}

void ActionHandler::apply_cell_statuses(Robot* robot){
    for(std::unique_ptr<Status>& status : field_.trigger_cell_statuses(robot_storage_.position_of(robot))){
        robot->apply_status(std::move(status));
    }
}

ActionResult ActionHandler::act(Robot* robot, Direction direction){
	const Position target_position = neighboring_cell(robot_storage_.position_of(robot), direction);
	if(RobotFactory* target_factory = factory_storage_.factory_at(target_position)){
		return attack_factory(robot, *target_factory);
	}
	if(!field_.is_inside(target_position)){
		return ActionResult::OutOfBounds;
	}
	const Cell& target_cell = field_.get_cell(target_position);
	if(!target_cell.is_passable()){
		return ActionResult::HitByWall;
	}
	if(Robot* target_robot = robot_storage_.robot_at(target_position)){
		return interact_with_robot(robot, *target_robot);
	}
	return step(robot, target_position, target_cell.cost());
}

ActionHandler::ActionHandler(Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage)
    : field_(field),
    robot_storage_(robot_storage),
    factory_storage_(factory_storage)
{}