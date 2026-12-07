#include "ItemPickup.h"
#include "Robot.h"

#include <stdexcept>
#include <utility>

ItemPickup::ItemPickup(std::unique_ptr<Item> item)
    : item_(std::move(item))
{
    if(item_ == nullptr){
        throw std::invalid_argument("Статус получения предмета должен содержать предмет");
    }
}

ItemPickup::ItemPickup(const ItemPickup& other)
    : item_(other.item_ == nullptr ? nullptr : other.item_->clone())
{}

void ItemPickup::on_apply(Robot& robot){
    robot.receive_item(std::move(item_));
}

std::string ItemPickup::description() const {
    return "Получение предмета: " + item_->description();
}