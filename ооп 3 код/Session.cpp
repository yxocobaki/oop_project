#include "Session.h"
#include "AttackBooster.h"
#include "Burning.h"
#include "Overload.h"
#include "Shield.h"
#include "Slow.h"

#include <algorithm>
#include <utility>
#include <vector>
#include <stdexcept>
#include <memory>
#include <optional>

bool Session::is_defeat() const {
    return robot_storage_.contains(player_) == false;
}

bool Session::is_victory() const {
    for(Robot* robot : robot_storage_.all_robots()){
        if(robot->type() == RobotType::Enemy){
            return false;
        }
    }
    return !factory_storage_.has_alive();
}

void Session::end_round() {
    for(Robot* robot : robot_storage_.all_robots()){
        robot->restore_energy_per_round();
        robot->end_turn();
        if(!robot->is_alive()){
            robot_storage_.remove_robot(robot);
        }
    }
	factory_storage_.update_all(field_, robot_storage_, 1 + static_cast<int>(difficulty_));
}

AbilityStorage Session::create_abilities_unknown_to(Robot& robot) const {
	constexpr AbilityType types[] = {
		AbilityType::Heal,
		AbilityType::RoundStrike,
		AbilityType::LongShot,
		AbilityType::Teleport
	};

	AbilityStorage unknown_abilities;
	for(AbilityType type : types){
		std::unique_ptr<Ability> candidate = ability_factory_.create(robot, type);
		if(!robot.knows_ability(*candidate)){
			unknown_abilities.add(std::move(candidate));
		}
	}
	return unknown_abilities;
}

void Session::give_support_ability_if_missing(Robot* robot){
	if(robot->ability_count() == 0){
		AbilityType type = coin_flip_(generator_) ? AbilityType::Heal : AbilityType::Teleport;
		robot->learn_ability(ability_factory_.create(*robot, type));
	}
}

