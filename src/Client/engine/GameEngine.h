//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_ENGINE_H
#define HIDEFROMALON_ENGINE_H

#include "states/State.h"


class GameEngine {
public:
    explicit GameEngine(const std::string& title, ClientSettings settings = ClientSettings::load());

    void run(StateID initialState);

private:
    void handleEvent(const sf::Event& event);
    void changeState(StateID nextId);
    void update(float deltaTime);
    void render();

    ClientSettings settings;
    sf::RenderWindow window;
    NetClient netClient;
    AppContext context;
    bool isRunning = true;


    std::vector<std::unique_ptr<State>> stateStack;
};

#endif //HIDEFROMALON_ENGINE_H