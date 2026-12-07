#include "PowerModule.h"
#include "AttackBooster.h"
#include "Robot.h"

void PowerModule::use(Robot& user){
    user.apply_status(std::make_unique<AttackBooster>(kBoostDuration));
}

std::string PowerModule::description() const {
    return "Силовой модуль (усиление атаки на " + std::to_string(kBoostDuration) + " хода)";
}