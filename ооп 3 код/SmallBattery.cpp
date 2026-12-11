#include "SmallBattery.h"
#include "Robot.h"

void SmallBattery::use(Robot& user){
    user.generate_energy(kEnergyAmount);
}

std::string SmallBattery::description() const {
    return "Малая батарея (+" + std::to_string(kEnergyAmount) + " энергии)";
}