#include "RobotPlacer.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <vector>

RobotPlacer::RobotPlacer(unsigned int seed)
    : generator_(seed)
{}

bool RobotPlacer::is_far_enough(Position candidate, const std::vector<Position>& cells, std::size_t taken_count) const {
    for (std::size_t i = 0; i < taken_count; ++i) {
        int distance = std::abs(candidate.x - cells[i].x) + std::abs(candidate.y - cells[i].y);
        if (distance < kMinEnemyDistance) {
            return false;
        }
    }
    return true;
}

bool RobotPlacer::can_place_factory(const Field& field, Position top_left, const std::vector<Position>& cells, std::size_t taken_count) const {
    for(int dy = 0; dy < RobotFactory::kSize; ++dy){
        for(int dx = 0; dx < RobotFactory::kSize; ++dx){
            Position cell{top_left.x + dx, top_left.y + dy};
            if(!field.is_inside(cell) || !field.get_cell(cell).is_passable() || !is_far_enough(cell, cells, taken_count)){
                return false;
            }
        }
    }
    return true;
}

Robot* RobotPlacer::place(const Field& field, RobotStorage& robot_storage, FactoryStorage& factory_storage, int enemy_rank){
    std::vector<Position> cells = field.all_passable_cells();
    if(cells.size() < 2){
        throw std::invalid_argument("Недостаточно места для размещения роботов");
    }
    std::shuffle(cells.begin(), cells.end(), generator_);
    
    int cell_count = static_cast<int>(cells.size());

    robot_storage.place_robot(std::make_unique<Robot>(kPlayerRank, RobotType::Player), cells[0]);
    Robot* player = robot_storage.robot_at(cells[0]);
    std::size_t next = 1;
    
    int ally_count = number_of_allies(cell_count);
    for (int i = 0; i < ally_count && next < cells.size(); ++i, ++next) {
        robot_storage.place_robot(std::make_unique<Robot>(kAllyRank, RobotType::Ally), cells[next]);
    }
    std::size_t taken_count = next;

    bool has_factory = false;
    for(std::size_t i = next; i < cells.size() && !has_factory; ++i){
        if(can_place_factory(field, cells[i], cells, taken_count)){
            factory_storage.add_factory(RobotFactory(cells[i], kFactorySpawnInterval, kFactoryHealth));
            has_factory = true;
        }
    }

    int enemy_count = number_of_enemies(cell_count);
    int placed_enemies = 0;
    for (; next < cells.size() && placed_enemies < enemy_count; ++next) {
        if(factory_storage.has_factory_at(cells[next])){
            continue;
        }
        if (is_far_enough(cells[next], cells, taken_count)) {
            robot_storage.place_robot(std::make_unique<Robot>(enemy_rank, RobotType::Enemy), cells[next]);
            ++placed_enemies;
        }
    }

    if(placed_enemies == 0 && !has_factory){
        throw std::invalid_argument("Не удалось разместить врагов");
    }
    return player;
}