#include "Renderer.h"

#include <iostream>
#include <iomanip>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>


std::string Renderer::symbol_for_robot(const Robot& robot) const {
	switch(robot.type()){
		case RobotType::Player:
			return format_symbol("player", 'P', "\033[32m");
		case RobotType::Ally:
			return format_symbol("ally", 'A', "\033[34m");
		case RobotType::Enemy:
			return format_symbol("enemy", 'E', "\033[31m");
		default:
			return format_symbol("hidden", '?', "\033[37m");
	}
}

std::string Renderer::symbol_for_known_cell(Position position, const Field& field,
	const FactoryStorage& factory_storage, bool is_visible) const
{
	const char* known_color = "\033[90m";
	if(factory_storage.has_factory_at(position)){
		return format_symbol("factory", 'F', is_visible ? "\033[1;35m" : known_color);
	}

	const Cell& cell = field.get_cell(position);
	if(!cell.is_passable()){
		return format_symbol("wall", '#', is_visible ? "\033[1;37m" : known_color);
	}

	const char symbol = static_cast<char>('0' + cell.cost());
	return format_symbol(std::string("cell_") + symbol, symbol, is_visible ? "" : known_color);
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
        case ActionResult::HitByWall:
			std::cout << "\nКлетка непроходима.\n";
			return;
		case ActionResult::OutOfBounds:
			std::cout << "\nНельзя выйти за границы поля.\n";
			return;
		case ActionResult::InvalidCommand:
			std::cout << "\nНеверная команда.\n";
			return;
		case ActionResult::AbilityLearned:
			std::cout << "\nСпособность изучена.\n";
			return;
		case ActionResult::AbilityUpgraded:
			std::cout << "\nСпособность улучшена.\n";
			return;
		case ActionResult::AbilityLimitReached:
			std::cout << "\nВ этом ходу способность уже использована.\n";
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

void Renderer::render_prompt(const std::string& text) const {
	std::cout << text << std::flush;
}

void Renderer::render_modifiers(const std::vector<GameModifier>& modifiers) const {
	if(modifiers.empty()){
		return;
	}

	std::cout << "\nМодификаторы партии\n";
	for(GameModifier modifier : modifiers){
		switch(modifier){
			case GameModifier::OneAbilityPerTurn:
				std::cout << "- Одна способность за ход\n";
				break;
			case GameModifier::RandomStatusPerTurn:
				std::cout << "- Случайный статус в начале каждого хода\n";
				break;
			case GameModifier::KeepStatuses:
				std::cout << "- Статусы сохраняются между уровнями\n";
				break;
			case GameModifier::NoAbilityUpgrade:
				std::cout << "- Улучшение способностей за ранг недоступно\n";
				break;
		}
	}
}

std::string Renderer::format_symbol(const std::string& entity, char symbol, std::string color) const {
	const AppearanceTable::const_iterator appearance = appearances_.find({display_mode_, entity});
	if(appearance != appearances_.end()){
		symbol = appearance->second.first;
		color = appearance->second.second;
	}
	return color + symbol + kResetColor;
}

Renderer Renderer::create_from_file(const std::string& path){
	Renderer renderer;
	try{
		renderer.load_style(path);
	}
	catch(const std::runtime_error& error){
		renderer.render_prompt(std::string(error.what()) + ". Используется стандартное оформление.\n");
	}
	return renderer;
}

void Renderer::load_style(const std::string& path){
	const std::map<std::string, DisplayMode> modes{
		{"standard", DisplayMode::Standard},
		{"enemies", DisplayMode::Enemies},
		{"impassable", DisplayMode::Impassable},
		{"status", DisplayMode::StatusCells}};

	const std::set<std::string> entities{
		"player", "ally", "enemy", "factory", "wall", "hidden",
		"cell_1", "cell_2", "cell_3", "cell_4"};

	const std::map<std::string, std::string> colors{
		{"none", ""},
		{"black", "\033[30m"},
		{"red", "\033[31m"},
		{"green", "\033[32m"},
		{"yellow", "\033[33m"},
		{"blue", "\033[34m"},
		{"magenta", "\033[35m"},
		{"cyan", "\033[36m"},
		{"white", "\033[37m"},
		{"gray", "\033[90m"}};

	std::ifstream input(path);
	if(!input){
		throw std::runtime_error("Не удалось открыть " + path);
	}

	AppearanceTable loaded;
	std::string line;
	std::size_t line_number = 0;
	while(std::getline(input, line)){
		++line_number;
		std::istringstream row(line);
		std::string mode_name;
		if(!(row >> mode_name)){
			continue;
		}

		std::string entity;
		std::string symbol;
		std::string color_name;
		std::string extra;
		const std::string location = path + ", строка " + std::to_string(line_number);

		if(!(row >> entity >> symbol >> color_name) || (row >> extra)){
			throw std::runtime_error("Ожидались режим, объект, символ и цвет — " + location);
		}
		if(symbol != "space" && (symbol.size() != 1 || symbol[0] < '!' || symbol[0] > '~')){
			throw std::runtime_error("Некорректный символ — " + location);
		}

		const std::map<std::string, DisplayMode>::const_iterator mode = modes.find(mode_name);
		const std::map<std::string, std::string>::const_iterator color = colors.find(color_name);
		if(mode == modes.end() || !entities.contains(entity) || color == colors.end()){
			throw std::runtime_error("Неизвестный режим, объект или цвет — " + location);
		}

		const char glyph = symbol == "space" ? ' ' : symbol[0];
		if(!loaded.emplace(StyleKey{mode->second, entity}, Appearance{glyph, color->second}).second){
			throw std::runtime_error("Повторное назначение оформления — " + location);
		}
	}

	if(!input.eof() || input.bad()){
		throw std::runtime_error("Не удалось прочитать " + path);
	}
	appearances_.swap(loaded);
}

void Renderer::render(const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage, const Robot& player) const {
    Position viewer = robot_storage.position_of(&player);
    std::cout << "\n\n" << std::setw(kCellWidth) << " ";
    std::cout << "Режим отображения: " << display_mode_name() << "\n   ";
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