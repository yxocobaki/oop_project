#pragma once

#include "ActionResult.h"
#include "Cell.h"
#include "FactoryStorage.h"
#include "Field.h"
#include "GameResult.h"
#include "Robot.h"
#include "RobotStorage.h"
#include "DisplayMode.h"
#include "GameModifier.h"
#include "RenderStyleSource.h"

#include <stdexcept>
#include <string>
#include <vector>
#include <map>
#include <utility>

class Renderer {
public:
    void render(const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage, const Robot& player) const;
    void render_result(GameResult result) const;
    void render_notice(ActionResult result) const;
    void render_options(const std::string& title, const std::string& options) const;
    void render_rank_promotion(int new_rank) const;
    void render_prompt(const std::string& text) const;
	void render_modifiers(const std::vector<GameModifier>& modifiers) const;
    void switch_display_mode();

    template<RenderStyleSource Source>
	static Renderer create(const std::string& path = "style_settings.txt"){
		if constexpr(Source == RenderStyleSource::File){
			return create_from_file(path);
		}
		return Renderer{};
	}
	void reset_display_mode() { display_mode_ = DisplayMode::Standard; }
private:
    static constexpr int kCellWidth = 3;
    static constexpr const char* kCoordinateColor = "\033[36m";
    static constexpr const char* kResetColor = "\033[0m";
    static constexpr const char* kEnemyHighlight = "\033[43m";
    static constexpr const char* kImpassableCellHighlight = "\033[41m";
    static constexpr const char* kStatusCellHighlight = "\033[44m";
    static constexpr int kDisplayModeCount = 4;

    std::string symbol_for_visible_cell(Position position, const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage) const;
    std::string symbol_for_known_cell(Position position, const Field& field, const FactoryStorage& factory_storage, bool is_visible) const;
    std::string symbol_for_robot(const Robot& robot) const;
	std::string symbol_for_hidden() const { return format_symbol("hidden", '?', "\033[90m"); }
    std::string highlight_color(Position position, const Field& field, const RobotStorage& robot_storage, const FactoryStorage& factory_storage, bool is_visible) const;
    std::string display_mode_name() const;


    DisplayMode display_mode_ = DisplayMode::Standard;
	using StyleKey = std::pair<DisplayMode, std::string>;
	using Appearance = std::pair<char, std::string>;
	using AppearanceTable = std::map<StyleKey, Appearance>;

	AppearanceTable appearances_;

	void load_style(const std::string& path);
    static Renderer create_from_file(const std::string& path);
	std::string format_symbol(const std::string& entity, char symbol, std::string color) const;
};