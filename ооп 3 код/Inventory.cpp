#include "Inventory.h"

#include <stdexcept>
#include <utility>

void Inventory::add(std::unique_ptr<Item> item){
    if(item == nullptr){
        throw std::invalid_argument("Передан пустой предмет");
    }
    items_.push_back(std::move(item));
}

void Inventory::use(std::size_t index, Robot& user){
    if(index >= items_.size()){
        throw std::out_of_range("Предмета с таким номером нет");
    }
    std::unique_ptr<Item> item = std::move(items_[index]);
    items_.erase(items_.begin() + index);
    item->use(user);
}

std::string Inventory::description() const {
    std::string result;
    for(std::size_t i = 0; i < items_.size(); ++i){
        result += "  " + std::to_string(i + 1) + ") " + items_[i]->description() + "\n";
    }
    return result;
}