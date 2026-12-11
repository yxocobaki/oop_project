#include "AbilityFactory.h"
#include "Heal.h"
#include "Level.h"
#include "LongShot.h"
#include "RoundStrike.h"
#include "Teleport.h"

#include <stdexcept>

std::unique_ptr<Ability> AbilityFactory::create(Robot& owner, AbilityType type, int upgrades) const {
	if(upgrades < 0){
		throw std::invalid_argument("Число улучшений не может быть отрицательным");
	}

	std::unique_ptr<Ability> ability;
	switch(type){
		case AbilityType::Heal:
			ability = std::make_unique<Heal>(owner);
			break;
		case AbilityType::RoundStrike:
			ability = std::make_unique<RoundStrike>(owner, level_.field(), level_.robot_storage());
			break;
		case AbilityType::LongShot:
			ability = std::make_unique<LongShot>(owner, level_.field(), level_.robot_storage());
			break;
		case AbilityType::Teleport:
			ability = std::make_unique<Teleport>(owner, level_.field(), level_.robot_storage(),
				level_.factory_storage());
			break;
		default:
			throw std::invalid_argument("Неизвестный тип способности");
	}

	for(int number = 0; number < upgrades; ++number){
		ability->upgrade();
	}
	return ability;
}