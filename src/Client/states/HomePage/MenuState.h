//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_MENUSTATE_H
#define HIDEFROMALON_MENUSTATE_H


#include "../../engine/AppContext.h"
#include "../State.h"
#include <SFML/Graphics/CircleShape.hpp>
#include "../../engine/Ui/UiButton.h"
#include <atomic>
#include <condition_variable>
#include <optional>
#include <thread>

class MenuState final : public State {
public:
    explicit MenuState(AppContext& context);
    ~MenuState() override;

    StateID handleEvent(const sf::Event& event) override;
    StateID update(float dt) override;
    void render() override;

private:

    void startHealthCheck();
    void layoutUi();

    AppContext& context;
    sf::Font font;
    bool fontLoaded{false};

    // Health check state
    // Health check state
    std::atomic<bool> serverHealthy{false};
    std::atomic<bool> stopHealthWorker{false};
    std::atomic<int> healthAttempts{0};
    std::mutex healthMutex;
    std::condition_variable healthCv;
    std::jthread healthWorker;
    float loadingTimer{0.f};

    // Loading UI
    sf::CircleShape spinnerRing;
    std::optional<sf::Text> loadingTitleText;
    std::optional<sf::Text> loadingStatusText;

    // Main Menu UI
    std::optional<sf::Text> titleText;
    std::optional<sf::Text> subtitleText;
    std::optional<UiButton> loginButton;
    std::optional<UiButton> createPlayerButton;
    std::optional<UiButton> settingsButton;

    StateID pendingTransition{StateID::None};

};


#endif //HIDEFROMALON_MENUSTATE_H