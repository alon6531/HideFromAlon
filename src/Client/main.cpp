//
// Created by User on 27/11/2026.
//

#include "NetClient.h"

#include <iostream>
#include <string>
#include <SFML/Graphics.hpp>
#include "engine/GameEngine.h"

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    std::setvbuf(stderr, nullptr, _IONBF, 0);
    std::cout << std::unitbuf;



    ClientSettings settings = ClientSettings::load("Config/startup_settings.json");
    GameEngine engine("HideFromAlon", std::move(settings));
    engine.run(StateID::Menu);


    return 0;
}