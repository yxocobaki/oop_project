#pragma once

#include "ActionResult.h"
#include "Direction.h"
#include "Field.h"
#include "FactoryStorage.h"
#include "Robot.h"
#include "RobotStorage.h"
#include "Ability.h"

#include <cstddef>
#include <optional>

class ActionHandler{
public:
    ActionHandler(Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage);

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

    Field& field_;
    RobotStorage& robot_storage_;
    FactoryStorage& factory_storage_;
};