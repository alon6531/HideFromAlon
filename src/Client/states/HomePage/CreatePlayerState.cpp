#include "CreatePlayerState.h"
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <SFML/Network/Http.hpp>
#include <nlohmann/json.hpp>
#include <cstdio>


CreatePlayerState::CreatePlayerState(AppContext& ctx)
    : State(ctx),
    context(ctx),
    fontLoaded(tryLoadDefaultFont(font)),
    colorOptions{{
        {"Crimson", sf::Color(225, 70, 85), sf::CircleShape{}},
        {"Ocean",   sf::Color(70, 145, 240), sf::CircleShape{}},
        {"Emerald", sf::Color(65, 195, 125), sf::CircleShape{}},
        {"Amber",   sf::Color(240, 180, 60), sf::CircleShape{}},
        {"Violet",  sf::Color(165, 95, 235), sf::CircleShape{}},
        {"Cyan",    sf::Color(60, 210, 220), sf::CircleShape{}}
    }}{
    for (auto& opt : colorOptions) {
        opt.swatch.setPointCount(32);
        opt.swatch.setFillColor(opt.color);
        opt.swatch.setOutlineColor(sf::Color(30, 36, 48));
    }

    selectionRing.setPointCount(32);
    selectionRing.setFillColor(sf::Color::Transparent);
    selectionRing.setOutlineColor(sf::Color(245, 248, 255));

    if (fontLoaded) {
        titleText.emplace(font, "Create Player", 54);
        titleText->setFillColor(sf::Color(245, 248, 255));
        titleText->setStyle(sf::Text::Bold);

        colorLabelText.emplace(font, "", 18);
        colorLabelText->setFillColor(sf::Color(185, 200, 225));

        statusText.emplace(font, "", 18);
        statusText->setFillColor(sf::Color(240, 115, 115));

        usernameField.emplace(font, "Username", "Choose a username...", false);
        passwordField.emplace(font, "Password", "Choose a password...", true);
        confirmPasswordField.emplace(font, "Confirm Password", "Re-enter password...", true);

        createButton.emplace(font, "Create", 24);
        backButton.emplace(font, "Back", 24);
    }

    selectColor(0);
    setActiveField(ActiveField::Username);
    layoutUi();
}

void CreatePlayerState::setActiveField(ActiveField field) {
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
    if (confirmPasswordField) {
        confirmPasswordField->setFocused(activeField == ActiveField::ConfirmPassword);
        confirmPasswordField->syncDisplayText(showCaret);
    }
}

void CreatePlayerState::selectColor(std::size_t index) {
    if (index >= colorOptions.size()) return;
    selectedColorIndex = index;

    if (colorLabelText) {
        colorLabelText->setString("Player Color: " + colorOptions[selectedColorIndex].name);
    }
    selectionRing.setPosition(colorOptions[selectedColorIndex].swatch.getPosition());
}

void CreatePlayerState::submitCreatePlayer() {
    std::string username = colorLabelText ? usernameField.value().value: "";
    std::string password = passwordField ? passwordField.value().value : "";
    std::string confirmPassword = confirmPasswordField ? confirmPasswordField.value().value : "";
    std::string selectedColorHex = colorToHex(colorOptions[selectedColorIndex].color);

    bool isValid = statusText ? true: false;

    if (statusText && username.size() < 3) {
        statusText.value().setString("Username must be at least 3 characters.");
        isValid = false;
    } else if (password.size() < 6) {
        statusText.value().setString("Password must be at least 6 characters.");
        isValid = false;
    } else if (password != confirmPassword) {
        statusText.value().setString("Passwords do not match.");
        isValid = false;
    }

    if (isValid) {
        nlohmann::json payload;
        payload["username"] = username;
        payload["password"] = password;
        payload["color"] = selectedColorHex;

        // Note: sf::Http expects the hostname without "http://"
        sf::Http http(context.settings.apiHost, context.settings.apiPort);
        sf::Http::Request request("/register", sf::Http::Request::Method::Post);
        request.setField("Content-Type", "application/json");
        request.setBody(payload.dump());

        sf::Http::Response response = http.sendRequest(request, sf::seconds(5.0f));
        sf::Http::Response::Status status = response.getStatus();

        if (status == sf::Http::Response::Status::Created) {
            statusText.value().setFillColor(sf::Color::Green);
            statusText.value().setString("Account created! Returning to home...");
            redirectToMenu = true;
            redirectTimer = 1.2f; // Brief delay so the player sees the green confirmation
        } else if (static_cast<int>(status) == 409) {
            statusText.value().setFillColor(sf::Color(255, 110, 110));
            statusText.value().setString("Username is already taken.");
        } else if (status == sf::Http::Response::Status::ConnectionFailed) {
            statusText.value().setFillColor(sf::Color(255, 110, 110));
            statusText.value().setString("Cannot reach server. Check connection.");
        } else {
            std::string errorDetail = "Registration failed.";
            nlohmann::json errorJson = nlohmann::json::parse(response.getBody(), nullptr, false);
            if (!errorJson.is_discarded() && errorJson.contains("detail") && errorJson["detail"].is_string()) {
                errorDetail = errorJson["detail"].get<std::string>();
            }
            statusText.value().setFillColor(sf::Color(255, 110, 110));
            statusText.value().setString(errorDetail);
        }

        // Re-center statusText horizontally after updating its string
        const sf::Vector2u winSize = context.window.getSize();
        const float w = static_cast<float>(winSize.x);
        const sf::FloatRect bounds = statusText.value().getLocalBounds();
        statusText.value().setOrigin({bounds.position.x + bounds.size.x * 0.5f, bounds.position.y + bounds.size.y * 0.5f});
        statusText.value().setPosition({w * 0.5f, statusText.value().getPosition().y});
    }
}