void Session::use_random_ability(Robot* robot){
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

void Session::computer_turn(){
	log_event(LogLevel::GameInfo, "Начался ход компьютера");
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

const Robot& Session::player() const {
	if(is_defeat()){
		throw std::logic_error("Робота игрока больше нет на поле");
	}
	return *player_;
}

void Session::observe_field(){
	field_.observe(robot_storage_.position_of(player_), player_->field_of_view());
}

bool Session::has_modifier(GameModifier modifier) const {
	return std::find(modifiers_.begin(), modifiers_.end(), modifier) != modifiers_.end();
}

bool Session::can_use_ability_this_turn() const {
	return !ability_used_this_turn_ || !has_modifier(GameModifier::OneAbilityPerTurn);
}

void Session::apply_random_status(){
	std::uniform_int_distribution<int> status_roll(0, static_cast<int>(StatusType::AttackBooster));
	switch(static_cast<StatusType>(status_roll(generator_))){
		case StatusType::Slow:
			player_->apply_status(std::make_unique<Slow>());
			break;
		case StatusType::Overload:
			player_->apply_status(std::make_unique<Overload>());
			break;
		case StatusType::Burning:
			player_->apply_status(std::make_unique<Burning>(2));
			break;
		case StatusType::Shield:
			player_->apply_status(std::make_unique<Shield>(10));
			break;
		case StatusType::AttackBooster:
			player_->apply_status(std::make_unique<AttackBooster>(3));
			break;
		case StatusType::ItemPickup:
			break;
	}
}

void Session::begin_player_turn(){
	log_event(LogLevel::GameInfo, "Начался ход игрока");
	phase_ = GamePhase::PlayerTurn;
	ability_used_this_turn_ = false;
	player_->restore_speed_per_round();
	if(has_modifier(GameModifier::RandomStatusPerTurn)){
		apply_random_status();
	}
	observe_field();
}

void Session::finish_game(GameResult result){
	result_ = result;
	phase_ = GamePhase::Finished;
	if(result == GameResult::Win){
		log_event(LogLevel::GameInfo, "Уровень пройден");
	}
	else if(result == GameResult::Lose){
		log_event(LogLevel::GameInfo, "Робот игрока уничтожен");
	}
}

void Session::finish_round(){
	computer_turn();
	end_round();
	if(is_defeat()){
		finish_game(GameResult::Lose);
	}
	else if(is_victory()){
		finish_game(GameResult::Win);
	}
	else{
		begin_player_turn();
	}
}

void Session::finish_player_action(){
	if(is_victory()){
		finish_game(GameResult::Win);
	}
	else if(player_->speed() == 0){
		finish_round();
	}
	else{
		phase_ = GamePhase::PlayerTurn;
		observe_field();
	}
}

ActionResult Session::select_ability(const PlayerCommand& command){
	ActionResult result;
	if(command.type == PlayerActionType::LearnAbility && command.index < ability_choices_.size()){
		player_->learn_ability(ability_choices_.extract(command.index));
		log_event(LogLevel::GameInfo, "Игрок изучил способность — " + player_->ability(player_->ability_count() - 1).description());
		result = ActionResult::AbilityLearned;
	}
	else if(phase_ == GamePhase::RankReward && command.type == PlayerActionType::UpgradeAbility && !has_modifier(GameModifier::NoAbilityUpgrade) && command.index < player_->ability_count()){
		Ability& ability = player_->ability(command.index);
		ability.upgrade();
		log_event(LogLevel::GameInfo, "Игрок улучшил способность — " + ability.description());
		result = ActionResult::AbilityUpgraded;
	}
	else{
		log_event(LogLevel::GameError, "Игрок выбрал недоступную награду или способность");
		return ActionResult::InvalidCommand;
	}

	if(phase_ == GamePhase::StartingAbility){
		begin_player_turn();
	}
	else if(reward_rank_ < player_->rank()){
		++reward_rank_;
		prepare_rank_reward();
	}
	else{
		finish_player_action();
	}
	return result;
}

ActionResult Session::apply_player_action(const PlayerCommand& command){
	switch(command.type){
		case PlayerActionType::Move:
			return action_handler_.act(player_, command.direction);
		case PlayerActionType::UseAbility:
			if(!can_use_ability_this_turn()){
				log_event(LogLevel::GameError, "Игрок исчерпал лимит способностей на этот ход");
				return ActionResult::AbilityLimitReached;
			}
			if(command.index >= player_->ability_count() || (player_->ability(command.index).needs_target() && !command.target)){
				log_event(LogLevel::GameError, "Игрок указал неверный номер способности или не указал цель");
				return ActionResult::InvalidCommand;
			}
			return action_handler_.use_ability(player_, command.index, command.target);
		case PlayerActionType::UseItem: {
			if(player_->item_count() == 0){
				log_event(LogLevel::GameError, "Игрок попытался использовать предмет из пустого инвентаря");
				return ActionResult::InventoryEmpty;
			}
			if(command.index >= player_->item_count()){
				log_event(LogLevel::GameError, "Игрок указал неверный номер предмета");
				return ActionResult::InvalidCommand;
			}
			const std::string item_description = player_->item(command.index).description();
			player_->use_item(command.index);
			log_event(LogLevel::GameInfo, "Игрок использовал предмет — " + item_description);
			return ActionResult::ItemUsed;
		}
		default:
			log_event(LogLevel::GameError, "Игрок ввёл неверную команду");
			return ActionResult::InvalidCommand;
	}
}

ActionResult Session::apply_command(const PlayerCommand& command){
	if(phase_ == GamePhase::Finished){
		return ActionResult::InvalidCommand;
	}
	if(phase_ == GamePhase::StartingAbility || phase_ == GamePhase::RankReward){
		return select_ability(command);
	}
	if(command.type == PlayerActionType::Skip){
		log_event(LogLevel::GameInfo, "Игрок пропустил ход");
		finish_round();
		return ActionResult::Skipped;
	}

	int rank_before = player_->rank();
	ActionResult result = apply_player_action(command);
	if(result == ActionResult::InvalidCommand){
		return result;
	}

	if(result == ActionResult::AbilityUsed || result == ActionResult::AbilityBlocked){
		ability_used_this_turn_ = true;
	}

	if(player_->rank() > rank_before){
		reward_rank_ = rank_before + 1;
		prepare_rank_reward();
	}
	else{
		finish_player_action();
	}
	return result;
}

void Session::prepare_rank_reward(){
	ability_choices_ = create_abilities_unknown_to(*player_);
	if(ability_choices_.size() == 0 && has_modifier(GameModifier::NoAbilityUpgrade)){
		finish_player_action();
	}
	else{
		phase_ = GamePhase::RankReward;
	}
}

void Session::log_event(LogLevel level, const std::string& message) const {
	if(logger_ != nullptr){
		logger_->write(level, message);
	}
}

Session::Session(Level& level, unsigned int seed, Difficulty difficulty,
	std::vector<GameModifier> modifiers, const Logger* logger)
	: Session(level, std::mt19937(seed), difficulty, std::move(modifiers), false, logger)
{
	if(player_->ability_count() == 0){
		phase_ = GamePhase::StartingAbility;
		ability_choices_ = create_abilities_unknown_to(*player_);
	}
	else{
		begin_player_turn();
	}
}

Session::Session(Level& level, const std::mt19937& random_engine, Difficulty difficulty,
	std::vector<GameModifier> modifiers, bool ability_used_this_turn, const Logger* logger)
	: field_(level.field()),
	robot_storage_(level.robot_storage()),
	factory_storage_(level.factory_storage()),
	action_handler_(field_, robot_storage_, factory_storage_, logger),
	ability_factory_(level),
	player_(level.player()),
	logger_(logger),
	difficulty_(difficulty),
	modifiers_(std::move(modifiers)),
	generator_(random_engine),
	direction_roll_(0, 3),
	ability_use_roll_(kComputerAbilityChance),
	phase_(GamePhase::PlayerTurn),
	ability_used_this_turn_(ability_used_this_turn)
{
	if(player_ == nullptr){
		throw std::invalid_argument("Нет действующего робота игрока");
	}
}