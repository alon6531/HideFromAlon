//
// Created by User on 11/12/2026.
//

#include "GameState.h"
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <algorithm>
#include <cmath>

GameState::GameState(AppContext& ctx)
    : State(ctx),
      context(ctx),
      fontLoaded(tryLoadDefaultFont(font)) {
    std::string displayName = "Player";
    sf::Color displayColor = sf::Color(80, 175, 255);

    if (context.currentPlayer.has_value()) {
        displayName = context.currentPlayer->username;
        displayColor = context.currentPlayer->color;
    } else if (context.settings.playerName.has_value() && !context.settings.playerName->empty()) {
        displayName = *context.settings.playerName;
    }

    initArena();

    playerShape.setRadius(playerRadius);
    playerShape.setOrigin({playerRadius, playerRadius});
    playerShape.setFillColor(displayColor);
    playerShape.setOutlineThickness(3.f);
    playerShape.setOutlineColor(sf::Color(240, 245, 255));
    playerShape.setPosition(playerPos);

    if (fontLoaded) {
        playerNameText.emplace(font, displayName, 18);
        playerNameText->setFillColor(sf::Color(245, 248, 255));
        playerNameText->setStyle(sf::Text::Bold);

        hudText.emplace(font, "WASD / Arrows: Move  |  ESC: Return Home", 18);
        hudText->setFillColor(sf::Color(200, 212, 235));
    }

    syncPlayerLabels();
}

void GameState::initArena() {
    arenaFloor.setSize(arenaSize);
    arenaFloor.setPosition({0.f, 0.f});
    arenaFloor.setFillColor(sf::Color(24, 30, 42));

    arenaBorder.setSize(arenaSize);
    arenaBorder.setPosition({0.f, 0.f});
    arenaBorder.setFillColor(sf::Color::Transparent);
    arenaBorder.setOutlineThickness(4.f);
    arenaBorder.setOutlineColor(sf::Color(85, 108, 148));

    playerPos = {arenaSize.x * 0.5f, arenaSize.y * 0.5f};
}

void GameState::updatePlayerMovement(float dt) {
    sf::Vector2f direction{0.f, 0.f};

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) {
        direction.y -= 1.f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) {
        direction.y += 1.f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) {
        direction.x -= 1.f;
    }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) {
        direction.x += 1.f;
    }

    const float length = std::hypot(direction.x, direction.y);
    if (length > 0.f) {
        direction /= length;
        playerPos += direction * moveSpeed * dt;
    }

    playerPos.x = std::clamp(playerPos.x, playerRadius, arenaSize.x - playerRadius);
    playerPos.y = std::clamp(playerPos.y, playerRadius, arenaSize.y - playerRadius);
    playerShape.setPosition(playerPos);
}

void GameState::syncPlayerLabels() {
    if (playerNameText) {
        centerTextOrigin(*playerNameText);
        playerNameText->setPosition({playerPos.x, playerPos.y - playerRadius - 16.f});
    }
}

StateID GameState::handleEvent(const sf::Event& event) {
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            pendingTransition = StateID::Home;
        }
    }

    const StateID next = pendingTransition;
    pendingTransition = StateID::None;
    return next;
}

StateID GameState::update(float dt) {
    if (context.window.hasFocus()) {
        updatePlayerMovement(dt);
    }
    syncPlayerLabels();

    const StateID next = pendingTransition;
    pendingTransition = StateID::None;
    return next;
}

void GameState::render() {
    const sf::Vector2u winSize = context.window.getSize();
    const float w = static_cast<float>(winSize.x);
    const float h = static_cast<float>(winSize.y);

    // 1. World camera centered on the local player
    sf::View worldView(sf::FloatRect({0.f, 0.f}, {w, h}));
    worldView.setCenter(playerPos);
    context.window.setView(worldView);

    context.window.draw(arenaFloor);
    context.window.draw(arenaBorder);
    context.window.draw(playerShape);
    if (playerNameText) {
        context.window.draw(*playerNameText);
    }

    // 2. Screen-space HUD overlay
    context.window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {w, h})));
    if (hudText) {
        hudText->setPosition({20.f, 16.f});
        context.window.draw(*hudText);
    }
}