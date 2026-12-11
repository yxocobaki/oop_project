#include "ActionHandler.h"
#include "Logger.h"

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

	const int previous_rank = killer->rank();
	killer->gain_experience(reward);
	if(logger_ != nullptr && logger_->is_enabled(LogLevel::GameInfo) && killer->rank() > previous_rank){
		logger_->write(LogLevel::GameInfo, describe_actor(*killer, robot_storage_.position_of(killer))
			+ " — повышение ранга с " + std::to_string(previous_rank) + " до " + std::to_string(killer->rank()));
	}
	return destroyed_count;
}

ActionResult ActionHandler::apply_ability(Robot* robot, Ability& ability, std::optional<Position> target){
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

ActionResult ActionHandler::act_at(Robot* robot, Position target_position){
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

ActionResult ActionHandler::act(Robot* robot, Direction direction){
	const Position origin = robot_storage_.position_of(robot);
	const Position target = neighboring_cell(origin, direction);
	const ActionResult result = act_at(robot, target);
	log_action(*robot, origin, result, target);
	return result;
}

ActionResult ActionHandler::use_ability(Robot* robot, std::size_t ability_index,
	std::optional<Position> target)
{
	Ability& ability = robot->ability(ability_index);
	const Position origin = robot_storage_.position_of(robot);
	const ActionResult result = apply_ability(robot, ability, target);
	log_action(*robot, origin, result, ability.needs_target() ? target : std::nullopt, &ability);
	return result;
}

std::pair<LogLevel, const char*> ActionHandler::describe_action(ActionResult result) const {
	switch(result){
		case ActionResult::Moved: return {LogLevel::GameInfo, "перемещение"};
		case ActionResult::Attacked: return {LogLevel::GameInfo, "атака робота"};
		case ActionResult::FactoryAttacked: return {LogLevel::GameInfo, "атака завода"};
		case ActionResult::FactoryDestroyed: return {LogLevel::GameInfo, "завод уничтожен"};
		case ActionResult::Healed: return {LogLevel::GameInfo, "лечение союзника"};
		case ActionResult::TargetDestroyed: return {LogLevel::GameInfo, "робот уничтожен"};
		case ActionResult::AbilityUsed: return {LogLevel::GameInfo, "применена способность"};
		case ActionResult::HitByWall: return {LogLevel::GameError, "клетка непроходима"};
		case ActionResult::OutOfBounds: return {LogLevel::GameError, "выход за границы поля"};
		case ActionResult::NotEnoughEnergy: return {LogLevel::GameError, "недостаточно энергии"};
		case ActionResult::NotEnoughSpeed: return {LogLevel::GameError, "недостаточно скорости"};
		case ActionResult::MovementBlocked: return {LogLevel::GameError, "движение заблокировано"};
		case ActionResult::AbilityBlocked: return {LogLevel::GameError, "способность заблокирована перегрузкой"};
		case ActionResult::AbilityFailed: return {LogLevel::GameError, "способность не сработала: нет подходящей цели"};
		default: return {LogLevel::GameError, "недопустимое действие"};
	}
}

std::string ActionHandler::describe_position(Position position) const {
	return "(" + std::to_string(position.x) + ", " + std::to_string(position.y) + ")";
}

std::string ActionHandler::describe_actor(const Robot& robot, Position position) const {
	std::string name;
	switch(robot.type()){
		case RobotType::Player: name = "Игрок"; break;
		case RobotType::Ally: name = "Союзник"; break;
		case RobotType::Enemy: name = "Враг"; break;
		case RobotType::Factory: name = "Завод"; break;
	}
	return name + ' ' + describe_position(position);
}

void ActionHandler::log_action(const Robot& robot, Position origin, ActionResult result,
	std::optional<Position> target, const Ability* ability) const
{
	if(logger_ == nullptr){
		return;
	}

	const std::pair<LogLevel, const char*> description = describe_action(result);
	if(!logger_->is_enabled(description.first)){
		return;
	}

	std::string message = describe_actor(robot, origin) + " — " + description.second;
	if(ability != nullptr){
		message += " " + ability->description();
	}
	if(target){
		message += ", цель " + describe_position(*target);
	}
	logger_->write(description.first, message);
}

ActionHandler::ActionHandler(Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage, const Logger* logger)
	: field_(field),
	robot_storage_(robot_storage),
	factory_storage_(factory_storage),
	logger_(logger)
{}