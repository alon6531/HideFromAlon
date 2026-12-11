//
// Created by User on 04/12/2026.
//

#include "GameEngine.h"

#include "states/Game/GameState.h"
#include "states/HomePage/CreatePlayerState.h"
#include "states/HomePage/HomeState.h"
#include "states/HomePage/LoginState.h"
#include "states/HomePage/MenuState.h"
#include "states/HomePage/SettingsState.h"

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
    if (!stateStack.empty()) {
        const StateID nextState = stateStack.back()->update(deltaTime);
        if (nextState != StateID::None) {
            changeState(nextState);
        }
    }
}

void GameEngine::render() {
    window.clear(sf::Color(24, 26, 32));
    if (!stateStack.empty()) {
        stateStack.back()->render();
    }
    window.display();
}

void GameEngine::handleEvent(const sf::Event& event) {
    StateID nextState = StateID::None;

    if (event.is<sf::Event::Closed>()) {
        nextState = StateID::Quit;
    } else if (!stateStack.empty()) {
        nextState = stateStack.back()->handleEvent(event);
    }

    if (nextState != StateID::None) {
        changeState(nextState);
    }
}

void GameEngine::changeState(StateID nextId) {
    if (nextId == StateID::Settings) {
        stateStack.push_back(std::make_unique<SettingsState>(context));
        stateStack.back()->onEnter();
    } else if (nextId == StateID::Pop) {
        if (stateStack.size() > 1) {
            stateStack.back()->onExit();
            stateStack.pop_back();
        }
    } else {
        while (!stateStack.empty()) {
            stateStack.back()->onExit();
            stateStack.pop_back();
        }

        std::unique_ptr<State> nextState = nullptr;
        switch (nextId) {
            case StateID::Menu:
                nextState = std::make_unique<MenuState>(context);
                break;
            case StateID::Login:
                nextState = std::make_unique<LoginState>(context);
                break;
            case StateID::CreatePlayer:
                nextState = std::make_unique<CreatePlayerState>(context);
                break;
            case StateID::Home:
                nextState = std::make_unique<HomeState>(context);
                break;
            case StateID::Game:
                nextState = std::make_unique<GameState>(context);
                break;
            case StateID::Quit:
            case StateID::None:
            default:
                isRunning = false;
                window.close();
                break;
        }

        if (nextState) {
            stateStack.push_back(std::move(nextState));
            stateStack.back()->onEnter();
        }
    }
}