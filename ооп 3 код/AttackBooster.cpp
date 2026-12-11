#include "AttackBooster.h"

#include <stdexcept>

AttackBooster::AttackBooster(int duration)
    : remaining_turns_(duration)
{
    if(duration <= 0){
        throw std::invalid_argument("Длительность усиления атаки должна быть больше 0");
    }
}

bool AttackBooster::try_merge(const Status& other){
    const AttackBooster* other_boost = dynamic_cast<const AttackBooster*>(&other);
    if(other_boost == nullptr){
        return false;
    }
    remaining_turns_ += other_boost->remaining_turns_;
    return true;
}

std::string AttackBooster::description() const {
    return "Усиление атаки (+" + std::to_string(kAttackBonus) + ", ходов: " + std::to_string(remaining_turns_) + ")";
}