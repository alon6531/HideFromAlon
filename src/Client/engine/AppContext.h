//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_APPCONTEXT_H
#define HIDEFROMALON_APPCONTEXT_H

#pragma once

#include "NetClient.h"
#include "ClientSettings.h"
#include <SFML/Graphics/RenderWindow.hpp>
#include <string>

struct PlayerSession {
    int id{0};
    std::string username;
    sf::Color color{sf::Color::White};
};


struct AppContext {
    sf::RenderWindow& window;
    NetClient& net;
    ClientSettings& settings;
    std::string serverHost{"127.0.0.1"};
    unsigned short serverPort{9500};
    std::string authToken{};
    std::optional<PlayerSession> currentPlayer;
};

#endif //HIDEFROMALON_APPCONTEXT_H