#pragma once

#include "ItemType.h"

#include <memory>
#include <string>

class Robot;

class Item {
public:
    virtual ~Item() = default;

    virtual ItemType type() const = 0;
    virtual void use(Robot& user) = 0;
    virtual std::unique_ptr<Item> clone() const = 0;
    virtual std::string description() const = 0;
};