void CreatePlayerState::layoutUi() {
    const sf::Vector2u winSize = context.window.getSize();
    const float w = static_cast<float>(winSize.x);
    const float h = static_cast<float>(winSize.y);
    const float cx = w * 0.5f;
    const float minDim = std::min(w, h);

    context.window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {w, h})));

    if (titleText) {
        titleText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.07f, 26.f, 86.f)));
        centerTextOrigin(*titleText);
        titleText->setPosition({cx, h * 0.12f});
    }

    const sf::Vector2f fieldSize{
        std::clamp(w * 0.32f, 260.f, 520.f),
        std::clamp(h * 0.060f, 36.f, 64.f)
    };

    if (usernameField) {
        usernameField->setCenter({cx, h * 0.26f}, fieldSize);
        usernameField->syncDisplayText(showCaret);
    }
    if (passwordField) {
        passwordField->setCenter({cx, h * 0.39f}, fieldSize);
        passwordField->syncDisplayText(showCaret);
    }
    if (confirmPasswordField) {
        confirmPasswordField->setCenter({cx, h * 0.52f}, fieldSize);
        confirmPasswordField->syncDisplayText(showCaret);
    }

    // Color picker section aligned to the left edge of the text fields
    const float leftEdge = cx - fieldSize.x * 0.5f;
    if (colorLabelText) {
        const unsigned int labelSize = static_cast<unsigned int>(std::clamp(fieldSize.y * 0.34f, 13.f, 24.f));
        colorLabelText->setCharacterSize(labelSize);
        colorLabelText->setPosition({leftEdge, h * 0.585f});
    }

    const float count = static_cast<float>(colorOptions.size());
    const float maxRadius = fieldSize.x / (count * 2.6f);
    const float swatchRadius = std::clamp(std::min(fieldSize.y * 0.36f, maxRadius), 12.f, 26.f);
    const float step = (fieldSize.x - swatchRadius * 2.f) / std::max(1.f, count - 1.f);
    const float swatchY = h * 0.655f;

    for (std::size_t i = 0; i < colorOptions.size(); ++i) {
        auto& swatch = colorOptions[i].swatch;
        swatch.setRadius(swatchRadius);
        swatch.setOrigin({swatchRadius, swatchRadius});
        swatch.setOutlineThickness(std::max(1.5f, swatchRadius * 0.12f));
        swatch.setPosition({leftEdge + swatchRadius + step * static_cast<float>(i), swatchY});
    }

    const float ringRadius = swatchRadius + std::max(3.f, swatchRadius * 0.22f);
    selectionRing.setRadius(ringRadius);
    selectionRing.setOrigin({ringRadius, ringRadius});
    selectionRing.setOutlineThickness(std::max(2.f, swatchRadius * 0.14f));
    selectionRing.setPosition(colorOptions[selectedColorIndex].swatch.getPosition());

    if (statusText) {
        statusText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.024f, 13.f, 28.f)));
        centerTextOrigin(*statusText);
        statusText->setPosition({cx, h * 0.725f});
    }

    const float gap = fieldSize.x * 0.06f;
    const sf::Vector2f btnSize{
        (fieldSize.x - gap) * 0.5f,
        std::clamp(h * 0.065f, 38.f, 70.f)
    };

    if (backButton) {
        backButton->setCenter({cx - (btnSize.x + gap) * 0.5f, h * 0.80f}, btnSize);
    }
    if (createButton) {
        createButton->setCenter({cx + (btnSize.x + gap) * 0.5f, h * 0.80f}, btnSize);
    }
}

