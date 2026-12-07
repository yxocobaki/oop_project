#include "Game.h"
#include "Renderer.h"
#include "Heal.h"
#include "LongShot.h"
#include "RoundStrike.h"
#include "Teleport.h"

#include <vector>
#include <stdexcept>
#include <memory>
#include <optional>

bool Game::is_defeat() const {
    return robot_storage_.contains(player_) == false;
}

bool Game::is_victory() const {
    for(Robot* robot : robot_storage_.all_robots()){
        if(robot->type() == RobotType::Enemy){
            return false;
        }
    }
    return !factory_storage_.has_alive();
}

void Game::end_round() {
    for(Robot* robot : robot_storage_.all_robots()){
        robot->restore_energy_per_round();
        robot->end_turn();
        if(!robot->is_alive()){
            robot_storage_.remove_robot(robot);
        }
    }
    factory_storage_.update_all(field_, robot_storage_);
}

bool Game::use_player_ability(){
	int number;
	if(!input_reader_.read_number("Номер способности", 1, static_cast<int>(player_->ability_count()), number)){
		return false;
	}
	const std::size_t ability_index = number - 1;
	std::optional<Position> target;
	if(player_->ability(ability_index).needs_target()){
		Position chosen_position{};
		if(!input_reader_.read_position(field_.width(), field_.height(), chosen_position)){
			return false;
		}
		target = chosen_position;
	}
	renderer_.render_notice(action_handler_.use_ability(player_, ability_index, target));
	return true;
}
bool Game::use_player_item(){
    int item_count = static_cast<int>(player_->item_count());
    if(item_count == 0){
        renderer_.render_notice(ActionResult::InventoryEmpty);
        return true;
    }
    int number;
    if(!input_reader_.read_number("Номер предмета", 1, item_count, number)){
        return false;
    }
    player_->use_item(number - 1);
    renderer_.render_notice(ActionResult::ItemUsed);
    return true;
}

AbilityStorage Game::create_abilities_unknown_to(Robot& robot) const {
	std::vector<std::unique_ptr<Ability>> candidates;
	candidates.push_back(std::make_unique<Heal>(robot));
	candidates.push_back(std::make_unique<RoundStrike>(robot, field_, robot_storage_));
	candidates.push_back(std::make_unique<LongShot>(robot, field_, robot_storage_));
	candidates.push_back(std::make_unique<Teleport>(robot, field_, robot_storage_, factory_storage_));

	AbilityStorage unknown_abilities;
	for(std::unique_ptr<Ability>& candidate : candidates){
		if(!robot.knows_ability(*candidate)){
			unknown_abilities.add(std::move(candidate));
		}
	}
	return unknown_abilities;
}

void Game::give_support_ability_if_missing(Robot* robot){
	if(robot->ability_count() > 0){
		return;
	}
	if(coin_flip_(generator_)){
		robot->learn_ability(std::make_unique<Heal>(*robot));
	}
	else{
		robot->learn_ability(std::make_unique<Teleport>(*robot, field_, robot_storage_, factory_storage_));
	}
}

void Game::use_random_ability(Robot* robot){
	if(robot->health() == robot->max_health() || !ability_use_roll_(generator_)){
		return;
	}
	std::uniform_int_distribution<int> ability_roll(0, static_cast<int>(robot->ability_count()) - 1);
	std::uniform_int_distribution<int> x_roll(0, field_.width() - 1);
	std::uniform_int_distribution<int> y_roll(0, field_.height() - 1);

	const std::size_t ability_index = ability_roll(generator_);
	Position target{x_roll(generator_), y_roll(generator_)};
	action_handler_.use_ability(robot, ability_index, target);
}

bool Game::choose_rank_reward(int new_rank){
    renderer_.render_rank_promotion(new_rank);
    AbilityStorage new_abilities = create_abilities_unknown_to(*player_);
    int choice = kUpgradeChoice;
    if(new_abilities.size() > 0){
        if(!input_reader_.read_number("Награда: 1 - новая способность, 2 - улучшение имеющейся", kNewAbilityChoice, kUpgradeChoice, choice)){
            return false;
        }
    }
    int number;
    if(choice == kNewAbilityChoice){
        renderer_.render_options("Новые способности", new_abilities.description());
        if(!input_reader_.read_number("Номер способности", 1, static_cast<int>(new_abilities.size()), number)){
            return false;
        }
        player_->learn_ability(new_abilities.extract(number - 1));
        return true;
    }
    renderer_.render_options("Ваши способности", player_->ability_description());
    if(!input_reader_.read_number("Номер способности для улучшения", 1, static_cast<int>(player_->ability_count()), number)){
        return false;
    }
    Ability& ability = player_->ability(number - 1);
    ability.upgrade();
    renderer_.render_upgrade(ability);
    return true;
}

