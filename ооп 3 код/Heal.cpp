#include "Heal.h"
#include "Robot.h"
#include "Shield.h"

#include <memory>

Heal::Heal(Robot& owner)
	: owner_(owner) {}

bool Heal::apply(std::optional<Position>){
	int excess = owner_.heal(heal_amount_);
	if(excess > 0){
		owner_.apply_status(std::make_unique<Shield>(excess));
	}
	return true;
}

std::string Heal::description() const {
    return "Лечение (лечит: " + std::to_string(heal_amount_) + ", энергия: " + std::to_string(kEnergyCost) + ")";
}