#include "Shield.h"

#include <stdexcept>

Shield::Shield(int blocked_damage)
    : blocked_damage_(blocked_damage)
{
    if(blocked_damage <= 0){
        throw std::invalid_argument("Щит должен блокировать положительное количество урона");
    }
}

int Shield::absorb_damage(int damage){
    if(damage <= blocked_damage_){
        return 0;
    }
    is_broken_ = true;
    return damage - blocked_damage_;
}

bool Shield::try_merge(const Status& other){
    const Shield* other_shield = dynamic_cast<const Shield*>(&other);
    if(other_shield == nullptr){
        return false;
    }
    blocked_damage_ = std::min(kMaxBlockedDamage, blocked_damage_ + other_shield->blocked_damage_);
    return true;
}

std::string Shield::description() const {
    return "Щит (блок: " + std::to_string(blocked_damage_) + ")";
}