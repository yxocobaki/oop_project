#include "Robot.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

int Robot::require_positive_rank(int rank){
    if(rank <= 0){
        throw std::invalid_argument("Ранг должен быть больше 0");
    }
    return rank;
}

int Robot::require_non_negative(int quantity){
    if(quantity < 0){
        throw std::invalid_argument("Значение должно быть неотрицательным");
    }
    return quantity;
}

int Robot::increase_limited(int& value, int max_value, int quantity){
    require_non_negative(quantity);
    int was_added = std::min(quantity, max_value - value);
    value += was_added;
    return quantity - was_added;
}

bool Robot::try_decrease(int& value, int quantity){
    require_non_negative(quantity);
    if(value < quantity){
        return false;
    }
    value -= quantity;
    return true;
}

void Robot::take_damage(int quantity){
    int passed_damage = statuses_.absorb_damage(require_non_negative(quantity));
    health_ = std::max(0, health_ - passed_damage);
}

void Robot::apply_status(std::unique_ptr<Status> status){
    statuses_.add(std::move(status), *this);
}

int Robot::heal(int quantity){
    return increase_limited(health_, max_health_, quantity);
}

bool Robot::consume_energy(int quantity){
    return try_decrease(energy_, quantity);
}

void Robot::generate_energy(int quantity){
    increase_limited(energy_, max_energy_, quantity);
}

bool Robot::consume_speed(int quantity){
    return try_decrease(speed_, quantity);
}

void Robot::restore_speed_per_round(){
    speed_ = kMaxSpeed;
}

void Robot::rank_promotion(){
    rank_ += 1;
    experience_ = 0;
    experience_threshold_ = calculate_experience_threshold(rank_);
}

void Robot::learn_ability(std::unique_ptr<Ability> ability){
    abilities_.add(std::move(ability));
}

void Robot::gain_experience(int quantity){
    int remains = increase_limited(experience_, experience_threshold_, quantity);
    int rank_before_gaining = rank_;
    while(experience_ == experience_threshold_){
        rank_promotion();
        remains = increase_limited(experience_, experience_threshold_, remains);
    }

    if(rank_before_gaining != rank_){
        int health_new_max = calculate_max_health(rank_);
        health_ = calculate_partial_value(health_, max_health_, health_new_max);
        max_health_ = health_new_max;
        max_energy_ = calculate_max_energy(rank_);
        attack_ = calculate_attack(rank_);
    }
}

bool Robot::receive_item(std::unique_ptr<Item> item){
    if(!has_inventory()){
        return false;
    }
    inventory_->add(std::move(item));
    return true;
}

void Robot::use_item(std::size_t index){
    if(!has_inventory()){
        throw std::logic_error("У робота нет инвентаря");
    }
    inventory_->use(index, *this);
}

bool Robot::interact(Robot& other, bool is_ally){
    if(!consume_interaction_energy()){
        return false;
    }
    if(is_ally){
        other.heal(attack());
    }
    else{
        other.take_damage(attack());
    }
    return true;
}

void Robot::prepare_for_next_level(AbilityStorage abilities, bool keep_statuses){
	abilities_ = std::move(abilities);
	if(!keep_statuses){
		statuses_.clear();
	}
	energy_ = max_energy_;
	restore_speed_per_round();
}

const Item& Robot::item(std::size_t index) const {
	if(!has_inventory()){
		throw std::logic_error("У робота нет инвентаря");
	}
	return inventory_->item(index);
}

void Robot::restore_progress(int health, int energy, int speed, int experience){
	if(health < 1 || health > max_health_ || energy < 0 || energy > max_energy_
		|| speed < 0 || speed > kMaxSpeed || experience < 0 || experience >= experience_threshold_){
		throw std::invalid_argument("Недопустимые параметры робота");
	}

	health_ = health;
	energy_ = energy;
	speed_ = speed;
	experience_ = experience;
}

Robot::Robot(int rank, RobotType type)
    : rank_(require_positive_rank(rank)),
    type_(type),
    health_(calculate_max_health(rank_)),
    max_health_(calculate_max_health(rank_)),
    energy_(calculate_max_energy(rank_)),
    max_energy_(calculate_max_energy(rank_)),
    experience_(0),
    experience_threshold_(calculate_experience_threshold(rank_)),
    speed_(kMaxSpeed),
    attack_(calculate_attack(rank_)),
    inventory_(type == RobotType::Player ? std::make_unique<Inventory>() : nullptr)
{}
