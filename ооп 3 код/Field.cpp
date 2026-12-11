#include "Field.h"
#include "Burning.h"
#include "FirstAidKit.h"
#include "ItemPickup.h"
#include "Overload.h"
#include "PowerModule.h"
#include "Shield.h"
#include "Slow.h"
#include "SmallBattery.h"

#include <vector>
#include <stdexcept>
#include <random>
#include <cstdlib>
#include <algorithm>
#include <utility>

int Field::require_correct_size(int size){
    if(size < kMinSize || size > kMaxSize){
        throw std::invalid_argument("Значение должно принадлежать диапазону");
    }
    return size;
}

const Cell& Field::get_cell(Position cell) const{
    if(not is_inside(cell)){
        throw std::invalid_argument("Клетка должна быть внутри поля");
    }
    return grid_[cell.y][cell.x];
}

std::vector<Position> Field::all_passable_cells() const {
    std::vector<Position> result;
    for(int y = 0; y < height_; ++y){
        for(int x = 0; x < width_; ++x){
            if(get_cell(Position{x, y}).is_passable()){
                result.push_back(Position{x, y});
            }
        }
    }

    return result;
}

bool Field::is_visible(Position viewer, Position cell, int radius) const {
    return std::abs(viewer.x - cell.x) <= radius && std::abs(viewer.y - cell.y) <= radius;
}

void Field::observe(Position viewer, int radius){
    for(int y = 0; y < height_; ++y){
        for(int x = 0; x < width_; ++x){
            if(is_visible(viewer, Position{x, y}, radius)){
                grid_[y][x].mark_known();
            }
        }
    }
}

int Field::roll_status_count(){
    int roll = percent_roll_(generator_);
    if(roll <= kTwoStatusesPercentage){
        return 2;
    }
    if(roll <= kTwoStatusesPercentage + kOneStatusPercentage){
        return 1;
    }
    return 0;
}

std::unique_ptr<Item> Field::create_random_item(){
    std::uniform_int_distribution<int> type_roll(0, kItemTypeCount - 1);
    switch(type_roll(generator_)){
        case 0:
            return std::make_unique<FirstAidKit>();
        case 1:
            return std::make_unique<SmallBattery>();
        default:
            return std::make_unique<PowerModule>();
    }
}

std::unique_ptr<Status> Field::create_random_status(){
    std::uniform_int_distribution<int> type_roll(0, kStatusTypeCount - 1);
    switch(type_roll(generator_)){
        case 0:
            return std::make_unique<Slow>();
        case 1:
            return std::make_unique<Overload>();
        case 2:
            return std::make_unique<Burning>(kCellBurningDuration);
        case 3:
            return std::make_unique<Shield>(kCellShieldValue);
        default:
            return std::make_unique<ItemPickup>(create_random_item());
    }
}

void Field::generate_cell_statuses(Cell& cell){
    int status_count = roll_status_count();
    for(int i = 0; i < status_count; ++i){
        cell.add_status(create_random_status());
    }
}

std::vector<std::unique_ptr<Status>> Field::trigger_cell_statuses(Position position){
    std::vector<std::unique_ptr<Status>> statuses = get_cell(position).copy_statuses();
    if(!statuses.empty()){
        std::uniform_int_distribution<std::size_t> index_roll(0, statuses.size() - 1);
        grid_[position.y][position.x].remove_status(index_roll(generator_));
    }
    return statuses;
}

void Field::generate_grid(bool random_status_count){
    std::uniform_int_distribution<int> cost_roll(Cell::kMinCost, Cell::kMaxCost);
    for(int y = 0; y < height_; ++y){
        for(int x = 0; x < width_; ++x){
            int roll = percent_roll_(generator_);
            if(roll <= kWallPercentage){
                grid_[y][x] = Cell(Cell::kWall);
            }
            else{
                int cost = cost_roll(generator_);
                grid_[y][x] = Cell(cost);
                if(random_status_count){
					generate_cell_statuses(grid_[y][x]);
				}
            }
        }
    }
}

void Field::place_status_cells(std::size_t count){
	std::vector<Position> positions = all_passable_cells();
	std::shuffle(positions.begin(), positions.end(), generator_);
	count = std::min(count, positions.size());

	std::uniform_int_distribution<int> second_status_roll(1, 3);
	for(std::size_t index = 0; index < count; ++index){
		const Position position = positions[index];
		Cell& cell = grid_[position.y][position.x];
		cell.add_status(create_random_status());
		if(second_status_roll(generator_) == 1){
			cell.add_status(create_random_status());
		}
	}
}

bool Field::has_connected_floor() const {
	const std::vector<Position> passable_cells = all_passable_cells();
	if(passable_cells.empty()){
		return false;
	}

	std::vector<std::vector<bool>> visited(height_, std::vector<bool>(width_, false));
	const Position start = passable_cells.front();
	std::vector<Position> reachable{start};
	visited[start.y][start.x] = true;

	for(std::size_t index = 0; index < reachable.size(); ++index){
		const Position current = reachable[index];
		const Position neighbors[] = {
			{current.x - 1, current.y},
			{current.x + 1, current.y},
			{current.x, current.y - 1},
			{current.x, current.y + 1}
		};

		for(Position neighbor : neighbors){
			if(is_inside(neighbor) && !visited[neighbor.y][neighbor.x] && get_cell(neighbor).is_passable()){
				visited[neighbor.y][neighbor.x] = true;
				reachable.push_back(neighbor);
			}
		}
	}
	return reachable.size() == passable_cells.size();
}

Field::Field(int height, int width, unsigned int seed,
	std::optional<std::size_t> status_cell_count)
	: height_(require_correct_size(height)),
	width_(require_correct_size(width)),
	grid_(height_, std::vector<Cell>(width_, Cell(Cell::kMinCost))),
	generator_(seed),
	percent_roll_(1, 100)
{
	generate_grid(!status_cell_count.has_value());
	if(status_cell_count){
		place_status_cells(*status_cell_count);
	}
}

Field::Field(std::vector<std::vector<Cell>> grid, unsigned int seed)
	: Field(std::move(grid), std::mt19937(seed))
{}

Field::Field(std::vector<std::vector<Cell>> grid, const std::mt19937& random_engine)
	: height_(require_correct_size(static_cast<int>(grid.size()))),
	width_(require_correct_size(static_cast<int>(grid.front().size()))),
	grid_(std::move(grid)),
	generator_(random_engine),
	percent_roll_(1, 100)
{
	for(const std::vector<Cell>& row : grid_){
		if(row.size() != static_cast<std::size_t>(width_)){
			throw std::invalid_argument("Строки поля должны быть одинаковой длины");
		}
	}
}