bool Game::reward_rank_promotions(int rank_before){
    for(int rank = rank_before + 1; rank <= player_->rank(); ++rank){
        if(!choose_rank_reward(rank)){
            return false;
        }
    }
    return true;
}

bool Game::choose_starting_ability(){
    AbilityStorage abilities = create_abilities_unknown_to(*player_);
    renderer_.render_options("Выберите начальную способность", abilities.description());
    int number;
    if(!input_reader_.read_number("Номер способности", 1, static_cast<int>(abilities.size()), number)){
        return false;
    }
    player_->learn_ability(abilities.extract(number - 1));
    return true;
}

bool Game::player_turn(){
    player_->restore_speed_per_round();
    while(player_->speed() > 0){ 
        field_.observe(robot_storage_.position_of(player_), player_->field_of_view());
        renderer_.render(field_, robot_storage_, factory_storage_, *player_);

        PlayerActionType action_type;
        Direction direction;
        if(!input_reader_.read_action(action_type, direction) || action_type == PlayerActionType::Quit){
            return false;
        }
        if(action_type == PlayerActionType::Skip){
            renderer_.render_notice(ActionResult::Skipped);
            return true;
        }
        if(action_type == PlayerActionType::SwitchDisplay){
            renderer_.switch_display_mode();
            continue;
        }
        int rank_before = player_->rank();
        if(action_type == PlayerActionType::UseAbility){
            if(!use_player_ability()){
                return false;
            }
        }
        else if(action_type == PlayerActionType::UseItem){
            if(!use_player_item()){
                return false;
            }
        }
        else{
            ActionResult result = action_handler_.act(player_, direction);
            renderer_.render_notice(result);
        }
        if(!reward_rank_promotions(rank_before)){      
            return false;
        }

        if(is_victory()){
            return true;
        }
    }
    return true;
}

void Game::computer_turn(){
    std::vector<Robot*> robots = robot_storage_.all_robots();
    for(Robot* robot : robots){
        if(robot == player_ || robot_storage_.contains(robot) == false){ 
            continue;
        }
        give_support_ability_if_missing(robot);
        use_random_ability(robot);
        robot->restore_speed_per_round();
        int attempts = 0;
        while(robot->speed() > 0 && attempts < kMaxAttempts){ 
            Direction random_direction = static_cast<Direction>(direction_roll_(generator_));
            ActionResult result = action_handler_.act(robot, random_direction);

            if(result == ActionResult::HitByWall || result == ActionResult::OutOfBounds || result == ActionResult::NotEnoughSpeed || result == ActionResult::NotEnoughEnergy || result == ActionResult::MovementBlocked){
                attempts++;
                continue;
            }
            attempts = 0;
        }
    }   
}

GameResult Game::run(){
    GameResult result = GameResult::Quit;
    bool is_running = choose_starting_ability();
    while(is_running){
        if(!player_turn()){
            result = GameResult::Quit;
            is_running = false;
        }
        else if(is_victory()){
            result = GameResult::Win;
            is_running = false;
        }
        else{
            computer_turn();
            end_round();
            if(is_defeat()){
                result = GameResult::Lose;
                is_running = false;
            }
            else if(is_victory()){
                result = GameResult::Win;
                is_running = false;
            }
        }
    }
    return result;
}

Game::Game(Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage, ActionHandler& action_handler, Renderer& renderer, InputReader& input_reader, Robot* player, unsigned int seed)
    : field_(field),
    robot_storage_(robot_storage),
    factory_storage_(factory_storage),
    action_handler_(action_handler),
    renderer_(renderer),
    input_reader_(input_reader),
    player_(player),
    generator_(seed),
    direction_roll_(0, 3),
    ability_use_roll_(kComputerAbilityChance)
{
    if(!robot_storage_.contains(player_)){
        throw std::invalid_argument("Нет ни одного робота, принадлежащего игроку.");
    }
}