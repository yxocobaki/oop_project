#pragma once

#include "Status.h"

#include <cstddef>
#include <memory>
#include <vector>

class Cell {   
public:
    Cell(int cost);
    Cell(const Cell& other);
    Cell& operator=(Cell&& other) = default;

    static constexpr int kWall = -1;
    static constexpr int kMinCost = 1;
    static constexpr int kMaxCost = 4;

    
    void mark_known() { known_ = true; }
    void add_status(std::unique_ptr<Status> status);
    std::size_t status_count() const { return statuses_.size(); }
    std::vector<std::unique_ptr<Status>> copy_statuses() const;
    void remove_status(std::size_t index);

    int cost() const { return cost_; }
    bool is_passable() const { return cost_ != kWall; }
    bool is_known() const { return known_; }
    const Status& status(std::size_t index) const { return *statuses_.at(index); }

    static constexpr std::size_t kMaxStatuses = 2;

private:
    int cost_;
    bool known_ = false;
    std::vector<std::unique_ptr<Status>> statuses_;
    void require_correct_cost(int cost) const;
};