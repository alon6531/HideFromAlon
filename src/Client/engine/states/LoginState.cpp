#include "LoginState.h"
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>

LoginState::LoginState(AppContext& ctx)
    : State(ctx),
      context(ctx),
      fontLoaded(tryLoadDefaultFont(font)) {
    if (fontLoaded) {
        titleText.emplace(font, "Login", 54);
        titleText->setFillColor(sf::Color(245, 248, 255));
        titleText->setStyle(sf::Text::Bold);

        statusText.emplace(font, "", 18);
        statusText->setFillColor(sf::Color(240, 115, 115));

        usernameField.emplace(font, "Username", "Enter username...", false);
        if (context.settings.playerName.has_value()) {
            usernameField->value = *context.settings.playerName;
        }

        passwordField.emplace(font, "Password", "Enter password...", true);

        submitButton.emplace(font, "Login", 24);
        backButton.emplace(font, "Back", 24);
    }

    setActiveField(usernameField && !usernameField->value.empty() ? ActiveField::Password : ActiveField::Username);
    layoutUi();
}

void LoginState::setActiveField(ActiveField field) {
    activeField = field;
    caretTimer = 0.f;
    showCaret = true;

    if (usernameField) {
        usernameField->setFocused(activeField == ActiveField::Username);
        usernameField->syncDisplayText(showCaret);
    }
    if (passwordField) {
        passwordField->setFocused(activeField == ActiveField::Password);
        passwordField->syncDisplayText(showCaret);
    }
}

void LoginState::submitLogin() {
    // TODO: REST API POST /login
}

void LoginState::layoutUi() {
    const sf::Vector2u winSize = context.window.getSize();
    const float w = static_cast<float>(winSize.x);
    const float h = static_cast<float>(winSize.y);
    const float cx = w * 0.5f;
    const float minDim = std::min(w, h);

    context.window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {w, h})));

    if (titleText) {
        titleText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.075f, 28.f, 92.f)));
        centerTextOrigin(*titleText);
        titleText->setPosition({cx, h * 0.18f});
    }

    const sf::Vector2f fieldSize{
        std::clamp(w * 0.32f, 260.f, 520.f),
        std::clamp(h * 0.068f, 40.f, 72.f)
    };

    if (usernameField) {
        usernameField->setCenter({cx, h * 0.36f}, fieldSize);
        usernameField->syncDisplayText(showCaret);
    }
    if (passwordField) {
        passwordField->setCenter({cx, h * 0.51f}, fieldSize);
        passwordField->syncDisplayText(showCaret);
    }

    if (statusText) {
        statusText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.024f, 13.f, 28.f)));
        centerTextOrigin(*statusText);
        statusText->setPosition({cx, h * 0.60f});
    }

    const float gap = fieldSize.x * 0.06f;
    const sf::Vector2f btnSize{
        (fieldSize.x - gap) * 0.5f,
        std::clamp(h * 0.07f, 42.f, 76.f)
    };

    if (backButton) {
        backButton->setCenter({cx - (btnSize.x + gap) * 0.5f, h * 0.69f}, btnSize);
    }
    if (submitButton) {
        submitButton->setCenter({cx + (btnSize.x + gap) * 0.5f, h * 0.69f}, btnSize);
    }
}

StateID LoginState::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Resized>()) {
        layoutUi();
    } else if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2f mousePos = context.window.mapPixelToCoords(moved->position);
        if (submitButton) submitButton->updateHover(mousePos);
        if (backButton) backButton->updateHover(mousePos);
    } else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (pressed->button == sf::Mouse::Button::Left) {
            const sf::Vector2f clickPos = context.window.mapPixelToCoords(pressed->position);
            if (usernameField && usernameField->contains(clickPos)) {
                setActiveField(ActiveField::Username);
            } else if (passwordField && passwordField->contains(clickPos)) {
                setActiveField(ActiveField::Password);
            } else if (submitButton && submitButton->contains(clickPos)) {
                submitLogin();
            } else if (backButton && backButton->contains(clickPos)) {
                pendingTransition = StateID::Menu;
            } else {
                setActiveField(ActiveField::None);
            }
        }
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            pendingTransition = StateID::Menu;
        } else if (key->code == sf::Keyboard::Key::Tab) {
            setActiveField(activeField == ActiveField::Username ? ActiveField::Password : ActiveField::Username);
        } else if (key->code == sf::Keyboard::Key::Enter) {
            submitLogin();
        }
    } else if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
        UiTextField* target = nullptr;
        if (activeField == ActiveField::Username && usernameField) {
            target = &(*usernameField);
        } else if (activeField == ActiveField::Password && passwordField) {
            target = &(*passwordField);
        }

        if (target) {
            target->handleTextEntered(text->unicode);
            caretTimer = 0.f;
            showCaret = true;
            target->syncDisplayText(showCaret);
        }
    }

    const StateID next = pendingTransition;
    pendingTransition = StateID::None;
    return next;
}

StateID LoginState::update(float dt) {
    caretTimer += dt;
    if (caretTimer >= 0.5f) {
        caretTimer = 0.f;
        showCaret = !showCaret;
        if (usernameField) usernameField->syncDisplayText(showCaret);
        if (passwordField) passwordField->syncDisplayText(showCaret);
    }
    return StateID::None;
}

void LoginState::render() {
    if (titleText) context.window.draw(*titleText);
    if (usernameField) usernameField->draw(context.window);
    if (passwordField) passwordField->draw(context.window);
    if (statusText && !statusText->getString().isEmpty()) {
        context.window.draw(*statusText);
    }
    if (backButton) backButton->draw(context.window);
    if (submitButton) submitButton->draw(context.window);
}