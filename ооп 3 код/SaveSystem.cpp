#include "SaveSystem.h"
#include "Level.h"
#include "Session.h"
#include "AbilityFactory.h"
#include "AttackBooster.h"
#include "Burning.h"
#include "FirstAidKit.h"
#include "ItemPickup.h"
#include "Overload.h"
#include "PowerModule.h"
#include "Shield.h"
#include "Slow.h"
#include "SmallBattery.h"

#include <charconv>
#include <limits>
#include <set>
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <system_error>
#include <vector>

void SaveSystem::save(const Level& level, const Session& session, GameMode mode, std::size_t level_number, unsigned int seed, const std::filesystem::path& path) const {
	if(session.phase() != GamePhase::PlayerTurn){
		throw std::logic_error("Сохранение доступно во время хода игрока");
	}

	std::filesystem::path temporary_path = path;
	temporary_path += ".tmp";
	std::ofstream output(temporary_path);
	if(!output){
		throw std::runtime_error("Не удалось открыть временный файл");
	}

	try{
		const Field& field = level.field();
		output << "OOP3_SAVE 3\n";
		output << "game " << static_cast<int>(mode) << ' ' << level_number << ' ' << seed << '\n';
		output << "difficulty " << static_cast<int>(session.difficulty()) << '\n';
		output << "modifiers " << session.modifiers().size();
		for(GameModifier modifier : session.modifiers()){
			output << ' ' << static_cast<int>(modifier);
		}
		output << '\n';
		output << "ability_used " << session.ability_used_this_turn() << '\n';
		output << "field " << field.height() << ' ' << field.width() << '\n';
		output << "field_rng " << field.random_engine() << '\n';
		output << "session_rng " << session.random_engine() << '\n';

		write_cells(output, field);
		write_robots(output, level);
		write_factories(output, level.factory_storage());
		output << "end\n";

		output.close();
		if(!output){
			throw std::runtime_error("Не удалось записать файл сохранения");
		}
		std::filesystem::rename(temporary_path, path);
	}
	catch(...){
		if(output.is_open()){
			output.close();
		}
		std::error_code error;
		std::filesystem::remove(temporary_path, error);
		throw;
	}
}

template<class Owner>
void SaveSystem::write_statuses(std::ostream& output, const Owner& owner) const {
	std::vector<const Status*> active_statuses;
	for(std::size_t index = 0; index < owner.status_count(); ++index){
		const Status& status = owner.status(index);
		if(!status.is_expired()){
			active_statuses.push_back(&status);
		}
	}

	output << "statuses " << active_statuses.size();
	for(const Status* status : active_statuses){
		output << ' ' << static_cast<int>(status->type()) << ' ' << status->state_value();
	}
	output << '\n';
}

void SaveSystem::write_cells(std::ostream& output, const Field& field) const {
	output << "cells\n";
	for(int y = 0; y < field.height(); ++y){
		for(int x = 0; x < field.width(); ++x){
			const Cell& cell = field.get_cell({x, y});
			output << "cell " << cell.cost() << ' ' << cell.is_known() << '\n';
			write_statuses(output, cell);
		}
	}
}

void SaveSystem::write_robots(std::ostream& output, const Level& level) const {
	const RobotStorage& storage = level.robot_storage();
	const std::vector<Robot*> robots = storage.all_robots();
	output << "robots " << robots.size() << '\n';

	for(const Robot* robot : robots){
		const Position position = storage.position_of(robot);
		output << "position " << position.x << ' ' << position.y << '\n';
		write_robot(output, *robot);
	}
}

void SaveSystem::write_robot(std::ostream& output, const Robot& robot) const {
	output << "robot " << static_cast<int>(robot.type()) << ' ' << robot.rank() << ' '
		<< robot.health() << ' ' << robot.energy() << ' ' << robot.speed() << ' '
		<< robot.experience() << '\n';

	output << "abilities " << robot.ability_count() << '\n';
	for(std::size_t index = 0; index < robot.ability_count(); ++index){
		const Ability& ability = robot.ability(index);
		output << "ability " << static_cast<int>(ability.type()) << ' ' << ability.upgrade_count() << '\n';
	}

	write_statuses(output, robot);
	output << "items " << robot.item_count();
	for(std::size_t index = 0; index < robot.item_count(); ++index){
		output << ' ' << static_cast<int>(robot.item(index).type());
	}
	output << '\n';
}

