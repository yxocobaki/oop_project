#include "InputReader.h"

#include <cctype>
#include <iostream>
#include <limits>

bool InputReader::read_action(PlayerActionType& action_type, Direction& direction) {
    char key;
    bool is_input_correct = false;
    while(!is_input_correct){
        std::cout << "Выход (q), пропуск (p), способность (e), предмет (i), режим подсветки (v) или ход (w/a/s/d): ";
        if(!(std::cin >> key)){
            return false;
        }
        is_input_correct = true;
        char lower_key = std::tolower(key);
        switch(lower_key){
            case 'q':
                action_type = PlayerActionType::Quit;
                break;
            case 'p':
                action_type = PlayerActionType::Skip;
                break;
            case 'e':
                action_type = PlayerActionType::UseAbility;
                break;
            case 'w':
                direction = Direction::Up;
                action_type = PlayerActionType::Move;
                break;
            case 'a':
                direction = Direction::Left;
                action_type = PlayerActionType::Move;
                break;
            case 's':
                direction = Direction::Down;
                action_type = PlayerActionType::Move;
                break;
            case 'd':
                direction = Direction::Right;
                action_type = PlayerActionType::Move;
                break;
            case 'i':
                action_type = PlayerActionType::UseItem;
                break;
            case 'v':
                action_type = PlayerActionType::SwitchDisplay;
                break;
            default:
                is_input_correct = false;
                std::cout << "\nНеверный ввод. Повторите попытку\n";
                break;
        }
    }
    return true;
}

bool InputReader::read_number(const std::string& prompt, int min_value, int max_value, int& result){
    bool is_input_correct = false;
    while(!is_input_correct){
        std::cout << prompt << " (" << min_value << "-" << max_value << "): ";
        if(std::cin >> result){
            is_input_correct = min_value <= result && result <= max_value;
        }
        else if(std::cin.eof()){
            return false;
        }
        else{
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        if(!is_input_correct){
            std::cout << "\nНеверный ввод. Повторите попытку\n";
        }
    }
    return true;
}

bool InputReader::read_position(int width, int height, Position& result){
    return read_number("Координата x", 0, width - 1, result.x) && read_number("Координата y", 0, height - 1, result.y);
}