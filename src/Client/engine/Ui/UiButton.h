//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_UIBUTTON_H
#define HIDEFROMALON_UIBUTTON_H

#include <SFML/Graphics/RectangleShape.hpp>
#include "UiBasics.h"

struct UiButton {
    sf::RectangleShape box;
    sf::Text label;
    bool hovered{false};

    UiButton(const sf::Font& f, const std::string& text, unsigned int charSize)
    : label(f, text, charSize) {
        box.setFillColor(sf::Color(44, 52, 68));
        box.setOutlineThickness(2.f);
        box.setOutlineColor(sf::Color(92, 114, 150));
        label.setFillColor(sf::Color(240, 244, 250));
    }

    void setCenter(sf::Vector2f center, sf::Vector2f size) {
        box.setSize(size);
        box.setOrigin(size * 0.5f);
        box.setPosition(center);

        centerTextOrigin(label);
        label.setPosition(center);
    }

    void updateHover(sf::Vector2f mousePos) {
        hovered = contains(mousePos);
        if (hovered) {
            box.setFillColor(sf::Color(66, 82, 110));
            box.setOutlineColor(sf::Color(140, 185, 255));
        } else {
            box.setFillColor(sf::Color(44, 52, 68));
            box.setOutlineColor(sf::Color(92, 114, 150));
        }
    }

    bool contains(sf::Vector2f point) const {
        return box.getGlobalBounds().contains(point);
    }

    void draw(sf::RenderTarget& target) const {
        target.draw(box);
        target.draw(label);
    }
};

#endif //HIDEFROMALON_UIBUTTON_H