void SaveSystem::write_factories(std::ostream& output, const FactoryStorage& storage) const {
	const std::vector<RobotFactory>& factories = storage.all_factories();
	const std::ptrdiff_t active_count = std::count_if(factories.begin(), factories.end(), [](const RobotFactory& factory){ return !factory.is_destroyed(); });
	output << "factories " << active_count << '\n';

	for(const RobotFactory& factory : factories){
		if(!factory.is_destroyed()){
			const Position position = factory.top_left_cell();
			output << "factory " << position.x << ' ' << position.y << ' ' << factory.health() << ' '
				<< factory.spawn_interval() << ' ' << factory.round_counter() << '\n';
		}
	}
}

void SaveSystem::expect(std::istream& input, const char* expected) const {
	std::string token;
	if(!(input >> token) || token != expected){
		throw std::runtime_error(std::string("Ожидалась запись ") + expected);
	}
}

template<class Number>
Number SaveSystem::read_number(std::istream& input, Number min_value, Number max_value,
	const char* name) const
{
	std::string token;
	if(!(input >> token)){
		throw std::runtime_error(std::string("Отсутствует ") + name);
	}

	Number value{};
	const char* end = token.data() + token.size();
	const std::from_chars_result parsed = std::from_chars(token.data(), end, value);
	if(parsed.ec != std::errc{} || parsed.ptr != end || value < min_value || value > max_value){
		throw std::runtime_error(std::string("Некорректное значение — ") + name);
	}
	return value;
}

std::mt19937 SaveSystem::read_engine(std::istream& input, const char* name) const {
	expect(input, name);
	std::mt19937 engine;
	if(!(input >> engine)){
		throw std::runtime_error(std::string("Не удалось восстановить ") + name);
	}
	return engine;
}

std::unique_ptr<Item> SaveSystem::make_item(ItemType type) const {
	switch(type){
		case ItemType::FirstAidKit: return std::make_unique<FirstAidKit>();
		case ItemType::SmallBattery: return std::make_unique<SmallBattery>();
		case ItemType::PowerModule: return std::make_unique<PowerModule>();
	}
	throw std::runtime_error("Неизвестный предмет");
}

std::unique_ptr<Status> SaveSystem::read_status(std::istream& input) const {
	const StatusType type = static_cast<StatusType>(read_number(input, 0, static_cast<int>(StatusType::ItemPickup), "тип статуса"));
	const int value = read_number(input, 0, std::numeric_limits<int>::max(), "значение статуса");

	switch(type){
		case StatusType::Slow: return std::make_unique<Slow>(value);
		case StatusType::Burning: return std::make_unique<Burning>(value);
		case StatusType::Shield: return std::make_unique<Shield>(value);
		case StatusType::AttackBooster: return std::make_unique<AttackBooster>(value);
		case StatusType::ItemPickup:
			return std::make_unique<ItemPickup>(make_item(static_cast<ItemType>(value)));
		case StatusType::Overload:
			if(value == 1){
				return std::make_unique<Overload>();
			}
			break;
	}
	throw std::runtime_error("Некорректный статус");
}

std::vector<std::unique_ptr<Status>> SaveSystem::read_statuses(std::istream& input, int max_count) const {
	expect(input, "statuses");
	const int count = read_number(input, 0, max_count, "количество статусов");
	std::vector<std::unique_ptr<Status>> statuses;
	for(int index = 0; index < count; ++index){
		statuses.push_back(read_status(input));
	}
	return statuses;
}

Field SaveSystem::read_cells(std::istream& input, int height, int width, const std::mt19937& engine) const {
	expect(input, "cells");
	std::vector<std::vector<Cell>> grid(height);

	for(std::vector<Cell>& row : grid){
		for(int x = 0; x < width; ++x){
			expect(input, "cell");
			const int cost = read_number(input, Cell::kWall, Cell::kMaxCost, "стоимость клетки");
			Cell& cell = row.emplace_back(cost);

			if(read_number(input, 0, 1, "видимость клетки") == 1){
				cell.mark_known();
			}
			for(std::unique_ptr<Status>& status : read_statuses(input, static_cast<int>(Cell::kMaxStatuses))){
				cell.add_status(std::move(status));
			}
		}
	}
	return Field(std::move(grid), engine);
}

