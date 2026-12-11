//
// Created by User on 04/12/2026.
//

#include "SettingsState.h"
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/VideoMode.hpp>
#include <algorithm>
#include <charconv>

namespace {
std::string formatResolution(sf::Vector2u res) {
    return std::to_string(res.x) + "x" + std::to_string(res.y);
}
} // namespace

SettingsState::SettingsState(AppContext& ctx)
    : State(ctx),
      context(ctx),
      fontLoaded(tryLoadDefaultFont(font)),
      resolutionPresets{
          {1280, 720},
          {1600, 900},
          {1920, 1080},
          {2560, 1440}
      },
      fullscreenDraft(ctx.settings.fullscreen) {
    const sf::Vector2u currentRes{context.settings.width, context.settings.height};
    const auto it = std::find(resolutionPresets.begin(), resolutionPresets.end(), currentRes);
    if (it != resolutionPresets.end()) {
        resolutionIndex = static_cast<std::size_t>(std::distance(resolutionPresets.begin(), it));
    } else if (currentRes.x > 0 && currentRes.y > 0) {
        resolutionPresets.insert(resolutionPresets.begin(), currentRes);
        resolutionIndex = 0;
    }

    for (std::size_t i = 0; i < kFramePresets.size(); ++i) {
        if (kFramePresets[i] == context.settings.frameLimit) {
            framePresetIndex = i;
        }
    }

    if (fontLoaded) {
        titleText.emplace(font, "Settings", 54);
        titleText->setFillColor(sf::Color(245, 248, 255));
        titleText->setStyle(sf::Text::Bold);

        statusText.emplace(font, "", 18);
        statusText->setFillColor(sf::Color(120, 225, 155));

        apiHostField.emplace(font, "API Host", "127.0.0.1", false);
        apiHostField->value = context.settings.apiHost;

        apiPortField.emplace(font, "API Port", "8080", false);
        apiPortField->value = std::to_string(context.settings.apiPort);

        resolutionButton.emplace(font, "Window: " + formatResolution(resolutionPresets[resolutionIndex]), 22);
        fpsButton.emplace(font, "FPS Limit: " + std::to_string(kFramePresets[framePresetIndex]), 22);
        fullscreenButton.emplace(font, std::string("Fullscreen: ") + (fullscreenDraft ? "On" : "Off"), 22);

        saveButton.emplace(font, "Save", 24);
        backButton.emplace(font, "Back", 24);
    }

    setActiveField(ActiveField::None);
    layoutUi();
}

void SettingsState::setActiveField(ActiveField field) {
    activeField = field;
    caretTimer = 0.f;
    showCaret = true;

    if (apiHostField) {
        apiHostField->setFocused(activeField == ActiveField::ApiHost);
        apiHostField->syncDisplayText(showCaret);
    }
    if (apiPortField) {
        apiPortField->setFocused(activeField == ActiveField::ApiPort);
        apiPortField->syncDisplayText(showCaret);
    }
}

void SettingsState::cycleResolution() {
    if (resolutionPresets.empty()) return;
    clearStatus();
    resolutionIndex = (resolutionIndex + 1) % resolutionPresets.size();
    if (resolutionButton) {
        resolutionButton->label.setString("Window: " + formatResolution(resolutionPresets[resolutionIndex]));
        layoutUi();
    }
}

void SettingsState::cycleFrameLimit() {
    clearStatus();
    framePresetIndex = (framePresetIndex + 1) % kFramePresets.size();
    if (fpsButton) {
        fpsButton->label.setString("FPS Limit: " + std::to_string(kFramePresets[framePresetIndex]));
        layoutUi();
    }
}

void SettingsState::toggleFullscreen() {
    clearStatus();
    fullscreenDraft = !fullscreenDraft;
    if (fullscreenButton) {
        fullscreenButton->label.setString(std::string("Fullscreen: ") + (fullscreenDraft ? "On" : "Off"));
        layoutUi();
    }
}

