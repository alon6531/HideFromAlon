//
// Created by User on 05/12/2026.
//

#include "HomeState.h"
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>

HomeState::HomeState(AppContext& ctx)
    : State(ctx),
      context(ctx),
      fontLoaded(tryLoadDefaultFont(font)) {
    profileCard.setFillColor(sf::Color(28, 34, 46));
    profileCard.setOutlineThickness(2.f);
    profileCard.setOutlineColor(sf::Color(75, 92, 122));

    playerColorBadge.setOutlineThickness(2.5f);
    playerColorBadge.setOutlineColor(sf::Color(235, 240, 250));

    if (fontLoaded) {
        titleText.emplace(font, "Hide From Alon", 56);
        titleText->setFillColor(sf::Color(245, 248, 255));
        titleText->setStyle(sf::Text::Bold);

        welcomeText.emplace(font, "", 22);
        welcomeText->setFillColor(sf::Color(210, 222, 242));

        statusText.emplace(font, "", 18);
        statusText->setFillColor(sf::Color(240, 115, 115));

        playButton.emplace(font, "Play Match", 26);
        loginButton.emplace(font, "Login", 24);
        createPlayerButton.emplace(font, "Create Player", 24);
        logoutButton.emplace(font, "Logout", 22);
    }

    syncPlayerProfileUi();
    layoutUi();
}

void HomeState::syncPlayerProfileUi() {
    const bool isLoggedIn = context.settings.playerName.has_value() && !context.settings.playerName->empty();

    if (welcomeText) {
        if (isLoggedIn) {
            welcomeText->setString("Welcome, " + *context.settings.playerName);
        } else {
            welcomeText->setString("Not signed in");
        }
    }

    if (isLoggedIn) {
        playerColorBadge.setFillColor(context.currentPlayer->color);
    } else {
        playerColorBadge.setFillColor(sf::Color(90, 100, 118));
    }
}

void HomeState::layoutUi() {
    const sf::Vector2u winSize = context.window.getSize();
    const float w = static_cast<float>(winSize.x);
    const float h = static_cast<float>(winSize.y);
    const float cx = w * 0.5f;
    const float minDim = std::min(w, h);

    context.window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {w, h})));

    if (titleText) {
        titleText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.08f, 30.f, 96.f)));
        centerTextOrigin(*titleText);
        titleText->setPosition({cx, h * 0.16f});
    }

    const sf::Vector2f cardSize{
        std::clamp(w * 0.34f, 280.f, 540.f),
        std::clamp(h * 0.085f, 48.f, 84.f)
    };
    profileCard.setSize(cardSize);
    profileCard.setOrigin(cardSize * 0.5f);
    profileCard.setPosition({cx, h * 0.30f});

    const float badgeRadius = cardSize.y * 0.26f;
    playerColorBadge.setRadius(badgeRadius);
    playerColorBadge.setOrigin({badgeRadius, badgeRadius});
    playerColorBadge.setPosition({
        cx - cardSize.x * 0.5f + badgeRadius * 2.2f,
        h * 0.30f
    });

    if (welcomeText) {
        welcomeText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.028f, 15.f, 32.f)));
        const sf::FloatRect bounds = welcomeText->getLocalBounds();
        welcomeText->setOrigin({bounds.position.x, bounds.position.y + bounds.size.y * 0.5f});
        welcomeText->setPosition({
            playerColorBadge.getPosition().x + badgeRadius * 2.0f,
            h * 0.30f
        });
    }

    const sf::Vector2f primaryBtnSize{
        cardSize.x,
        std::clamp(h * 0.075f, 44.f, 80.f)
    };

    if (playButton) {
        playButton->setCenter({cx, h * 0.44f}, primaryBtnSize);
    }

    const float gap = cardSize.x * 0.05f;
    const sf::Vector2f halfBtnSize{
        (cardSize.x - gap) * 0.5f,
        std::clamp(h * 0.068f, 40.f, 72.f)
    };

    if (loginButton) {
        loginButton->setCenter({cx - (halfBtnSize.x + gap) * 0.5f, h * 0.56f}, halfBtnSize);
    }
    if (createPlayerButton) {
        createPlayerButton->setCenter({cx + (halfBtnSize.x + gap) * 0.5f, h * 0.56f}, halfBtnSize);
    }
    if (logoutButton) {
        logoutButton->setCenter({cx, h * 0.68f}, halfBtnSize);
    }

    if (statusText) {
        statusText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.024f, 13.f, 26.f)));
        centerTextOrigin(*statusText);
        statusText->setPosition({cx, h * 0.78f});
    }
}

StateID HomeState::handleEvent(const sf::Event& event) {
    const bool isLoggedIn = context.settings.playerName.has_value() && !context.settings.playerName->empty();

    if (event.is<sf::Event::Resized>()) {
        layoutUi();
    } else if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2f mousePos = context.window.mapPixelToCoords(moved->position);
        if (playButton) playButton->updateHover(mousePos);
        if (loginButton) loginButton->updateHover(mousePos);
        if (createPlayerButton) createPlayerButton->updateHover(mousePos);
        if (logoutButton && isLoggedIn) logoutButton->updateHover(mousePos);
    } else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (pressed->button == sf::Mouse::Button::Left) {
            const sf::Vector2f clickPos = context.window.mapPixelToCoords(pressed->position);
            if (playButton && playButton->contains(clickPos)) {
                if (isLoggedIn) {
                    pendingTransition = StateID::Game;
                } else if (statusText) {
                    statusText->setFillColor(sf::Color(240, 115, 115));
                    statusText->setString("Please login or create a player first.");
                    const float w = static_cast<float>(context.window.getSize().x);
                    const float h = static_cast<float>(context.window.getSize().y);
                    centerTextOrigin(*statusText);
                    statusText->setPosition({w * 0.5f, h * 0.78f});
                }
            } else if (loginButton && loginButton->contains(clickPos)) {
                pendingTransition = StateID::Login;
            } else if (createPlayerButton && createPlayerButton->contains(clickPos)) {
                pendingTransition = StateID::CreatePlayer;
            } else if (logoutButton && isLoggedIn && logoutButton->contains(clickPos)) {
                context.settings.playerName.reset();
                context.currentPlayer->color = sf::Color::White;
                syncPlayerProfileUi();
                if (statusText) {
                    statusText->setFillColor(sf::Color(180, 200, 230));
                    statusText->setString("Logged out.");
                    const float w = static_cast<float>(context.window.getSize().x);
                    const float h = static_cast<float>(context.window.getSize().y);
                    centerTextOrigin(*statusText);
                    statusText->setPosition({w * 0.5f, h * 0.78f});
                }
            }
        }
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Enter && isLoggedIn) {
            pendingTransition = StateID::Game;
        }
    }

    const StateID next = pendingTransition;
    pendingTransition = StateID::None;
    return next;
}

StateID HomeState::update(float dt) {
    (void)dt;
    return StateID::None;
}

void HomeState::render() {
    const bool isLoggedIn = context.settings.playerName.has_value() && !context.settings.playerName->empty();

    if (titleText) context.window.draw(*titleText);
    context.window.draw(profileCard);
    context.window.draw(playerColorBadge);
    if (welcomeText) context.window.draw(*welcomeText);

    if (playButton) playButton->draw(context.window);
    if (loginButton) loginButton->draw(context.window);
    if (createPlayerButton) createPlayerButton->draw(context.window);
    if (logoutButton && isLoggedIn) logoutButton->draw(context.window);

    if (statusText && !statusText->getString().isEmpty()) {
        context.window.draw(*statusText);
    }
}
