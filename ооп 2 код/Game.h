#pragma once

#include "ActionHandler.h"
#include "FactoryStorage.h"
#include "GameResult.h"
#include "PlayerActionType.h"
#include "Direction.h"
#include "Renderer.h"
#include "Robot.h"
#include "RobotStorage.h"
#include "AbilityStorage.h"
#include "InputReader.h"

#include <random>

class Game {
public: 
    Game(Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage, ActionHandler& action_handler, Renderer& renderer, InputReader& input_reader, Robot* player, unsigned int seed);

    GameResult run();
private:
    static constexpr int kMaxAttempts = 5;
    static constexpr double kComputerAbilityChance = 0.3;
    static constexpr int kNewAbilityChoice = 1;
    static constexpr int kUpgradeChoice = 2;

    bool use_player_ability();
    bool use_player_item();
    bool choose_starting_ability();
	AbilityStorage create_abilities_unknown_to(Robot& robot) const;
    void give_support_ability_if_missing(Robot* robot);
    void use_random_ability(Robot* robot);
    bool reward_rank_promotions(int rank_before);
    bool choose_rank_reward(int new_rank);
    bool player_turn();
    void computer_turn();
    void end_round();
    bool is_victory() const;
    bool is_defeat() const;

    Field& field_;
    RobotStorage& robot_storage_;
    FactoryStorage& factory_storage_;
    ActionHandler& action_handler_;
    Renderer& renderer_;
    InputReader& input_reader_;
    Robot* player_;
    std::mt19937 generator_;
    std::uniform_int_distribution<int> direction_roll_;
    std::bernoulli_distribution coin_flip_;
    std::bernoulli_distribution ability_use_roll_;
};