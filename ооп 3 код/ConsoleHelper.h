#pragma once

#include "Game.h"
#include "InputReader.h"
#include "Renderer.h"
#include "GamePhase.h"
#include "GameMode.h"
#include "Logger.h"

#include <cstddef>
#include <string>
#include <optional>

class FixedLevelGenerator;

class ConsoleHelper {
public:
	void run();

private:
	bool choose_mode();
	FixedLevelGenerator fixed_levels() const;
	std::optional<SavedGame> try_load() const;
	bool play_mode(GameMode mode, Difficulty difficulty, std::optional<SavedGame> saved = std::nullopt);

	template<class LevelGenerator>
	bool start_game(GameMode mode, Difficulty difficulty, LevelGenerator generator, std::optional<SavedGame>& saved);

	template<class LevelGenerator>
	bool play(Game<LevelGenerator>& game, GameMode mode, std::optional<SavedGame>& saved);

	bool read_number(const std::string& prompt, int min_value, int max_value, int& number, bool show_range = true);
	bool read_index(const std::string& prompt, std::size_t count, PlayerCommand& command);
	bool read_turn_command(const Session& session, const Field& field, PlayerCommand& command);
	bool read_ability_choice(const Session& session, PlayerCommand& command);
		
	bool configure_logging();
	void log_program_event(LogLevel level, const std::string& message) const;

	Logger logger_ = Logger::create<LogOutput::Combined>();
	InputReader input_reader_;
	Renderer renderer_ = Renderer::create<RenderStyleSource::File>();
};