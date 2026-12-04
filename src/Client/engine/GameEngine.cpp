//
// Created by User on 04/12/2026.
//

#include "GameEngine.h"
#include "states/MenuState.h"

GameEngine::GameEngine(const std::string& title, ClientSettings cfg)
    : settings(std::move(cfg)),
      window(
          sf::VideoMode({settings.width, settings.height}),
          title,
          sf::Style::Default,
          settings.fullscreen ? sf::State::Fullscreen : sf::State::Windowed
      ),
      context{window, netClient, settings} {
    window.setFramerateLimit(settings.frameLimit);
}

void GameEngine::run(StateID initialState) {
    changeState(initialState);
    sf::Clock clock;

    while (isRunning && window.isOpen()) {
        const float dt = clock.restart().asSeconds();

        while (const std::optional event = window.pollEvent()) {
            handleEvent(*event);
        }

        if (isRunning) {
            update(dt);
        }

        if (isRunning && window.isOpen()) {
            render();
        }
    }
}

void GameEngine::update(float deltaTime) {
    if (currentState) {
        const StateID nextState = currentState->update(deltaTime);
        if (nextState != StateID::None) {
            changeState(nextState);
        }
    }
}

void GameEngine::render() {
    window.clear(sf::Color(24, 26, 32));
    if (currentState) {
        currentState->render();
    }
    window.display();
}

void GameEngine::handleEvent(const sf::Event& event) {
    StateID nextState = StateID::None;

    if (event.is<sf::Event::Closed>()) {
        nextState = StateID::Quit;
    } else if (currentState) {
        nextState = currentState->handleEvent(event);
    }

    if (nextState != StateID::None) {
        changeState(nextState);
    }
}

void GameEngine::changeState(StateID nextId) {
    if (currentState) {
        currentState->onExit();
        currentState.reset();
    }

    switch (nextId) {
        case StateID::Menu:
            currentState = std::make_unique<MenuState>(context);
            break;
        case StateID::Game:
            // currentState = std::make_unique<GameState>(context);
            isRunning = false;
            window.close();
            break;
        case StateID::Quit:
        case StateID::None:
        default:
            isRunning = false;
            window.close();
            break;
    }

    if (currentState) {
        currentState->onEnter();
    }
}