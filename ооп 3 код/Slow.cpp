#include "Slow.h"

#include <stdexcept>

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

Slow::Slow(int duration) : remaining_turns_(duration){
	if(duration <= 0){
		throw std::invalid_argument("Длительность замедления должна быть больше 0");
	}
}

std::string Slow::description() const {
    return "Замедление (ходов: " + std::to_string(remaining_turns_) + ")";
}