#include "RandomLevelGenerator.h"
#include "RobotPlacer.h"

#include <algorithm>
#include <random>
#include <stdexcept>
#include <utility>

template<>
Level RandomLevelGenerator<0>::generate(std::size_t level_number, unsigned int seed,
	Difficulty difficulty) const
{
	if(!has_level(level_number)){
		throw std::out_of_range("Уровня с таким номером нет");
	}

	constexpr std::size_t kFirstStatusCellCount = 96;
	constexpr std::size_t kStatusCellsPerLevel = 12;
	constexpr std::size_t kStatusGrowthLevels = 6;
	constexpr int kMaxAttempts = 32;

	const unsigned int level_seed = seed + static_cast<unsigned int>(level_number - 1);
	const std::size_t status_growth = std::min(level_number - 1, kStatusGrowthLevels);
	const std::size_t status_cell_count = kFirstStatusCellCount + kStatusCellsPerLevel * status_growth;
	const int enemy_rank = static_cast<int>(level_number) + static_cast<int>(difficulty);

	std::mt19937 seed_roll(level_seed);
	unsigned int field_seed = level_seed;

	for(int attempt = 0; attempt < kMaxAttempts; ++attempt){
		Field field(16, 16, field_seed, status_cell_count);
		if(field.has_connected_floor()){
			RobotStorage robot_storage;
			FactoryStorage factory_storage;
			RobotPlacer placer(field_seed);
			Robot* player = placer.place(field, robot_storage, factory_storage, enemy_rank);

			return Level(std::move(field), std::move(robot_storage),
				std::move(factory_storage), player);
		}
		field_seed = static_cast<unsigned int>(seed_roll());
	}

	throw std::runtime_error("Не удалось создать связное поле");
}