void SettingsState::saveSettings() {
    if (!apiHostField || !apiPortField) return;

    if (apiHostField->value.empty()) {
        if (statusText) {
            statusText->setFillColor(sf::Color(240, 115, 115));
            statusText->setString("API Host cannot be empty.");
            centerTextOrigin(*statusText);
        }
        return;
    }

    unsigned int parsedPort = 0;
    const auto& portStr = apiPortField->value;
    const auto [ptr, ec] = std::from_chars(portStr.data(), portStr.data() + portStr.size(), parsedPort);
    if (ec != std::errc{} || ptr != portStr.data() + portStr.size() || parsedPort == 0 || parsedPort > 65535) {
        if (statusText) {
            statusText->setFillColor(sf::Color(240, 115, 115));
            statusText->setString("API Port must be between 1 and 65535.");
            centerTextOrigin(*statusText);
        }
        return;
    }

    const sf::Vector2u chosenRes = resolutionPresets[resolutionIndex];
    const bool resolutionChanged = (context.settings.width != chosenRes.x || context.settings.height != chosenRes.y);
    const bool fullscreenChanged = (context.settings.fullscreen != fullscreenDraft);

    context.settings.width = chosenRes.x;
    context.settings.height = chosenRes.y;
    context.settings.apiHost = apiHostField->value;
    context.settings.apiPort = static_cast<unsigned short>(parsedPort);
    context.settings.frameLimit = kFramePresets[framePresetIndex];
    context.settings.fullscreen = fullscreenDraft;

    // Persist to settings.json (adjust method name if your ClientSettings uses save() or saveTo())
    context.settings.save();

    if (fullscreenChanged) {
        const sf::VideoMode mode = fullscreenDraft
            ? sf::VideoMode::getDesktopMode()
            : sf::VideoMode({context.settings.width, context.settings.height});
        const sf::State windowState = fullscreenDraft ? sf::State::Fullscreen : sf::State::Windowed;
        context.window.create(mode, "HideFromAlon", sf::Style::Default, windowState);
    } else if (resolutionChanged && !fullscreenDraft) {
        context.window.setSize({context.settings.width, context.settings.height});
    }

    context.window.setFramerateLimit(context.settings.frameLimit);
    layoutUi();

    if (statusText) {
        statusText->setFillColor(sf::Color(120, 225, 155));
        statusText->setString("Settings saved.");
        centerTextOrigin(*statusText);
    }
}

void SettingsState::clearStatus() {
    if (statusText && !statusText->getString().isEmpty()) {
        statusText->setString("");
    }
}

void SettingsState::layoutUi() {
    const sf::Vector2u winSize = context.window.getSize();
    const float w = static_cast<float>(winSize.x);
    const float h = static_cast<float>(winSize.y);
    const float cx = w * 0.5f;
    const float minDim = std::min(w, h);

    context.window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {w, h})));

    if (titleText) {
        titleText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.072f, 26.f, 88.f)));
        centerTextOrigin(*titleText);
        titleText->setPosition({cx, h * 0.11f});
    }

    const sf::Vector2f fieldSize{
        std::clamp(w * 0.34f, 280.f, 540.f),
        std::clamp(h * 0.058f, 36.f, 64.f)
    };

    if (apiHostField) {
        apiHostField->setCenter({cx, h * 0.25f}, fieldSize);
        apiHostField->syncDisplayText(showCaret);
    }
    if (apiPortField) {
        apiPortField->setCenter({cx, h * 0.38f}, fieldSize);
        apiPortField->syncDisplayText(showCaret);
    }

    const sf::Vector2f fullRowBtnSize{
        fieldSize.x,
        std::clamp(h * 0.060f, 38.f, 66.f)
    };
    if (resolutionButton) {
        resolutionButton->setCenter({cx, h * 0.495f}, fullRowBtnSize);
    }

    const float gap = fieldSize.x * 0.05f;
    const sf::Vector2f toggleSize{
        (fieldSize.x - gap) * 0.5f,
        std::clamp(h * 0.060f, 38.f, 66.f)
    };

    if (fpsButton) {
        fpsButton->setCenter({cx - (toggleSize.x + gap) * 0.5f, h * 0.595f}, toggleSize);
    }
    if (fullscreenButton) {
        fullscreenButton->setCenter({cx + (toggleSize.x + gap) * 0.5f, h * 0.595f}, toggleSize);
    }

    if (statusText) {
        statusText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.024f, 13.f, 28.f)));
        centerTextOrigin(*statusText);
        statusText->setPosition({cx, h * 0.68f});
    }

    const sf::Vector2f actionBtnSize{
        (fieldSize.x - gap) * 0.5f,
        std::clamp(h * 0.065f, 40.f, 72.f)
    };

    if (backButton) {
        backButton->setCenter({cx - (actionBtnSize.x + gap) * 0.5f, h * 0.77f}, actionBtnSize);
    }
    if (saveButton) {
        saveButton->setCenter({cx + (actionBtnSize.x + gap) * 0.5f, h * 0.77f}, actionBtnSize);
    }
}

