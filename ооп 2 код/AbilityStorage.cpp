#include "AbilityStorage.h"

#include <stdexcept>
#include <typeinfo>
#include <utility>

void AbilityStorage::add(std::unique_ptr<Ability> ability){
    if(ability == nullptr){
        throw std::invalid_argument("Передана пустая способность");
    }
    if(contains_same_type(*ability)){
        throw std::invalid_argument("Такая способность уже есть");
    }
    abilities_.push_back(std::move(ability));
}

Ability& AbilityStorage::get(std::size_t index) const {
    require_valid_index(index);
    return *abilities_[index];
}

std::unique_ptr<Ability> AbilityStorage::extract(std::size_t index){
    require_valid_index(index);
    std::unique_ptr<Ability> ability = std::move(abilities_[index]);
    abilities_.erase(abilities_.begin() + index);
    return ability;
}

void AbilityStorage::require_valid_index(std::size_t index) const {
    if(index >= abilities_.size()){
        throw std::out_of_range("Способности с таким номером нет");
    }
}

std::string AbilityStorage::description() const {
    std::string result;
    for(std::size_t i = 0; i < abilities_.size(); ++i){
        result += "  " + std::to_string(i + 1) + ") " + abilities_[i]->description() + "\n";
    }
    return result;
}

bool AbilityStorage::contains_same_type(const Ability& ability) const {
    for(const std::unique_ptr<Ability>& existing : abilities_){
        if(typeid(*existing) == typeid(ability)){
            return true;
        }
    }
    return false;
}