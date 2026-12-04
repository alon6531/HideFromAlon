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

struct AppContext {
    sf::RenderWindow& window;
    NetClient& net;
    ClientSettings& settings;
    std::string serverHost{"127.0.0.1"};
    unsigned short serverPort{9500};
    std::string authToken{};
};

#endif //HIDEFROMALON_APPCONTEXT_H