std::unique_ptr<Robot> SaveSystem::read_robot(std::istream& input, LearnedAbilities& learned) const {
	expect(input, "robot");
	const RobotType type = static_cast<RobotType>(read_number(input, 0, static_cast<int>(RobotType::Enemy), "тип робота"));
	const int rank = read_number(input, 1, 1000000, "ранг робота");

	std::unique_ptr<Robot> robot = std::make_unique<Robot>(rank, type);
	const int health = read_number(input, 1, robot->max_health(), "здоровье");
	const int energy = read_number(input, 0, robot->max_energy(), "энергия");
	const int speed = read_number(input, 0, robot->max_speed(), "скорость");
	const int experience = read_number(input, 0, robot->experience_threshold() - 1, "опыт");
	robot->restore_progress(health, energy, speed, experience);

	expect(input, "abilities");
	const int ability_count = read_number(input, 0, 4, "количество способностей");
	if(type == RobotType::Player && (ability_count == 0 || speed == 0)){
		throw std::runtime_error("Сохранённый игрок не готов к ходу");
	}

	std::set<AbilityType> ability_types;
	int remaining_rewards = rank - ability_count;
	if(remaining_rewards < 0){
		throw std::runtime_error("Число способностей превышает ранг");
	}
	for(int index = 0; index < ability_count; ++index){
		expect(input, "ability");
		const AbilityType ability_type = static_cast<AbilityType>(read_number(input, 0, static_cast<int>(AbilityType::Teleport), "тип способности"));
		const int upgrades = read_number(input, 0, remaining_rewards, "число улучшений");
		if(!ability_types.insert(ability_type).second){
			throw std::runtime_error("Способность записана дважды");
		}
		remaining_rewards -= upgrades;
		learned.emplace_back(ability_type, upgrades);
	}

	std::set<StatusType> status_types;
	for(std::unique_ptr<Status>& status : read_statuses(input, 5)){
		if(status->type() == StatusType::ItemPickup || !status_types.insert(status->type()).second){
			throw std::runtime_error("Некорректный статус робота");
		}
		robot->apply_status(std::move(status));
	}

	expect(input, "items");
	const int item_count = read_number(input, 0, robot->has_inventory() ? std::numeric_limits<int>::max() : 0, "количество предметов");

	for(int index = 0; index < item_count; ++index){
		const ItemType item_type = static_cast<ItemType>(
			read_number(input, 0, static_cast<int>(ItemType::PowerModule), "тип предмета"));
		robot->receive_item(make_item(item_type));
	}
	return robot;
}

FactoryStorage SaveSystem::read_factories(std::istream& input, const Field& field,
	const RobotStorage& robots) const
{
	expect(input, "factories");
	const int count = read_number(input, 0, field.height() * field.width() / 4, "количество заводов");
	FactoryStorage factories;

	for(int index = 0; index < count; ++index){
		expect(input, "factory");
		const int x = read_number(input, 0, field.width() - RobotFactory::kSize, "координата x завода");
		const int y = read_number(input, 0, field.height() - RobotFactory::kSize, "координата y завода");
		const int health = read_number(input, 1, std::numeric_limits<int>::max(), "здоровье завода");
		const int interval = read_number(input, 1, std::numeric_limits<int>::max(), "интервал завода");
		const int counter = read_number(input, 0, interval - 1, "счётчик завода");

		for(int dy = 0; dy < RobotFactory::kSize; ++dy){
			for(int dx = 0; dx < RobotFactory::kSize; ++dx){
				const Position position{x + dx, y + dy};
				if(!field.get_cell(position).is_passable() || robots.robot_at(position) != nullptr
					|| factories.has_factory_at(position)){
					throw std::runtime_error("Завод пересекается со стеной или другим объектом");
				}
			}
		}
		factories.add_factory(RobotFactory({x, y}, interval, health, counter));
	}
	return factories;
}

