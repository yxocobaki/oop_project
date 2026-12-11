#pragma once

#include "ActionResult.h"
#include "Direction.h"
#include "Field.h"
#include "FactoryStorage.h"
#include "Robot.h"
#include "RobotStorage.h"
#include "Ability.h"
#include "LogLevel.h"

#include <cstddef>
#include <optional>
#include <string>
#include <utility>

class Logger;

class ActionHandler{
public:
	ActionHandler(Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage, const Logger* logger = nullptr);
    
    ActionResult act(Robot* robot, Direction direction);    
    ActionResult use_ability(Robot* robot, std::size_t ability_index, std::optional<Position> target);

private:
    static constexpr int kExperiencePerRank = 5;

    Position neighboring_cell(Position position, Direction direction) const;
    ActionResult step(Robot* robot, Position target_position, int move_cost);
	ActionResult interact_with_robot(Robot* robot, Robot& target);
    ActionResult attack_factory(Robot* robot, RobotFactory& factory);
    int reward_for_destroyed(Robot* killer);
    void apply_cell_statuses(Robot* robot);

    ActionResult act_at(Robot* robot, Position target);
	ActionResult apply_ability(Robot* robot, Ability& ability, std::optional<Position> target);

	std::pair<LogLevel, const char*> describe_action(ActionResult result) const;
	std::string describe_position(Position position) const;
	std::string describe_actor(const Robot& robot, Position position) const;
	void log_action(const Robot& robot, Position origin, ActionResult result, std::optional<Position> target, const Ability* ability = nullptr) const;

	const Logger* logger_;
    Field& field_;
    RobotStorage& robot_storage_;
    FactoryStorage& factory_storage_;
};