#pragma once

#include "PlayerCommand.h"
#include "KeyBinding.h"

#include <array>
#include <optional>
#include <string>

class InputReader {
public:
    explicit InputReader(const std::string& path = "controls.txt");
    
    using Bindings = std::array<KeyBinding, 11>;

	bool read_action(PlayerCommand& command) const;
	bool read_number(std::optional<int>& number) const;
	const Bindings& bindings() const { return bindings_; }
	bool controls_loaded() const { return controls_loaded_; }

    
private:
    Bindings bindings_{{
		{"move_up", "вверх", 'w', {PlayerActionType::Move, Direction::Up}},
		{"move_left", "влево", 'a', {PlayerActionType::Move, Direction::Left}},
		{"move_down", "вниз", 's', {PlayerActionType::Move, Direction::Down}},
		{"move_right", "вправо", 'd', {PlayerActionType::Move, Direction::Right}},
		{"skip", "пропуск хода", 'p', {PlayerActionType::Skip}},
		{"use_ability", "использование способности", 'e', {PlayerActionType::UseAbility}},
		{"use_item", "открыть инвентарь", 'i', {PlayerActionType::UseItem}},
		{"switch_display", "смена вида подсветки", 'v', {PlayerActionType::SwitchDisplay}},
		{"quit", "выход в меню", 'q', {PlayerActionType::Quit}},
		{"save_game", "сохранить игру", 'k', {PlayerActionType::SaveGame}},
		{"load_game", "загрузить игру", 'l', {PlayerActionType::LoadGame}}
	}};
	bool controls_loaded_ = false;
};