StateID SettingsState::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Resized>()) {
        layoutUi();
    } else if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2f mousePos = context.window.mapPixelToCoords(moved->position);
        if (resolutionButton) resolutionButton->updateHover(mousePos);
        if (fpsButton) fpsButton->updateHover(mousePos);
        if (fullscreenButton) fullscreenButton->updateHover(mousePos);
        if (saveButton) saveButton->updateHover(mousePos);
        if (backButton) backButton->updateHover(mousePos);
    } else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (pressed->button == sf::Mouse::Button::Left) {
            const sf::Vector2f clickPos = context.window.mapPixelToCoords(pressed->position);
            if (apiHostField && apiHostField->contains(clickPos)) {
                setActiveField(ActiveField::ApiHost);
            } else if (apiPortField && apiPortField->contains(clickPos)) {
                setActiveField(ActiveField::ApiPort);
            } else if (resolutionButton && resolutionButton->contains(clickPos)) {
                setActiveField(ActiveField::None);
                cycleResolution();
            } else if (fpsButton && fpsButton->contains(clickPos)) {
                setActiveField(ActiveField::None);
                cycleFrameLimit();
            } else if (fullscreenButton && fullscreenButton->contains(clickPos)) {
                setActiveField(ActiveField::None);
                toggleFullscreen();
            } else if (saveButton && saveButton->contains(clickPos)) {
                setActiveField(ActiveField::None);
                saveSettings();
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
            setActiveField(activeField == ActiveField::ApiHost ? ActiveField::ApiPort : ActiveField::ApiHost);
        } else if (key->code == sf::Keyboard::Key::Enter) {
            saveSettings();
        }
    } else if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
        if (activeField == ActiveField::ApiHost && apiHostField) {
            clearStatus();
            apiHostField->handleTextEntered(text->unicode, 64);
            caretTimer = 0.f;
            showCaret = true;
            apiHostField->syncDisplayText(showCaret);
        } else if (activeField == ActiveField::ApiPort && apiPortField) {
            const char32_t u = text->unicode;
            if (u == 8 || (u >= '0' && u <= '9')) {
                clearStatus();
                apiPortField->handleTextEntered(u, 5);
                caretTimer = 0.f;
                showCaret = true;
                apiPortField->syncDisplayText(showCaret);
            }
        }
    }

    const StateID next = pendingTransition;
    pendingTransition = StateID::None;
    return next;
}

StateID SettingsState::update(float dt) {
    caretTimer += dt;
    if (caretTimer >= 0.5f) {
        caretTimer = 0.f;
        showCaret = !showCaret;
        if (apiHostField) apiHostField->syncDisplayText(showCaret);
        if (apiPortField) apiPortField->syncDisplayText(showCaret);
    }
    return StateID::None;
}

void SettingsState::render() {
    if (titleText) context.window.draw(*titleText);
    if (apiHostField) apiHostField->draw(context.window);
    if (apiPortField) apiPortField->draw(context.window);
    if (resolutionButton) resolutionButton->draw(context.window);
    if (fpsButton) fpsButton->draw(context.window);
    if (fullscreenButton) fullscreenButton->draw(context.window);
    if (statusText && !statusText->getString().isEmpty()) {
        context.window.draw(*statusText);
    }
    if (backButton) backButton->draw(context.window);
    if (saveButton) saveButton->draw(context.window);
}