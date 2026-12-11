#include "Logger.h"

#include <cstddef>
#include <fstream>

Logger::Logger(const std::string& info_path, const std::string& error_path)
	: info_path_(info_path),
	error_path_(error_path)
{}

bool Logger::is_enabled(LogLevel level) const {
	return enabled_.at(static_cast<std::size_t>(level));
}

void Logger::set_enabled(LogLevel level, bool enabled){
	enabled_.at(static_cast<std::size_t>(level)) = enabled;
}

std::string Logger::level_name(LogLevel level) const {
	switch(level){
		case LogLevel::ProgramInfo: return "Информация о программе";
		case LogLevel::GameInfo: return "Информация об игре";
		case LogLevel::ProgramError: return "Ошибки программы";
		case LogLevel::GameError: return "Ошибки в игре";
	}
	return "Неизвестная категория";
}

bool Logger::write(LogLevel level, const std::string& message) const {
	if(!is_enabled(level)){
		return true;
	}

	const bool is_error = level == LogLevel::ProgramError || level == LogLevel::GameError;
	const std::string& path = is_error ? error_path_ : info_path_;
	std::ofstream output(path, std::ios::app);
	if(!output){
		return false;
	}

	output << '[' << level_name(level) << "] " << message << '\n';
	output.close();
	return static_cast<bool>(output);
}