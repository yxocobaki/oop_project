#pragma once

#include "Ability.h"

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

class AbilityStorage {
public:
    void add(std::unique_ptr<Ability> ability);
    Ability& get(std::size_t index) const;
    std::unique_ptr<Ability> extract(std::size_t index);
    std::size_t size() const { return abilities_.size(); }
    bool contains_same_type(const Ability& ability) const;
    std::string description() const;

private:
    void require_valid_index(std::size_t index) const;

    std::vector<std::unique_ptr<Ability>> abilities_;
};