#pragma once

#include "LogLevel.h"
#include "LogOutput.h"

#include <array>
#include <string>

class Logger {
public:
	static constexpr int kLevelCount = 4;

	template<LogOutput Output>
	static Logger create(){
		if constexpr(Output == LogOutput::Split){
			return Logger("info.log", "errors.log");
		}
		return Logger("game.log", "game.log");
	}

	bool is_enabled(LogLevel level) const;
	void set_enabled(LogLevel level, bool enabled);
	std::string level_name(LogLevel level) const;
	bool write(LogLevel level, const std::string& message) const;

private:
	Logger(const std::string& info_path, const std::string& error_path);

	std::array<bool, kLevelCount> enabled_{};
	std::string info_path_;
	std::string error_path_;
};