StateID CreatePlayerState::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Resized>()) {
        layoutUi();
    } else if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2f mousePos = context.window.mapPixelToCoords(moved->position);
        if (createButton) createButton->updateHover(mousePos);
        if (backButton) backButton->updateHover(mousePos);
    } else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (pressed->button == sf::Mouse::Button::Left) {
            const sf::Vector2f clickPos = context.window.mapPixelToCoords(pressed->position);

            bool handledSwatch = false;
            for (std::size_t i = 0; i < colorOptions.size(); ++i) {
                if (colorOptions[i].swatch.getGlobalBounds().contains(clickPos)) {
                    selectColor(i);
                    handledSwatch = true;
                }
            }

            if (!handledSwatch) {
                if (usernameField && usernameField->contains(clickPos)) {
                    setActiveField(ActiveField::Username);
                } else if (passwordField && passwordField->contains(clickPos)) {
                    setActiveField(ActiveField::Password);
                } else if (confirmPasswordField && confirmPasswordField->contains(clickPos)) {
                    setActiveField(ActiveField::ConfirmPassword);
                } else if (createButton && createButton->contains(clickPos)) {
                    submitCreatePlayer();
                } else if (backButton && backButton->contains(clickPos)) {
                    pendingTransition = StateID::Menu;
                } else {
                    setActiveField(ActiveField::None);
                }
            }
        }
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            pendingTransition = StateID::Menu;
        } else if (key->code == sf::Keyboard::Key::Tab) {
            if (activeField == ActiveField::Username) {
                setActiveField(ActiveField::Password);
            } else if (activeField == ActiveField::Password) {
                setActiveField(ActiveField::ConfirmPassword);
            } else {
                setActiveField(ActiveField::Username);
            }
        } else if (key->code == sf::Keyboard::Key::Left) {
            selectColor((selectedColorIndex + colorOptions.size() - 1) % colorOptions.size());
        } else if (key->code == sf::Keyboard::Key::Right) {
            selectColor((selectedColorIndex + 1) % colorOptions.size());
        } else if (key->code == sf::Keyboard::Key::Enter) {
            submitCreatePlayer();
        }
    } else if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
        UiTextField* target = nullptr;
        if (activeField == ActiveField::Username && usernameField) {
            target = &(*usernameField);
        } else if (activeField == ActiveField::Password && passwordField) {
            target = &(*passwordField);
        } else if (activeField == ActiveField::ConfirmPassword && confirmPasswordField) {
            target = &(*confirmPasswordField);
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

StateID CreatePlayerState::update(float dt) {
    caretTimer += dt;
    if (caretTimer >= 0.5f) {
        caretTimer = 0.f;
        showCaret = !showCaret;
        if (usernameField) usernameField->syncDisplayText(showCaret);
        if (passwordField) passwordField->syncDisplayText(showCaret);
        if (confirmPasswordField) confirmPasswordField->syncDisplayText(showCaret);
    }

    if (redirectToMenu) {
        redirectTimer -= dt;
        if (redirectTimer <= 0.0f) {
            pendingTransition = StateID::Menu;
        }
    }

    StateID nextState = pendingTransition;
    pendingTransition = StateID::None;
    return nextState;
}

void CreatePlayerState::render() {
    if (titleText) context.window.draw(*titleText);
    if (usernameField) usernameField->draw(context.window);
    if (passwordField) passwordField->draw(context.window);
    if (confirmPasswordField) confirmPasswordField->draw(context.window);

    if (colorLabelText) context.window.draw(*colorLabelText);
    for (const auto& opt : colorOptions) {
        context.window.draw(opt.swatch);
    }
    context.window.draw(selectionRing);

    if (statusText && !statusText->getString().isEmpty()) {
        context.window.draw(*statusText);
    }
    if (backButton) backButton->draw(context.window);
    if (createButton) createButton->draw(context.window);
}