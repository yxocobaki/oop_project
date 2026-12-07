#include "Burning.h"
#include "Robot.h"

#include <stdexcept>

Burning::Burning(int duration)
    : remaining_turns_(duration)
{
    if(duration <= 0){
        throw std::invalid_argument("Длительность горения должна быть больше 0");
    }
}

void Burning::on_turn_end(Robot& robot){
    robot.take_damage(kDamagePerTurn);
    remaining_turns_--;
}

bool Burning::try_merge(const Status& other){
    const Burning* other_burning = dynamic_cast<const Burning*>(&other);
    if(other_burning == nullptr){
        return false;
    }
    remaining_turns_ += other_burning->remaining_turns_;
    return true;
}

std::string Burning::description() const {
    return "Горение (ходов: " + std::to_string(remaining_turns_) + ")";
}