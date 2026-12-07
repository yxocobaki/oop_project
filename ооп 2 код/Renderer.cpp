#include "Renderer.h"

#include <iostream>
#include <iomanip>

std::string Renderer::symbol_for_robot(const Robot& robot) const {
    switch(robot.type()){
        case RobotType::Player: 
            return "\033[32mP\033[0m";
        case RobotType::Ally:   
            return "\033[34mA\033[0m";
        case RobotType::Enemy:  
            return "\033[31mE\033[0m";
        default:                
            return "\033[37m?\033[0m";
    }
}

std::string Renderer::symbol_for_known_cell(Position position, const Field& field, const FactoryStorage& factory_storage, bool is_visible) const {
    const Cell& cell = field.get_cell(position);
    std::string color;
    std::string text;
    if(factory_storage.has_factory_at(position)){
        color = "\033[1;35m";
        text = "F";
    }
    else if(!cell.is_passable()){
        color = "\033[1;37m";
        text = "#";
    }
    else{
        text = std::to_string(cell.cost());
    }
    if(!is_visible){
        color = "\033[90m";
    }
    return color + text + "\033[0m";
}

std::string Renderer::symbol_for_visible_cell(Position position, const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage) const {
    Robot* robot = robot_storage.robot_at(position);
    if(robot != nullptr){
        return symbol_for_robot(*robot);
    }
    return symbol_for_known_cell(position, field, factory_storage, true);
}

void Renderer::switch_display_mode(){
    int next_mode = (static_cast<int>(display_mode_) + 1) % kDisplayModeCount;
    display_mode_ = static_cast<DisplayMode>(next_mode);
}

std::string Renderer::highlight_color(Position position, const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage, bool is_visible) const {
    switch(display_mode_){
        case DisplayMode::Enemies: {
            Robot* robot = is_visible ? robot_storage.robot_at(position) : nullptr;
            bool is_enemy_robot = robot != nullptr && robot->type() == RobotType::Enemy;
            return is_enemy_robot || factory_storage.has_factory_at(position) ? kEnemyHighlight : "";
        }
        case DisplayMode::Impassable:
            return !field.get_cell(position).is_passable() || factory_storage.has_factory_at(position) ? kImpassableCellHighlight : "";
        case DisplayMode::StatusCells:
            return field.get_cell(position).status_count() > 0 ? kStatusCellHighlight : "";
        default:
            return "";
    }
}

std::string Renderer::display_mode_name() const {
    switch(display_mode_){
        case DisplayMode::Enemies:
            return "подсветка врагов";
        case DisplayMode::Impassable:
            return "подсветка непроходимых клеток";
        case DisplayMode::StatusCells:
            return "подсветка клеток со статусами";
        default:
            return "стандартный";
    }
}

void Renderer::render_result(GameResult result) const {
    switch(result){
        case GameResult::Win:  
            std::cout << "Вы победили!\n"; 
            return;
        case GameResult::Lose: 
            std::cout << "Вы проиграли!\n"; 
            return;
        case GameResult::Quit: 
            std::cout << "Игра прервана!\n"; 
            return;
    }
}

void Renderer::render_notice(ActionResult result) const {
    switch(result){
        case ActionResult::NotEnoughSpeed:  
            std::cout << "\nНедостаточно скорости для шага в этом направлении!\n"; 
            return;
        case ActionResult::NotEnoughEnergy: 
            std::cout << "\nНедостаточно энергии для этого действия!\n"; 
            return;
        case ActionResult::Skipped:         
            std::cout << "\nХод пропущен\n"; 
            return;
        case ActionResult::MovementBlocked:
            std::cout << "\nВы замедлены и не можете передвигаться в этот ход!\n";
            return;
        case ActionResult::AbilityBlocked:
            std::cout << "\nПерегрузка! Способность не сработала\n";
            return;
        case ActionResult::AbilityFailed:
            std::cout << "\nСпособность не сработала: нет подходящей цели\n";
            return;
        case ActionResult::AbilityUsed:
            std::cout << "\nСпособность применена\n";
            return;
        case ActionResult::ItemUsed:
            std::cout << "\nПредмет использован\n";
            return;
        case ActionResult::InventoryEmpty:
            std::cout << "\nИнвентарь пуст\n";
            return;
        default: return;
    }
}

void Renderer::render_options(const std::string& title, const std::string& options) const {
    std::cout << "\n" << title << ":\n" << options;
}

void Renderer::render_rank_promotion(int new_rank) const {
    std::cout << "\nНовый ранг: " << new_rank << "!\n";
}

void Renderer::render_upgrade(const Ability& ability) const {
    std::cout << "Улучшено: " << ability.description() << "\n";
}

void Renderer::render(const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage, const Robot& player) const {
    Position viewer = robot_storage.position_of(&player);
    std::cout << "\n\n" << std::setw(kCellWidth) << " ";
    std::cout << "Режим отображения (v): " << display_mode_name() << "\n   ";
    for(int x = 0; x < field.width(); ++x){
        std::cout << kCoordinateColor << std::setw(kCellWidth) << x << kResetColor;
    }
    std::cout << "\n";
    for(int y = 0; y < field.height(); ++y){
        std::cout << kCoordinateColor << std::setw(kCellWidth) << y << kResetColor;
        for(int x = 0; x < field.width(); ++x){
            std::cout << std::string(kCellWidth - 1, ' ');
            Position position{x, y};
            if(field.is_visible(viewer, position, player.field_of_view())){
                std::cout << highlight_color(position, field, robot_storage, factory_storage, true);
                std::cout << symbol_for_visible_cell(position, field, robot_storage, factory_storage);
            }
            else if(field.get_cell(position).is_known()){
                std::cout << highlight_color(position, field, robot_storage, factory_storage, false);
                std::cout << symbol_for_known_cell(position, field, factory_storage, false);
            }
            else{
                std::cout << symbol_for_hidden();
            }
        }
        std::cout << "\n";
    }
    std::cout << "Ранг: " << player.rank() << ", опыта до следующего ранга: " << player.experience_threshold() - player.experience() << "\n";
    std::cout << "Остаток здоровья: " << player.health() << "/" << player.max_health() << "\n";
    std::cout << "Остаток энергии: " << player.energy() << "/" << player.max_energy() << "\n";
    std::cout << "Всего атаки: " << player.attack() << "\n";
    std::cout << "Остаток очков скорости: " << player.speed() << "/" << player.max_speed() << "\n";
    std::string statuses = player.status_description();
    std::cout << "Статусы: " << (statuses.empty() ? "нет" : statuses) << "\n";
    std::string items = player.inventory_description();
    std::cout << "Инвентарь:" << (items.empty() ? " пуст\n" : "\n" + items);
    std::string abilities = player.ability_description();
    std::cout << "Способности:" << (abilities.empty() ? " нет\n" : "\n" + abilities) << "\n"; 
}