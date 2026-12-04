//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_UIBASICS_H
#define HIDEFROMALON_UIBASICS_H

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>

inline bool tryLoadDefaultFont(sf::Font& outFont) {
    const std::array<std::string, 4> candidates = {
        "assets/fonts/font.ttf",
        "src/Client/assets/fonts/font.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    bool loaded = false;
    for (const auto& path : candidates) {
        if (!loaded && std::filesystem::exists(path)) {
            loaded = outFont.openFromFile(path);
        }
    }
    return loaded;
}

inline void centerTextOrigin(sf::Text& text) {
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x * 0.5f,
        bounds.position.y + bounds.size.y * 0.5f
    });
}

#endif //HIDEFROMALON_UIBASICS_H