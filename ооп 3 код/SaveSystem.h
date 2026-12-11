#pragma once

#include "AbilityType.h"
#include "SavedGame.h"

#include <cstddef>
#include <filesystem>
#include <iosfwd>
#include <utility>
#include <vector>

class Session;

class SaveSystem {
public:
	void save(const Level& level, const Session& session, GameMode mode, std::size_t level_number, unsigned int seed, const std::filesystem::path& path = "save.txt") const;

	SavedGame load(const std::filesystem::path& path = "save.txt") const;

private:
	using LearnedAbilities = std::vector<std::pair<AbilityType, int>>;

	void expect(std::istream& input, const char* expected) const;

	template<class Number>
	Number read_number(std::istream& input, Number min_value, Number max_value, const char* name) const;

	std::mt19937 read_engine(std::istream& input, const char* name) const;
	std::vector<std::unique_ptr<Status>> read_statuses(std::istream& input, int max_count) const;
	std::unique_ptr<Status> read_status(std::istream& input) const;
	std::unique_ptr<Item> make_item(ItemType type) const;
	Field read_cells(std::istream& input, int height, int width, const std::mt19937& engine) const;
	std::unique_ptr<Robot> read_robot(std::istream& input, LearnedAbilities& learned) const;
	FactoryStorage read_factories(std::istream& input, const Field& field,
		const RobotStorage& robots) const;

	void write_cells(std::ostream& output, const Field& field) const;
	void write_robots(std::ostream& output, const Level& level) const;
	void write_robot(std::ostream& output, const Robot& robot) const;
	void write_factories(std::ostream& output, const FactoryStorage& storage) const;

	template<class Owner>
	void write_statuses(std::ostream& output, const Owner& owner) const;
};