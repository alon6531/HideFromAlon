#include "LoginState.h"
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <SFML/Network/Http.hpp>
#include <nlohmann/json.hpp>
#include <cstdio>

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
    std::string username = usernameField ? usernameField->value : "";
    std::string password = passwordField ? passwordField->value : "";
    bool isValid = true;

    if (username.empty() || password.empty()) {
        if (statusText) {
            statusText->setFillColor(sf::Color(240, 115, 115));
            statusText->setString("Please enter both username and password.");
        }
        isValid = false;
    }

    if (isValid) {
        nlohmann::json payload;
        payload["username"] = username;
        payload["password"] = password;

        sf::Http http(context.settings.apiHost, context.settings.apiPort);
        sf::Http::Request request("/login", sf::Http::Request::Method::Post);
        request.setField("Content-Type", "application/json");
        request.setBody(payload.dump());

        sf::Http::Response response = http.sendRequest(request, sf::seconds(5.0f));
        sf::Http::Response::Status status = response.getStatus();

        if (status == sf::Http::Response::Status::Ok) {
            nlohmann::json data = nlohmann::json::parse(response.getBody(), nullptr, false);
            if (!data.is_discarded() && data.contains("id") && data.contains("username") && data.contains("color")) {
                PlayerSession session;
                session.id = data["id"].get<int>();
                session.username = data["username"].get<std::string>();
                session.color = hexToColor(data["color"].get<std::string>());

                context.settings.playerName = session.username;
                context.currentPlayer = session;

                if (statusText) {
                    statusText->setFillColor(sf::Color::Green);
                    statusText->setString("Login successful!");
                }
                pendingTransition = StateID::Home;
            } else if (statusText) {
                statusText->setFillColor(sf::Color(240, 115, 115));
                statusText->setString("Unexpected response from server.");
            }
        } else if (status == sf::Http::Response::Status::Unauthorized) {
            if (statusText) {
                statusText->setFillColor(sf::Color(240, 115, 115));
                statusText->setString("Invalid username or password.");
            }
        } else if (status == sf::Http::Response::Status::ConnectionFailed) {
            if (statusText) {
                statusText->setFillColor(sf::Color(240, 115, 115));
                statusText->setString("Cannot reach server. Check connection.");
            }
        } else if (statusText) {
            statusText->setFillColor(sf::Color(240, 115, 115));
            statusText->setString("Login failed.");
        }
    }

    if (statusText) {
        const float w = static_cast<float>(context.window.getSize().x);
        const float h = static_cast<float>(context.window.getSize().y);
        centerTextOrigin(*statusText);
        statusText->setPosition({w * 0.5f, h * 0.60f});
    }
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
        std::size_t maxLen = 32;

        if (activeField == ActiveField::Username && usernameField) {
            target = &(*usernameField);
            maxLen = 32;
        } else if (activeField == ActiveField::Password && passwordField) {
            target = &(*passwordField);
            maxLen = 128;
        }

        if (target && (text->unicode == 8 || (text->unicode >= 32 && text->unicode < 127))) {
            target->handleTextEntered(text->unicode, maxLen);
            caretTimer = 0.f;
            showCaret = true;
            target->syncDisplayText(showCaret);
            if (statusText) {
                statusText->setString("");
            }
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
    const StateID nextState = pendingTransition;
    pendingTransition = StateID::None;
    return nextState;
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