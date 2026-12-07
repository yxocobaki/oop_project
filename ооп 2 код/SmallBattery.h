#pragma once

#include "Item.h"

class SmallBattery : public Item {
public:
    void use(Robot& user) override;
    std::unique_ptr<Item> clone() const override { return std::make_unique<SmallBattery>(*this); }
    std::string description() const override;

private:
    static constexpr int kEnergyAmount = 30;
};