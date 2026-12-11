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

inline std::string colorToHex(const sf::Color& c) {
    char buffer[8];
    std::snprintf(buffer, sizeof(buffer), "#%02x%02x%02x", c.r, c.g, c.b);
    return std::string(buffer);
}

inline sf::Color hexToColor(const std::string& hex) {
    sf::Color result = sf::Color::White;
    unsigned int r = 255;
    unsigned int g = 255;
    unsigned int b = 255;

    if (hex.size() == 7 && hex[0] == '#') {
        if (std::sscanf(hex.c_str() + 1, "%02x%02x%02x", &r, &g, &b) == 3) {
            result = sf::Color(
                static_cast<std::uint8_t>(r),
                static_cast<std::uint8_t>(g),
                static_cast<std::uint8_t>(b)
            );
        }
    }
    return result;
}

#endif //HIDEFROMALON_UIBASICS_H