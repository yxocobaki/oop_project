#include "Level.h"
#include "AbilityFactory.h"

#include <stdexcept>
#include <utility>

void Level::carry_player_from(Level& previous, bool keep_statuses){
	Robot* carried_player = previous.player();
	if(player() == nullptr || carried_player == nullptr || !carried_player->is_alive()){
		throw std::logic_error("Для перехода нужен живой робот игрока");
	}

	AbilityFactory factory(*this);
	AbilityStorage abilities;
	for(std::size_t index = 0; index < carried_player->ability_count(); ++index){
		const Ability& ability = carried_player->ability(index);
		abilities.add(factory.create(*carried_player, ability.type(), ability.upgrade_count()));
	}

	robot_storage_.swap_robots(player_, previous.robot_storage_, carried_player);
	std::swap(player_, previous.player_);
	player_->prepare_for_next_level(std::move(abilities), keep_statuses);
}

Level::Level(Field field, RobotStorage robot_storage, FactoryStorage factory_storage, Robot* player)
	: field_(std::move(field)),
	robot_storage_(std::move(robot_storage)),
	factory_storage_(std::move(factory_storage)),
	player_(player)
{
	if(!robot_storage_.contains(player_) || player_->type() != RobotType::Player || !player_->is_alive()){
		throw std::invalid_argument("На уровне нет действующего робота, пренадлежащего игроку");
	}
}