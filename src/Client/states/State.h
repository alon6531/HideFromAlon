//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_STATE_H
#define HIDEFROMALON_STATE_H

#include "../engine/AppContext.h"
#include <SFML/Window/Event.hpp>

enum class StateID {
    None,
    Menu,
    Login,
    CreatePlayer,
    Settings,
    Game,
    Home,
    Pop,
    Quit
};
class State {
public:
    explicit State(AppContext& context) : m_context(context) {}
    virtual ~State() = default;

    virtual void onEnter() {}
    virtual void onExit() {}

    virtual StateID handleEvent(const sf::Event& event) = 0;
    virtual StateID update(float dt) = 0;
    virtual void render() = 0;

protected:
    AppContext& m_context;
};

#endif //HIDEFROMALON_STATE_H