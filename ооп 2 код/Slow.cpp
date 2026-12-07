#include "Slow.h"

void Slow::on_turn_end(Robot&){
    remaining_turns_--;
}

bool Slow::try_merge(const Status& other){
    const Slow* other_slow = dynamic_cast<const Slow*>(&other);
    if(other_slow == nullptr){
        return false;
    }
    remaining_turns_ += other_slow->remaining_turns_;
    return true;
}

std::string Slow::description() const {
    return "Замедление (ходов: " + std::to_string(remaining_turns_) + ")";
}