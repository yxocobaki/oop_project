#include "ActionHandler.h"
#include "FactoryStorage.h"
#include "Field.h"
#include "Game.h"
#include "Renderer.h"
#include "RobotPlacer.h"
#include "RobotStorage.h"
#include "InputReader.h"

int main() {
    unsigned int seed = 123454321;
    Field field(16, 16, seed);
    RobotStorage robot_storage;
    FactoryStorage factory_storage;
    ActionHandler handler(field, robot_storage, factory_storage);
    Renderer renderer;
    InputReader input_reader;

    RobotPlacer placer(seed);
    Robot* player = placer.place(field, robot_storage, factory_storage);

    Game game(field, robot_storage, factory_storage, handler, renderer, input_reader, player, seed);
    renderer.render_result(game.run());
    return 0;
}