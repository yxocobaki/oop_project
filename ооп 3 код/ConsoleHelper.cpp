#include "ConsoleHelper.h"
#include "Game.h"
#include "RandomLevelGenerator.h"
#include "FixedLevelGenerator.h"
#include "SaveSystem.h"

#include <optional>
#include <exception>
#include <random>
#include <stdexcept>
#include <utility>

using FiniteLevels = RandomLevelGenerator<2>;

void ConsoleHelper::run(){
	if(!input_reader_.controls_loaded()){
		renderer_.render_prompt("Файл controls.txt отсутствует или некорректен. Используется стандартное управление.\n");
	}

	int choice;
	while(read_number("\n1 — Новая игра\n2 — Загрузить игру\n3 — Настройки логирования"
		"\n4 — Выход\nВаш выбор", 1, 4, choice, false) && choice != 4){
		if(choice == 1){
			if(!choose_mode()){
				return;
			}
		}
		else if(choice == 2){
			std::optional<SavedGame> saved = try_load();
			if(saved){
				const GameMode mode = saved->mode;
				const Difficulty difficulty = saved->difficulty;
				if(!play_mode(mode, difficulty, std::move(saved))){
					return;
				}
			}
		}
		else if(!configure_logging()){
			return;
		}
	}
	log_program_event(LogLevel::ProgramInfo, "Выход из программы");
}

bool ConsoleHelper::configure_logging(){
	constexpr int back_choice = Logger::kLevelCount + 1;
	int choice = 0;
	while(choice != back_choice){
		std::string prompt = "\nНастройки логирования\n";
		for(int index = 0; index < Logger::kLevelCount; ++index){
			const LogLevel level = static_cast<LogLevel>(index);
			prompt += std::to_string(index + 1) + " — " + logger_.level_name(level);
			prompt += logger_.is_enabled(level) ? " [вкл]\n" : " [выкл]\n";
		}
		prompt += std::to_string(back_choice) + " — Назад\nВаш выбор";

		if(!read_number(prompt, 1, back_choice, choice, false)){
			return false;
		}
		if(choice != back_choice){
			const LogLevel level = static_cast<LogLevel>(choice - 1);
			logger_.set_enabled(level, !logger_.is_enabled(level));
		}
	}
	return true;
}

void ConsoleHelper::log_program_event(LogLevel level, const std::string& message) const {
	if(!logger_.write(level, message)){
		renderer_.render_prompt("Не удалось записать событие в журнал.\n");
	}
}

bool ConsoleHelper::choose_mode(){
	int choice;
	if(!read_number("\n1 — Фиксированные уровни\n2 — Случайные уровни"
		"\n3 — Бесконечный режим\n4 — Назад\nВаш выбор", 1, 4, choice, false)){
		return false;
	}
	if(choice == 4){
		return true;
	}

	int difficulty_choice;
	if(!read_number("\n1 — Лёгкая\n2 — Обычная\n3 — Сложная\nВаш выбор",
		1, 3, difficulty_choice, false)){
		return false;
	}

	return play_mode(static_cast<GameMode>(choice),
		static_cast<Difficulty>(difficulty_choice - 1));
}

FixedLevelGenerator ConsoleHelper::fixed_levels() const {
	return FixedLevelGenerator({"sample_level_1.txt", "sample_level_2.txt", "sample_level_3.txt"});
}

std::optional<SavedGame> ConsoleHelper::try_load() const {
	log_program_event(LogLevel::ProgramInfo, "Попытка загрузить save.txt");
	try{
		SaveSystem saves;
		SavedGame saved = saves.load();
		if((saved.mode == GameMode::Fixed && !fixed_levels().has_level(saved.level_number))
			|| (saved.mode == GameMode::Random && !FiniteLevels{}.has_level(saved.level_number))){
			throw std::runtime_error("Сохранённый уровень недоступен в этом режиме");
		}
		return std::optional<SavedGame>(std::move(saved));
	}
	catch(const std::exception& error){
		const std::string message = std::string("Ошибка загрузки — ") + error.what();
		log_program_event(LogLevel::ProgramError, message);
		renderer_.render_prompt(message + "\n");
		return std::nullopt;
	}
}

bool ConsoleHelper::play_mode(GameMode mode, Difficulty difficulty, std::optional<SavedGame> saved){
	bool play_requested = true;
	try{
		while(play_requested){
			bool input_available = true;
			switch(mode){
				case GameMode::Fixed:
					input_available = start_game(mode, difficulty, fixed_levels(), saved);
					break;
				case GameMode::Random:
					input_available = start_game(mode, difficulty, FiniteLevels{}, saved);
					break;
				case GameMode::Endless:
					input_available = start_game(mode, difficulty, RandomLevelGenerator<0>{}, saved);
					break;
			}

			if(!input_available){
				return false;
			}
			play_requested = saved.has_value();
			if(play_requested){
				mode = saved->mode;
				difficulty = saved->difficulty;
			}
		}
	}
	catch(const std::exception& error){
		const std::string message = std::string("Ошибка игры — ") + error.what();
		log_program_event(LogLevel::ProgramError, message);
		renderer_.render_prompt(message + "\n");
	}
	log_program_event(LogLevel::ProgramInfo, "Возврат в главное меню");
	return true;
}

template<class LevelGenerator>
bool ConsoleHelper::start_game(GameMode mode, Difficulty difficulty, LevelGenerator generator,
	std::optional<SavedGame>& saved)
{
	if(saved){
		Game<LevelGenerator> game(std::move(generator), std::move(*saved), &logger_);
		saved.reset();
		log_program_event(LogLevel::ProgramInfo, "Игра загружена из save.txt");
		renderer_.render_prompt("Игра загружена.\n");
		return play(game, mode, saved);
	}

	Game<LevelGenerator> game(std::random_device{}(), std::move(generator), difficulty, &logger_);
	log_program_event(LogLevel::ProgramInfo, "Запуск новой игры");
	return play(game, mode, saved);
}

