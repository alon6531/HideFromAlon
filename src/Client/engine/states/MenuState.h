//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_MENUSTATE_H
#define HIDEFROMALON_MENUSTATE_H


#include "../AppContext.h"
#include "../State.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/Text.hpp>
#include <atomic>
#include <optional>
#include <string>
#include <thread>

class MenuState final : public State {
public:
    explicit MenuState(AppContext& context);
    ~MenuState() override;

    StateID handleEvent(const sf::Event& event) override;
    StateID update(float dt) override;
    void render() override;

private:
    struct UiButton {
        sf::RectangleShape box;
        sf::Text label;
        bool hovered{false};

        UiButton(const sf::Font& font, const std::string& text, unsigned int charSize);
        void setCenter(sf::Vector2f center, sf::Vector2f size);
        void updateHover(sf::Vector2f mousePos);
        bool contains(sf::Vector2f point) const;
        void draw(sf::RenderTarget& target) const;
    };

    void startHealthCheck();
    void layoutUi();

    AppContext& context;
    sf::Font font;
    bool fontLoaded{false};

    // Health check state
    std::atomic<bool> serverHealthy{false};
    std::atomic<bool> stopHealthWorker{false};
    std::atomic<int> healthAttempts{0};
    std::jthread healthWorker;
    float loadingTimer{0.f};

    // Loading UI
    sf::CircleShape spinnerRing;
    std::optional<sf::Text> loadingTitleText;
    std::optional<sf::Text> loadingStatusText;

    // Main Menu UI
    std::optional<sf::Text> titleText;
    std::optional<sf::Text> subtitleText;
    std::optional<UiButton> startButton;

    StateID pendingTransition{StateID::None};
};


#endif //HIDEFROMALON_MENUSTATE_H