#pragma once

#include "Difficulty.h"
#include "Level.h"
#include "SavedGame.h"
#include "Session.h"
#include "GameModifier.h"
#include "Logger.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <random>
#include <vector>

template<class LevelGenerator>
class Game {
public:
	explicit Game(unsigned int seed, LevelGenerator level_generator = LevelGenerator{},
		Difficulty difficulty = Difficulty::Easy, const Logger* logger = nullptr)
		: level_generator_(std::move(level_generator)),
		seed_(seed),
		difficulty_(difficulty),
		logger_(logger),
		level_(std::make_unique<Level>(level_generator_.generate(level_number_, seed_, difficulty_))),
		session_(std::in_place, *level_, seed_, difficulty_, pick_modifiers(), logger_)
	{}

	Game(LevelGenerator level_generator, SavedGame saved, const Logger* logger = nullptr)
		: level_generator_(std::move(level_generator)),
		seed_(saved.seed),
		difficulty_(saved.difficulty),
		logger_(logger),
		level_number_(saved.level_number),
		level_(std::move(saved.level))
	{
		if(level_ == nullptr || !level_generator_.has_level(level_number_)){
			throw std::invalid_argument("Сохранённый уровень недоступен");
		}
		session_.emplace(*level_, saved.session_engine, difficulty_, std::move(saved.modifiers),
			saved.ability_used_this_turn, logger_);
	}

	ActionResult apply_command(const PlayerCommand& command){
		ActionResult result = session_->apply_command(command);
		if(session_->phase() == GamePhase::Finished && session_->result() == GameResult::Win
			&& level_generator_.has_level(level_number_ + 1)){
			start_next_level();
		}
		return result;
	}

	const Level& level() const { return *level_; }
	const Session& session() const { return *session_; }
	unsigned int seed() const { return seed_; }
	std::size_t level_number() const { return level_number_; }

private:
	void start_next_level(){
		const std::size_t next_number = level_number_ + 1;
		std::unique_ptr<Level> next_level = std::make_unique<Level>(
			level_generator_.generate(next_number, seed_, difficulty_));

		std::vector<GameModifier> modifiers = session_->modifiers();
		next_level->carry_player_from(*level_, session_->has_modifier(GameModifier::KeepStatuses));

		session_.reset();
		level_ = std::move(next_level);
		level_number_ = next_number;
		if(logger_ != nullptr && logger_->is_enabled(LogLevel::GameInfo)){
			logger_->write(LogLevel::GameInfo, "Переход на уровень " + std::to_string(level_number_));
		}
		session_.emplace(*level_, seed_ + static_cast<unsigned int>(level_number_ - 1), difficulty_,
			std::move(modifiers), logger_);
	}

		std::vector<GameModifier> pick_modifiers() const {
		std::vector<GameModifier> modifiers{
			GameModifier::OneAbilityPerTurn,
			GameModifier::RandomStatusPerTurn,
			GameModifier::KeepStatuses,
			GameModifier::NoAbilityUpgrade
		};

		std::mt19937 generator(seed_);
		std::shuffle(modifiers.begin(), modifiers.end(), generator);
		modifiers.resize(static_cast<std::size_t>(difficulty_));
		return modifiers;
	}

	LevelGenerator level_generator_;
	unsigned int seed_;
	Difficulty difficulty_;
	const Logger* logger_;
	std::size_t level_number_ = 1;
	std::unique_ptr<Level> level_;
	std::optional<Session> session_;
};