#pragma once

#include "RobotType.h"
#include "Status.h"
#include "StatusStorage.h"
#include "Ability.h"
#include "AbilityStorage.h"
#include "Inventory.h"
#include "Item.h"

#include <memory>
#include <string>
#include <cstddef>

class Robot {
public:
    Robot(int rank = 1, RobotType type = RobotType::Ally);

    void gain_experience(int quantity);
    void take_damage(int quantity);
    int heal(int quantity);
    bool consume_energy(int quantity); 
    void generate_energy(int quantity);
    bool interact(Robot& other, bool is_ally);
    bool is_ally_with(RobotType other_type) const { return is_player_team(type_) == is_player_team(other_type); }
    void restore_energy_per_round() { increase_limited(energy_, max_energy_, kRestoreEnergyPerRound); }
    bool consume_speed(int quantity);
    bool consume_interaction_energy() { return consume_energy(kInteractionEnergyCost); }
    void restore_speed_per_round();
    void restore_progress(int health, int energy, int speed, int experience);

    void apply_status(std::unique_ptr<Status> status);
    bool can_move() const { return !statuses_.blocks_movement(); }
    bool intercept_ability() { return statuses_.intercept_ability(); }
    void end_turn() { statuses_.on_turn_end(*this); }
    std::string status_description() const { return statuses_.description(); }
    std::size_t status_count() const { return statuses_.size(); }
	const Status& status(std::size_t index) const { return statuses_.status(index); }
	const Item& item(std::size_t index) const;

    void learn_ability(std::unique_ptr<Ability> ability);
    Ability& ability(std::size_t index) const { return abilities_.get(index); }
    std::size_t ability_count() const { return abilities_.size(); }
    std::string ability_description() const { return abilities_.description(); }
    bool knows_ability(const Ability& ability) const { return abilities_.contains_same_type(ability); }

    bool has_inventory() const { return inventory_ != nullptr; }
    bool receive_item(std::unique_ptr<Item> item);
    void use_item(std::size_t index);
    std::size_t item_count() const { return has_inventory() ? inventory_->size() : 0; }
    std::string inventory_description() const { return has_inventory() ? inventory_->description() : ""; }

	void prepare_for_next_level(AbilityStorage abilities, bool keep_statuses = false);

    bool is_alive() const { return health_ > 0; }
    int rank() const { return rank_; }
    RobotType type() const { return type_; }
    int field_of_view() const { return field_of_view_; }
    int attack() const { return statuses_.modify_attack(attack_); }
    int health() const { return health_; }
    int max_health() const { return max_health_; }
    int energy() const { return energy_; }
    int max_energy() const { return max_energy_; }
    int experience() const { return experience_; }
    int experience_threshold() const { return experience_threshold_; }
    int speed() const { return speed_; }
    int max_speed() const { return kMaxSpeed; }

private:
    static constexpr int kHealthBaseValue = 100; 
    static constexpr int kEnergyBaseValue = 50;
    static constexpr int kAttackBaseValue = 40;
    static constexpr int kExperienceBaseThreshold = 10; 
    static constexpr int kHealthMultiplier = 25; 
    static constexpr int kEnergyMultiplier = 15;
    static constexpr int kAttackMultiplier = 5;
    static constexpr int kExperienceThresholdMultiplier = 10; 
    static constexpr int kInteractionEnergyCost = 15;
    static constexpr int kRestoreEnergyPerRound = 30;
    static constexpr int kMaxSpeed = 5;

    static int require_positive_rank(int value);
    static int require_non_negative(int quantity);
    static bool is_player_team(RobotType type) { return type == RobotType::Player || type == RobotType::Ally; }
    static int increase_limited(int& value, int max_value, int quantity);
    static bool try_decrease(int& value, int quantity);
    static int calculate_max_health(int rank) { return kHealthBaseValue + kHealthMultiplier * (rank - 1); }                                    
    static int calculate_max_energy(int rank) { return kEnergyBaseValue + kEnergyMultiplier * (rank - 1); }                                   
    static int calculate_experience_threshold(int rank) { return kExperienceBaseThreshold + kExperienceThresholdMultiplier * (rank - 1); }    
    static int calculate_attack(int rank) { return kAttackBaseValue + kAttackMultiplier * (rank - 1); }

    int calculate_partial_value(int value, int old_max, int new_max) const { return static_cast<int>((static_cast<long long>(value) * new_max + old_max - 1) / old_max); } 

    int rank_;
    RobotType type_;
    int health_;
    int max_health_;
    int energy_;
    int max_energy_;
    int experience_;
    int experience_threshold_;
    int speed_;
    int attack_;
    int field_of_view_ = 3;
    StatusStorage statuses_;
    AbilityStorage abilities_;
    std::unique_ptr<Inventory> inventory_;

    void rank_promotion();
};