template<class LevelGenerator>
bool ConsoleHelper::play(Game<LevelGenerator>& game, GameMode mode, std::optional<SavedGame>& saved){
	renderer_.reset_display_mode();
	renderer_.render_modifiers(game.session().modifiers());
	while(game.session().phase() != GamePhase::Finished){
		const Level& level = game.level();
		const Session& session = game.session();
		PlayerCommand command;

		if(session.phase() == GamePhase::PlayerTurn){
			renderer_.render(level.field(), level.robot_storage(), level.factory_storage(), session.player());
			if(!read_turn_command(session, level.field(), command)){
				return false;
			}
		}
		else if(!read_ability_choice(session, command)){
			return false;
		}

		if(command.type == PlayerActionType::Quit){
			renderer_.render_result(GameResult::Quit);
			return true;
		}
		if(command.type == PlayerActionType::SwitchDisplay){
			renderer_.switch_display_mode();
			continue;
		}
		
		if(command.type == PlayerActionType::SaveGame){
			log_program_event(LogLevel::ProgramInfo, "Попытка сохранить игру в save.txt");
			try{
				SaveSystem saves;
				saves.save(level, session, mode, game.level_number(), game.seed());
				log_program_event(LogLevel::ProgramInfo, "Игра сохранена в save.txt");
				renderer_.render_prompt("Игра сохранена в save.txt.\n");
			}
			catch(const std::exception& error){
				const std::string message = std::string("Ошибка сохранения — ") + error.what();
				log_program_event(LogLevel::ProgramError, message);
				renderer_.render_prompt(message + "\n");
			}
			continue;
		}

		if(command.type == PlayerActionType::LoadGame){
			saved = try_load();
			if(saved){
				return true;
			}
			continue;
		}

		const std::size_t level_before = game.level_number();
		renderer_.render_notice(game.apply_command(command));
		if(game.level_number() != level_before){
			renderer_.render_prompt("\nУровень " + std::to_string(game.level_number()) + "\n");
		}
	}

	renderer_.render_result(game.session().result());
	return true;
}

bool ConsoleHelper::read_number(const std::string& prompt, int min_value, int max_value, int& number, bool show_range){
	std::string full_prompt = prompt;
	if(show_range){
		full_prompt += " (" + std::to_string(min_value) + "-" + std::to_string(max_value) + ")";
	}

	bool is_number_valid = false;
	while(!is_number_valid){
		renderer_.render_prompt(full_prompt + ": ");
		std::optional<int> value;
		if(!input_reader_.read_number(value)){
			return false;
		}

		is_number_valid = value && *value >= min_value && *value <= max_value;
		if(is_number_valid){
			number = *value;
		}
		else{
			renderer_.render_prompt("Неверный ввод. Повторите попытку.\n");
		}
	}
	return true;
}

bool ConsoleHelper::read_index(const std::string& prompt, std::size_t count, PlayerCommand& command){
	int number;
	if(!read_number(prompt, 1, static_cast<int>(count), number)){
		return false;
	}
	command.index = static_cast<std::size_t>(number - 1);
	return true;
}

bool ConsoleHelper::read_turn_command(const Session& session, const Field& field, PlayerCommand& command){
	std::string prompt;
	for(const KeyBinding& binding : input_reader_.bindings()){
		if(!prompt.empty()){
			prompt += ", ";
		}
		prompt += binding.label;
		prompt += " (";
		prompt += binding.key;
		prompt += ')';
	}
	renderer_.render_prompt(prompt + "\nКоманда:\n ");

	if(!input_reader_.read_action(command)){
		return false;
	}

	const Robot& player = session.player();
	if(command.type == PlayerActionType::UseAbility && player.ability_count() > 0
		&& session.can_use_ability_this_turn()){
		if(!read_index("Номер способности", player.ability_count(), command)){
			return false;
		}

		if(player.ability(command.index).needs_target()){
			Position target{};
			if(!read_number("Координата x", 0, field.width() - 1, target.x)
				|| !read_number("Координата y", 0, field.height() - 1, target.y)){
				return false;
			}
			command.target = target;
		}
	}

	if(command.type == PlayerActionType::UseItem && player.item_count() > 0){
		return read_index("Номер предмета", player.item_count(), command);
	}
	return true;
}

bool ConsoleHelper::read_ability_choice(const Session& session, PlayerCommand& command){
	const AbilityStorage& choices = session.ability_choices();
	if(session.phase() == GamePhase::StartingAbility){
		renderer_.render_options("Выберите начальную способность", choices.description());
		command.type = PlayerActionType::LearnAbility;
		return read_index("Номер способности", choices.size(), command);
	}

	renderer_.render_rank_promotion(session.reward_rank());
	const bool can_upgrade = !session.has_modifier(GameModifier::NoAbilityUpgrade);
	int choice = can_upgrade ? 2 : 1;
	if(can_upgrade && choices.size() > 0
		&& !read_number("Награда — 1: новая способность, 2: улучшение", 1, 2, choice)){
		return false;
	}
	if(choice == 1){
		renderer_.render_options("Новые способности", choices.description());
		command.type = PlayerActionType::LearnAbility;
		return read_index("Номер способности", choices.size(), command);
	}

	renderer_.render_options("Ваши способности", session.player().ability_description());
	command.type = PlayerActionType::UpgradeAbility;
	return read_index("Номер способности для улучшения", session.player().ability_count(), command);
}