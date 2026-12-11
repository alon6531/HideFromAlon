//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_UITEXTFIELD_H
#define HIDEFROMALON_UITEXTFIELD_H

#include "UiBasics.h"
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <algorithm>
#include <string>

struct UiTextField {
    sf::RectangleShape box;
    sf::Text label;
    sf::Text valueText;
    std::string value;
    std::string placeholder;
    bool isPassword{false};
    bool focused{false};

    UiTextField(const sf::Font& f, const std::string& labelStr, const std::string& placeholderStr, bool password = false)
        : label(f, labelStr, 18),
          valueText(f, "", 20),
          placeholder(placeholderStr),
          isPassword(password) {
        box.setFillColor(sf::Color(32, 38, 50));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(sf::Color(80, 98, 130));
        label.setFillColor(sf::Color(185, 200, 225));
    }

    void setCenter(sf::Vector2f center, sf::Vector2f size) {
        box.setSize(size);
        box.setOrigin(size * 0.5f);
        box.setPosition(center);
        box.setOutlineThickness(std::max(1.5f, size.y * 0.038f));

        const unsigned int labelSize = static_cast<unsigned int>(std::max(13.f, size.y * 0.34f));
        const unsigned int textSize = static_cast<unsigned int>(std::max(14.f, size.y * 0.42f));

        label.setCharacterSize(labelSize);
        label.setPosition({
            center.x - size.x * 0.5f,
            center.y - size.y * 0.5f - static_cast<float>(labelSize) * 1.35f
        });

        valueText.setCharacterSize(textSize);
        valueText.setPosition({
            center.x - size.x * 0.5f + size.y * 0.28f,
            center.y - static_cast<float>(textSize) * 0.62f
        });
    }

    void setFocused(bool focus) {
        focused = focus;
        if (focused) {
            box.setFillColor(sf::Color(38, 46, 62));
            box.setOutlineColor(sf::Color(140, 185, 255));
        } else {
            box.setFillColor(sf::Color(32, 38, 50));
            box.setOutlineColor(sf::Color(80, 98, 130));
        }
    }

    bool contains(sf::Vector2f point) const {
        return box.getGlobalBounds().contains(point);
    }

    void syncDisplayText(bool caretVisible) {
        if (value.empty() && !focused) {
            valueText.setFillColor(sf::Color(115, 130, 155));
            valueText.setString(placeholder);
        } else {
            valueText.setFillColor(sf::Color(240, 244, 250));
            std::string shown = isPassword ? std::string(value.size(), '*') : value;
            if (focused && caretVisible) {
                shown.push_back('|');
            }
            valueText.setString(shown);
        }
    }

    void handleTextEntered(char32_t unicode, std::size_t maxLen = 32) {
        if (unicode == 8) { // Backspace
            if (!value.empty()) {
                value.pop_back();
            }
        } else if (unicode >= 32 && unicode < 127 && value.size() < maxLen) {
            value.push_back(static_cast<char>(unicode));
        }
    }

    void draw(sf::RenderTarget& target) const {
        target.draw(label);
        target.draw(box);
        target.draw(valueText);
    }
};

#endif //HIDEFROMALON_UITEXTFIELD_H