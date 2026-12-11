#pragma once

#include "Item.h"

class FirstAidKit : public Item {
public:
	ItemType type() const override { return ItemType::FirstAidKit; }
    void use(Robot& user) override;
    std::unique_ptr<Item> clone() const override { return std::make_unique<FirstAidKit>(*this); }
    std::string description() const override;

private:
    static constexpr int kHealAmount = 40;
};