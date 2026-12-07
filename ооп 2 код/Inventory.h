#pragma once

#include "Item.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class Inventory {
public:
    void add(std::unique_ptr<Item> item);
    void use(std::size_t index, Robot& user);
    std::size_t size() const { return items_.size(); }
    std::string description() const;

private:
    std::vector<std::unique_ptr<Item>> items_;
};