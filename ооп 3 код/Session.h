#pragma once

#include "AbilityStorage.h"
#include "ActionHandler.h"
#include "FactoryStorage.h"
#include "Field.h"
#include "GameResult.h"
#include "PlayerCommand.h"
#include "Robot.h"
#include "RobotStorage.h"
#include "GamePhase.h"
#include "Level.h"
#include "AbilityFactory.h"
#include "Difficulty.h"
#include "GameModifier.h"
#include "Logger.h"

#include <random>
#include <vector>

class Session {
public: 
	Session(Level& level, unsigned int seed, Difficulty difficulty = Difficulty::Easy, std::vector<GameModifier> modifiers = {}, const Logger* logger = nullptr);
	Session(Level& level, const std::mt19937& random_engine, Difficulty difficulty = Difficulty::Easy, std::vector<GameModifier> modifiers = {}, bool ability_used_this_turn = false, const Logger* logger = nullptr);

    ActionResult apply_command(const PlayerCommand& command);
    GamePhase phase() const { return phase_; }
    GameResult result() const { return result_; }
	int reward_rank() const { return reward_rank_; }
	const Robot& player() const;
	Difficulty difficulty() const { return difficulty_; }
	const AbilityStorage& ability_choices() const { return ability_choices_; }
	const std::mt19937& random_engine() const { return generator_; }

	const std::vector<GameModifier>& modifiers() const { return modifiers_; }
	bool has_modifier(GameModifier modifier) const;
	bool can_use_ability_this_turn() const;
	bool ability_used_this_turn() const { return ability_used_this_turn_; }

private:
    static constexpr int kMaxAttempts = 5;
    static constexpr double kComputerAbilityChance = 0.3;

    ActionResult apply_player_action(const PlayerCommand& command);
	ActionResult select_ability(const PlayerCommand& command);
	void apply_random_status();
	void prepare_rank_reward();
	void begin_player_turn();
	void finish_player_action();
	void finish_round();
	void finish_game(GameResult result);
	void observe_field();
	AbilityStorage create_abilities_unknown_to(Robot& robot) const;
	void give_support_ability_if_missing(Robot* robot);
	void use_random_ability(Robot* robot);
	void computer_turn();
	void end_round();

	void log_event(LogLevel level, const std::string& message) const;

	bool is_victory() const;
	bool is_defeat() const;


	Field& field_;
	RobotStorage& robot_storage_;
	FactoryStorage& factory_storage_;
	ActionHandler action_handler_;
	AbilityFactory ability_factory_;
	Robot* player_;
	const Logger* logger_;
	Difficulty difficulty_;
	std::vector<GameModifier> modifiers_;

	std::mt19937 generator_;
	std::uniform_int_distribution<int> direction_roll_;
	std::bernoulli_distribution coin_flip_;
	std::bernoulli_distribution ability_use_roll_;

	GamePhase phase_ = GamePhase::StartingAbility;
	GameResult result_ = GameResult::Quit;
	int reward_rank_ = 0;
	AbilityStorage ability_choices_;
	bool ability_used_this_turn_ = false;
};