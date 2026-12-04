#include "MenuState.h"
#include <SFML/Network/Http.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <nlohmann/json.hpp>

namespace {
bool tryLoadDefaultFont(sf::Font& outFont) {
    const std::array<std::string, 4> candidates = {
        "assets/fonts/font.ttf",
        "src/Client/assets/fonts/font.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    bool loaded = false;
    for (const auto& path : candidates) {
        if (!loaded && std::filesystem::exists(path)) {
            loaded = outFont.openFromFile(path);
        }
    }
    return loaded;
}

void centerTextOrigin(sf::Text& text) {
    const sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({
        bounds.position.x + bounds.size.x * 0.5f,
        bounds.position.y + bounds.size.y * 0.5f
    });
}
} // namespace

MenuState::UiButton::UiButton(const sf::Font& f, const std::string& text, unsigned int charSize)
    : label(f, text, charSize) {
    box.setFillColor(sf::Color(44, 52, 68));
    box.setOutlineThickness(2.f);
    box.setOutlineColor(sf::Color(92, 114, 150));
    label.setFillColor(sf::Color(240, 244, 250));
}

void MenuState::UiButton::setCenter(sf::Vector2f center, sf::Vector2f size) {
    box.setSize(size);
    box.setOrigin(size * 0.5f);
    box.setPosition(center);

    centerTextOrigin(label);
    label.setPosition(center);
}

void MenuState::UiButton::updateHover(sf::Vector2f mousePos) {
    hovered = contains(mousePos);
    if (hovered) {
        box.setFillColor(sf::Color(66, 82, 110));
        box.setOutlineColor(sf::Color(140, 185, 255));
    } else {
        box.setFillColor(sf::Color(44, 52, 68));
        box.setOutlineColor(sf::Color(92, 114, 150));
    }
}

bool MenuState::UiButton::contains(sf::Vector2f point) const {
    return box.getGlobalBounds().contains(point);
}

void MenuState::UiButton::draw(sf::RenderTarget& target) const {
    target.draw(box);
    target.draw(label);
}

MenuState::MenuState(AppContext& ctx)
    : State(ctx),
      context(ctx),
      fontLoaded(tryLoadDefaultFont(font)) {
    if (fontLoaded) {
        titleText.emplace(font, "HideFromAlon", 64);
        titleText->setFillColor(sf::Color(245, 248, 255));
        titleText->setStyle(sf::Text::Bold);

        subtitleText.emplace(font, "Player: " + context.settings.playerName, 20);
        subtitleText->setFillColor(sf::Color(160, 175, 200));

        startButton.emplace(font, "Start", 28);

        loadingTitleText.emplace(font, "Connecting to Server...", 32);
        loadingTitleText->setFillColor(sf::Color(240, 245, 255));

        loadingStatusText.emplace(font, "Checking /health endpoint", 18);
        loadingStatusText->setFillColor(sf::Color(155, 175, 205));
    }

    spinnerRing.setRadius(26.f);
    spinnerRing.setPointCount(32);
    spinnerRing.setOrigin({26.f, 26.f});
    spinnerRing.setFillColor(sf::Color::Transparent);
    spinnerRing.setOutlineThickness(4.f);
    spinnerRing.setOutlineColor(sf::Color(110, 175, 255));

    layoutUi();
    startHealthCheck();
}

MenuState::~MenuState() {
    stopHealthWorker.store(true);
}

void MenuState::startHealthCheck() {
    const std::string host = context.settings.apiHost;
    const unsigned short port = context.settings.apiPort;

    healthWorker = std::jthread([this, host, port]() {
        sf::Http http("http://" + host, port);
        sf::Http::Request request("/health", sf::Http::Request::Method::Get);

        while (!stopHealthWorker.load() && !serverHealthy.load()) {
            healthAttempts.fetch_add(1);
            const sf::Http::Response response = http.sendRequest(request, sf::seconds(1.5f));

            if (response.getStatus() == sf::Http::Response::Status::Ok) {
                const nlohmann::json data = nlohmann::json::parse(response.getBody(), nullptr, false);
                const bool isOk = data.is_discarded() || data.value("status", "ok") == "ok";
                if (isOk) {
                    serverHealthy.store(true);
                }
            }

            if (!stopHealthWorker.load() && !serverHealthy.load()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
            }
        }
    });
}

void MenuState::layoutUi() {
    const sf::Vector2u winSize = context.window.getSize();
    const float cx = static_cast<float>(winSize.x) * 0.5f;
    const float cy = static_cast<float>(winSize.y) * 0.5f;

    if (titleText) {
        centerTextOrigin(*titleText);
        titleText->setPosition({cx, cy - 150.f});
    }
    if (subtitleText) {
        centerTextOrigin(*subtitleText);
        subtitleText->setPosition({cx, cy - 95.f});
    }
    if (startButton) {
        startButton->setCenter({cx, cy + 10.f}, {260.f, 58.f});
    }

    spinnerRing.setPosition({cx, cy - 15.f});
    if (loadingTitleText) {
        centerTextOrigin(*loadingTitleText);
        loadingTitleText->setPosition({cx, cy + 45.f});
    }
    if (loadingStatusText) {
        centerTextOrigin(*loadingStatusText);
        loadingStatusText->setPosition({cx, cy + 85.f});
    }
}

StateID MenuState::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Resized>()) {
        layoutUi();
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            pendingTransition = StateID::Quit;
        } else if (serverHealthy.load() && key->code == sf::Keyboard::Key::Enter) {
            pendingTransition = StateID::Game;
        }
    }

    if (serverHealthy.load()) {
        if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
            const sf::Vector2f mousePos = context.window.mapPixelToCoords(moved->position);
            if (startButton) startButton->updateHover(mousePos);
        } else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (pressed->button == sf::Mouse::Button::Left) {
                const sf::Vector2f clickPos = context.window.mapPixelToCoords(pressed->position);
                if (startButton && startButton->contains(clickPos)) {
                    pendingTransition = StateID::Game;
                }
            }
        }
    }

    const StateID next = pendingTransition;
    pendingTransition = StateID::None;
    return next;
}

StateID MenuState::update(float dt) {
    if (!serverHealthy.load()) {
        loadingTimer += dt;
        const float pulse = 0.85f + 0.15f * std::sin(loadingTimer * 6.f);
        spinnerRing.setScale({pulse, pulse});

        if (loadingStatusText) {
            const int dots = static_cast<int>(loadingTimer * 2.5f) % 4;
            const std::string dotStr(dots, '.');
            loadingStatusText->setString(
                "Checking http://" + context.settings.apiHost + ":" +
                std::to_string(context.settings.apiPort) + "/health (attempt " +
                std::to_string(healthAttempts.load()) + ")" + dotStr
            );
            centerTextOrigin(*loadingStatusText);
        }
    }
    return StateID::None;
}

void MenuState::render() {
    if (titleText) context.window.draw(*titleText);

    if (!serverHealthy.load()) {
        context.window.draw(spinnerRing);
        if (loadingTitleText) context.window.draw(*loadingTitleText);
        if (loadingStatusText) context.window.draw(*loadingStatusText);
        return;
    }

    if (subtitleText) context.window.draw(*subtitleText);
    if (startButton) startButton->draw(context.window);
}