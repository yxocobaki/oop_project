#pragma once

#include "Field.h"
#include "Position.h"
#include "RobotFactory.h"
#include "RobotStorage.h"

#include <vector>

class FactoryStorage {
public:
    void add_factory(RobotFactory factory);
    void update_all(const Field& field, RobotStorage& robot_storage);

    RobotFactory* factory_at(Position position);
    bool has_factory_at(Position position) const;
    bool has_alive() const;

private:
    std::size_t find_index_or_end(Position position) const;

    std::vector<RobotFactory> factories_;
};