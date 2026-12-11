//
// Created by User on 11/12/2026.
//

#ifndef HIDEFROMALON_GAMESTATE_H
#define HIDEFROMALON_GAMESTATE_H

#include "../../engine/AppContext.h"
#include "../State.h"
#include "../../engine/Ui/UiBasics.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <SFML/System/Vector2.hpp>
#include <optional>
#include <string>

class GameState final : public State {
public:
    explicit GameState(AppContext& context);

    StateID handleEvent(const sf::Event& event) override;
    StateID update(float dt) override;
    void render() override;

private:
    void initArena();
    void updatePlayerMovement(float dt);
    void syncPlayerLabels();

    AppContext& context;
    sf::Font font;
    bool fontLoaded{false};

    sf::Vector2f arenaSize{1600.f, 1000.f};
    sf::RectangleShape arenaFloor;
    sf::RectangleShape arenaBorder;

    sf::CircleShape playerShape;
    sf::Vector2f playerPos{800.f, 500.f};
    float playerRadius{22.f};
    float moveSpeed{340.f};

    std::optional<sf::Text> playerNameText;
    std::optional<sf::Text> hudText;

    StateID pendingTransition{StateID::None};
};

#endif //HIDEFROMALON_GAMESTATE_H