SavedGame SaveSystem::load(const std::filesystem::path& path) const {
	std::ifstream input(path);
	if(!input){
		throw std::runtime_error("Не удалось открыть файл сохранения");
	}

	expect(input, "OOP3_SAVE");
	const int version = read_number(input, 1, 3, "версия сохранения");
	expect(input, "game");

	const GameMode mode = static_cast<GameMode>(read_number(input, static_cast<int>(GameMode::Fixed), static_cast<int>(GameMode::Endless), "режим игры"));
	const std::size_t level_number = read_number<std::size_t>(input, 1, std::numeric_limits<std::size_t>::max() - 1, "номер уровня");
	const unsigned int seed = read_number(input, 0U, std::numeric_limits<unsigned int>::max(), "seed");

	Difficulty difficulty = Difficulty::Easy;
	if(version >= 2){
		expect(input, "difficulty");
		difficulty = static_cast<Difficulty>(read_number(input,
			static_cast<int>(Difficulty::Easy), static_cast<int>(Difficulty::Hard), "сложность"));
	}
		std::vector<GameModifier> modifiers;
	bool ability_used_this_turn = false;

	if(version >= 3){
		expect(input, "modifiers");
		const int count = read_number(input, 0, static_cast<int>(difficulty), "число модификаторов");

		for(int index = 0; index < count; ++index){
			const GameModifier modifier = static_cast<GameModifier>(read_number(input,
				static_cast<int>(GameModifier::OneAbilityPerTurn),
				static_cast<int>(GameModifier::NoAbilityUpgrade), "модификатор"));

			if(std::find(modifiers.begin(), modifiers.end(), modifier) != modifiers.end()){
				throw std::runtime_error("Модификатор записан дважды");
			}
			modifiers.push_back(modifier);
		}

		expect(input, "ability_used");
		ability_used_this_turn = read_number(input, 0, 1, "использование способности") == 1;
	}

	expect(input, "field");
	const int height = read_number(input, Field::kMinSize, Field::kMaxSize, "высота поля");
	const int width = read_number(input, Field::kMinSize, Field::kMaxSize, "ширина поля");
	const std::mt19937 field_engine = read_engine(input, "field_rng");
	const std::mt19937 session_engine = read_engine(input, "session_rng");
	Field field = read_cells(input, height, width, field_engine);

	expect(input, "robots");
	const int count = read_number(input, 1, height * width, "количество роботов");
	RobotStorage robots;
	Robot* player = nullptr;
	bool has_enemy = false;
	std::vector<LearnedAbilities> learned(count);

	for(int index = 0; index < count; ++index){
		expect(input, "position");
		const int x = read_number(input, 0, width - 1, "координата x робота");
		const int y = read_number(input, 0, height - 1, "координата y робота");
		const Position position{x, y};
		if(!field.get_cell(position).is_passable() || robots.robot_at(position) != nullptr){
			throw std::runtime_error("Робот должен стоять на свободной проходимой клетке");
		}

		std::unique_ptr<Robot> robot = read_robot(input, learned[index]);
		if(robot->type() == RobotType::Player){
			if(player != nullptr){
				throw std::runtime_error("В сохранении два игрока");
			}
			player = robot.get();
		}
		has_enemy = has_enemy || robot->type() == RobotType::Enemy;
		robots.place_robot(std::move(robot), position);
	}

	FactoryStorage factories = read_factories(input, field, robots);
	if(player == nullptr || (!has_enemy && !factories.has_alive())){
		throw std::runtime_error("В сохранении нет игрока или активных противников");
	}

	expect(input, "end");
	input >> std::ws;
	if(!input.eof() || input.bad()){
		throw std::runtime_error("Лишние данные в сохранении");
	}

	std::unique_ptr<Level> level = std::make_unique<Level>(std::move(field), std::move(robots), std::move(factories), player);
	AbilityFactory factory(*level);
	const std::vector<Robot*> loaded_robots = level->robot_storage().all_robots();

	for(std::size_t index = 0; index < loaded_robots.size(); ++index){
		Robot& robot = *loaded_robots[index];
		for(const std::pair<AbilityType, int>& ability : learned[index]){
			robot.learn_ability(factory.create(robot, ability.first, ability.second));
		}
	}
	return {mode, level_number, seed, std::move(level), session_engine, difficulty, std::move(modifiers), ability_used_this_turn};
}