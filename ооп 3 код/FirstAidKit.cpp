#include "FirstAidKit.h"
#include "Robot.h"

void FirstAidKit::use(Robot& user){
    user.heal(kHealAmount);
}

std::string FirstAidKit::description() const {
    return "Аптечка (+" + std::to_string(kHealAmount) + " здоровья)";
}