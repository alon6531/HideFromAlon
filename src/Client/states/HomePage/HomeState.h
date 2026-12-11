//
// Created by User on 05/12/2026.
//

#ifndef HIDEFROMALON_HOMESTATE_H
#define HIDEFROMALON_HOMESTATE_H



#include "../../engine/AppContext.h"
#include "../State.h"
#include "../../engine/Ui/UiBasics.h"
#include "../../engine/Ui/UiButton.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <optional>
#include <string>

class HomeState final : public State {
public:
    explicit HomeState(AppContext& context);

    StateID handleEvent(const sf::Event& event) override;
    StateID update(float dt) override;
    void render() override;

private:
    void layoutUi();
    void syncPlayerProfileUi();

    AppContext& context;
    sf::Font font;
    bool fontLoaded{false};

    sf::RectangleShape profileCard;
    sf::CircleShape playerColorBadge;

    std::optional<sf::Text> titleText;
    std::optional<sf::Text> welcomeText;
    std::optional<sf::Text> statusText;

    std::optional<UiButton> playButton;
    std::optional<UiButton> loginButton;
    std::optional<UiButton> createPlayerButton;
    std::optional<UiButton> logoutButton;

    StateID pendingTransition{StateID::None};
};



#endif //HIDEFROMALON_HOMESTATE_H
