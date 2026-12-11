#include "FixedLevelGenerator.h"

#include <exception>
#include <fstream>
#include <stdexcept>
#include <utility>

FixedLevelGenerator::FixedLevelGenerator(std::vector<std::string> paths)
	: paths_(std::move(paths))
{
	if(paths_.empty()){
		throw std::invalid_argument("Нужно указать хотя бы один файл уровня");
	}
}

bool FixedLevelGenerator::has_level(std::size_t level_number) const {
	return level_number > 0 && level_number <= paths_.size();
}

Field FixedLevelGenerator::read_field(std::istream& input, unsigned int seed) const {
	int height;
	int width;
	if(!(input >> height >> width) || height < Field::kMinSize || height > Field::kMaxSize
		|| width < Field::kMinSize || width > Field::kMaxSize){
		throw std::runtime_error("Некорректные размеры поля");
	}

	std::vector<std::vector<Cell>> grid(height);
	for(std::vector<Cell>& row : grid){
		std::string symbols;
		if(!(input >> symbols) || symbols.size() != static_cast<std::size_t>(width)){
			throw std::runtime_error("Некорректная строка поля");
		}
		for(char symbol : symbols){
			if(symbol != '#' && (symbol < '1' || symbol > '4')){
				throw std::runtime_error("Неизвестный символ клетки");
			}
			row.emplace_back(symbol == '#' ? Cell::kWall : symbol - '0');
		}
	}
	return Field(std::move(grid), seed);
}

void FixedLevelGenerator::read_factory(std::istream& input, Position position, const Field& field,
	const RobotStorage& robots, FactoryStorage& factories) const
{
	int interval;
	int health;
	if(!(input >> interval >> health)){
		throw std::runtime_error("Не удалось прочитать параметры завода");
	}

	for(int dy = 0; dy < RobotFactory::kSize; ++dy){
		for(int dx = 0; dx < RobotFactory::kSize; ++dx){
			Position cell{position.x + dx, position.y + dy};
			if(!field.is_inside(cell) || !field.get_cell(cell).is_passable()
				|| robots.robot_at(cell) != nullptr || factories.has_factory_at(cell)){
				throw std::runtime_error("Завод должен занимать свободную область 2×2");
			}
		}
	}
	factories.add_factory(RobotFactory(position, interval, health));
}

Level FixedLevelGenerator::generate(std::size_t level_number, unsigned int seed, Difficulty difficulty) const {
	if(!has_level(level_number)){
		throw std::out_of_range("Уровня с таким номером нет");
	}

	const std::string& path = paths_[level_number - 1];
	std::ifstream input(path);
	if(!input){
		throw std::runtime_error("Не удалось открыть " + path);
	}

	try{
		Field field = read_field(input, seed + static_cast<unsigned int>(level_number - 1));
		RobotStorage robots;
		FactoryStorage factories;
		Robot* player = nullptr;
		bool has_enemy = false;

		std::string entity;
		while(input >> entity){
			Position position{};
			if(!(input >> position.x >> position.y) || !field.is_inside(position)
				|| !field.get_cell(position).is_passable() || robots.robot_at(position) != nullptr
				|| factories.has_factory_at(position)){
				throw std::runtime_error("Некорректная позиция объекта " + entity);
			}
			if(entity == "factory"){
				read_factory(input, position, field, robots, factories);
				continue;
			}

			RobotType type;
			if(entity == "player" && player == nullptr){
				type = RobotType::Player;
			}
			else if(entity == "enemy"){
				type = RobotType::Enemy;
			}
			else if(entity == "ally"){
				type = RobotType::Ally;
			}
			else{
				throw std::runtime_error("Неизвестный объект или второй игрок " + entity);
			}

			int rank;
			if(!(input >> rank) || rank < 1 || rank > 1000){
				throw std::runtime_error("Ранг робота должен быть от 1 до 1000");
			}

			if(type == RobotType::Enemy){
				rank += static_cast<int>(difficulty);
			}
			robots.place_robot(std::make_unique<Robot>(rank, type), position);
			if(type == RobotType::Player){
				player = robots.robot_at(position);
			}
			has_enemy = has_enemy || type == RobotType::Enemy;
		}

		if(!input.eof() || input.bad() || player == nullptr || (!has_enemy && !factories.has_alive())){
			throw std::runtime_error("Уровень должен содержать игрока и хотя бы одного врага или завод");
		}
		return Level(std::move(field), std::move(robots), std::move(factories), player);
	}
	catch(const std::exception& error){
		throw std::runtime_error(path + " — " + error.what());
	}
}