#include "Cell.h"

#include <stdexcept>
#include <utility>

void Cell::require_correct_cost(int cost) const {
    if(cost != kWall && (cost < kMinCost || cost > kMaxCost)){
        throw std::invalid_argument("Проходимость клетки -1 или от 1 до 4");
    }
}

void Cell::add_status(std::unique_ptr<Status> status){
    if(status == nullptr){
        throw std::invalid_argument("Передан пустой статус");
    }
    if(!is_passable()){
        throw std::invalid_argument("На стену нельзя наложить статус");
    }
    if(statuses_.size() >= kMaxStatuses){
        throw std::invalid_argument("На клетке уже максимальное количество статусов");
    }
    statuses_.push_back(std::move(status));
}

std::vector<std::unique_ptr<Status>> Cell::copy_statuses() const {
    std::vector<std::unique_ptr<Status>> copies;
    for(const std::unique_ptr<Status>& status : statuses_){
        copies.push_back(status->clone());
    }
    return copies;
}

void Cell::remove_status(std::size_t index){
    if(index >= statuses_.size()){
        throw std::out_of_range("На клетке нет статуса с таким номером");
    }
    statuses_.erase(statuses_.begin() + index);
}

Cell::Cell(int cost) {
    require_correct_cost(cost);
    cost_ = cost;
}

Cell::Cell(const Cell& other)
    : cost_(other.cost_),
    known_(other.known_),
    statuses_(other.copy_statuses())
{}