#include "StatusStorage.h"

#include "AttackBooster.h"
#include "Burning.h"
#include "ItemPickup.h"
#include "Overload.h"
#include "Shield.h"
#include "Slow.h"

#include <stdexcept>
#include <utility>

void StatusStorage::add(std::unique_ptr<Status> status, Robot& owner){
	if(status == nullptr){
		throw std::invalid_argument("Передан пустой статус");
	}
	if(auto* pickup = dynamic_cast<ItemPickup*>(status.get())){
		pickup->on_apply(owner);
	}
	if(status->is_expired()){
		return;
	}
	for(const std::unique_ptr<Status>& existing : statuses_){
		if(!existing->is_expired() && existing->try_merge(*status)){
			return;
		}
	}
	statuses_.push_back(std::move(status));
}

bool StatusStorage::blocks_movement() const {
	for(const std::unique_ptr<Status>& status : statuses_){
		const auto* slow = dynamic_cast<const Slow*>(status.get());
		if(slow != nullptr && !slow->is_expired() && slow->blocks_movement()){
			return true;
		}
	}
	return false;
}

bool StatusStorage::intercept_ability(){
	bool is_intercepted = false;
	for(const std::unique_ptr<Status>& status : statuses_){
		auto* overload = dynamic_cast<Overload*>(status.get());
		if(overload != nullptr && !overload->is_expired() && overload->intercept_ability()){
			is_intercepted = true;
			break;
		}
	}
	remove_expired();
	return is_intercepted;
}

int StatusStorage::absorb_damage(int damage){
	for(const std::unique_ptr<Status>& status : statuses_){
		auto* shield = dynamic_cast<Shield*>(status.get());
		if(shield != nullptr && !shield->is_expired()){
			damage = shield->absorb_damage(damage);
		}
	}
	return damage;
}

int StatusStorage::modify_attack(int attack) const {
	for(const std::unique_ptr<Status>& status : statuses_){
		const auto* booster = dynamic_cast<const AttackBooster*>(status.get());
		if(booster != nullptr && !booster->is_expired()){
			attack = booster->modify_attack(attack);
		}
	}
	return attack;
}

void StatusStorage::on_turn_end(Robot& robot){
	for(const std::unique_ptr<Status>& status : statuses_){
		if(status->is_expired()){
			continue;
		}
		if(auto* slow = dynamic_cast<Slow*>(status.get())){
			slow->on_turn_end(robot);
		}
		else if(auto* burning = dynamic_cast<Burning*>(status.get())){
			burning->on_turn_end(robot);
		}
		else if(auto* booster = dynamic_cast<AttackBooster*>(status.get())){
			booster->on_turn_end(robot);
		}
	}
	remove_expired();
}

void StatusStorage::remove_expired(){
	std::vector<std::unique_ptr<Status>>::iterator iterator = statuses_.begin();
	while(iterator != statuses_.end()){
		if((*iterator)->is_expired()){
			iterator = statuses_.erase(iterator);
		}
		else{
			++iterator;
		}
	}
}

std::string StatusStorage::description() const {
	std::string result;
	for(const std::unique_ptr<Status>& status : statuses_){
		if(status->is_expired()){
			continue;
		}
		if(!result.empty()){
			result += ", ";
		}
		result += status->description();
	}
	return result;
}