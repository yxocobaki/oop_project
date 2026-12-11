#pragma once

#include "Cell.h"
#include "Position.h"
#include "Item.h"

#include <memory>
#include <random>
#include <vector>
#include <optional>
#include <cstddef>

class Field {
public:
    static constexpr int kMinSize = 6;
	static constexpr int kMaxSize = 20;

	Field(int height, int width, unsigned int seed, std::optional<std::size_t> status_cell_count = std::nullopt);
	Field(std::vector<std::vector<Cell>> grid, unsigned int seed);
	Field(std::vector<std::vector<Cell>> grid, const std::mt19937& random_engine);
	bool has_connected_floor() const;

    std::vector<std::unique_ptr<Status>> trigger_cell_statuses(Position position);
    void observe(Position viewer, int radius);

    int height() const { return height_; }
    int width() const { return width_; }
    const Cell& get_cell(Position cell) const;
    bool is_inside(Position cell) const { return (0 <= cell.y && cell.y < height_) && (0 <= cell.x && cell.x < width_); }
    bool is_visible(Position viewer, Position cell, int radius) const;
    std::vector<Position> all_passable_cells() const; 
	const std::mt19937& random_engine() const { return generator_; }

private:
    static constexpr int kWallPercentage = 15; 
    static constexpr int kTwoStatusesPercentage = 15;
    static constexpr int kOneStatusPercentage = 30;
    static constexpr int kStatusTypeCount = 5;
    static constexpr int kItemTypeCount = 3;
    static constexpr int kCellBurningDuration = 2;
    static constexpr int kCellShieldValue = 10;
    
    static int require_correct_size(int size);

    int height_;
    int width_;
    std::vector<std::vector<Cell>> grid_; 
    std::mt19937 generator_;
    std::uniform_int_distribution<int> percent_roll_;

    void generate_grid(bool random_status_count);
	void place_status_cells(std::size_t count);
    void generate_cell_statuses(Cell& cell);
    int roll_status_count();
    std::unique_ptr<Status> create_random_status();
    std::unique_ptr<Item> create_random_item();
};