#pragma once

#include "Item.h"

class PowerModule : public Item {
public:
    ItemType type() const override { return ItemType::PowerModule; }
    void use(Robot& user) override;
    std::unique_ptr<Item> clone() const override { return std::make_unique<PowerModule>(*this); }
    std::string description() const override;

private:
    static constexpr int kBoostDuration = 3;
};