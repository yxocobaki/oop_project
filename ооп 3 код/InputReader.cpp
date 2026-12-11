#include "InputReader.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <conio.h>
#endif

InputReader::InputReader(const std::string& path){
	std::ifstream file(path);
	if(!file){
		return;
	}

	Bindings loaded = bindings_;
	for(KeyBinding& binding : loaded){
		binding.key = '\0';
	}

	std::string line;
	while(std::getline(file, line)){
		std::istringstream row(line);
		std::string name, key, extra;
		if(!(row >> name)){
			continue;
		}
		if(!(row >> key) || key.size() != 1 || (row >> extra) || key[0] < '!' || key[0] > '~'){
			return;
		}

		char normalized = static_cast<char>(std::tolower(static_cast<unsigned char>(key[0])));
		Bindings::iterator binding = std::ranges::find(loaded, name, &KeyBinding::name);
		if(binding == loaded.end() || binding->key != '\0'
			|| std::ranges::find(loaded, normalized, &KeyBinding::key) != loaded.end()){
			return;
		}
		binding->key = normalized;
	}

	if(!file.bad() && std::ranges::find(loaded, '\0', &KeyBinding::key) == loaded.end()){
		bindings_ = loaded;
		controls_loaded_ = true;
	}
}

bool InputReader::read_action(PlayerCommand& command) const {
	std::string key;

#ifdef _WIN32
	DWORD console_mode = 0;
	if(GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &console_mode)){
		const int pressed_key = _getch();
		if(pressed_key == 0 || pressed_key == 224){
			_getch();
		}
		else{
			key = static_cast<char>(pressed_key);
		}
	}
	else
#endif
	if(!(std::cin >> key)){
		return false;
	}

	command = {};
	if(key.size() == 1){
		const char normalized = static_cast<char>(
			std::tolower(static_cast<unsigned char>(key[0])));
		const Bindings::const_iterator binding =
			std::ranges::find(bindings_, normalized, &KeyBinding::key);
		if(binding != bindings_.end()){
			command = binding->command;
		}
	}
	return true;
}

bool InputReader::read_number(std::optional<int>& number) const {
	std::string token;
	if(!(std::cin >> token)){
		return false;
	}

	std::istringstream input(token);
	int value;
	number.reset();
	if((input >> value) && input.eof()){
		number = value;
	}
	return true;
}