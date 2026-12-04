#include "MenuState.h"
#include <SFML/Graphics/View.hpp>
#include <SFML/Network/Http.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Mouse.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <nlohmann/json.hpp>

MenuState::MenuState(AppContext& ctx)
    : State(ctx),
      context(ctx),
      fontLoaded(tryLoadDefaultFont(font)) {
    if (fontLoaded) {
        titleText.emplace(font, "HideFromAlon", 64);
        titleText->setFillColor(sf::Color(245, 248, 255));
        titleText->setStyle(sf::Text::Bold);

        subtitleText.emplace(font, "created by Alon6531", 20);
        subtitleText->setFillColor(sf::Color(160, 175, 200));

        loginButton.emplace(font, "Login", 26);
        createPlayerButton.emplace(font, "Create Player", 26);
        settingsButton.emplace(font, "Settings", 26);

        loadingTitleText.emplace(font, "Connecting to Server...", 32);
        loadingTitleText->setFillColor(sf::Color(240, 245, 255));

        loadingStatusText.emplace(font, "Checking /health endpoint", 18);
        loadingStatusText->setFillColor(sf::Color(155, 175, 205));
    }

    spinnerRing.setPointCount(32);
    spinnerRing.setFillColor(sf::Color::Transparent);
    spinnerRing.setOutlineColor(sf::Color(110, 175, 255));

    layoutUi();
    startHealthCheck();
}

MenuState::~MenuState() {
    stopHealthWorker.store(true);
    healthCv.notify_all();
}

void MenuState::startHealthCheck() {
    const std::string host = context.settings.apiHost;
    const unsigned short port = context.settings.apiPort;

    healthWorker = std::jthread([this, host, port]() {
        sf::Http http("http://" + host, port);
        sf::Http::Request request("/health", sf::Http::Request::Method::Get);

        while (!stopHealthWorker.load()) {
            if (!serverHealthy.load()) {
                healthAttempts.fetch_add(1);
            }

            const sf::Http::Response response = http.sendRequest(request, sf::seconds(1.5f));
            bool isOk = false;

            if (response.getStatus() == sf::Http::Response::Status::Ok) {
                const nlohmann::json data = nlohmann::json::parse(response.getBody(), nullptr, false);
                isOk = data.is_discarded() || data.value("status", "ok") == "ok";
            }

            if (isOk && !serverHealthy.load()) {
                healthAttempts.store(0);
            }
            serverHealthy.store(isOk);

            if (!stopHealthWorker.load()) {
                std::unique_lock<std::mutex> lock(healthMutex);
                healthCv.wait_for(lock, std::chrono::seconds(5), [this]() {
                    return stopHealthWorker.load();
                });
            }
        }
    });
}

void MenuState::layoutUi() {
    const sf::Vector2u winSize = context.window.getSize();
    const float w = static_cast<float>(winSize.x);
    const float h = static_cast<float>(winSize.y);
    const float cx = w * 0.5f;
    const float minDim = std::min(w, h);

    // Keep 1:1 pixel mapping when window is resized
    context.window.setView(sf::View(sf::FloatRect({0.f, 0.f}, {w, h})));

    if (titleText) {
        titleText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.088f, 32.f, 110.f)));
        centerTextOrigin(*titleText);
        titleText->setPosition({cx, h * 0.24f});
    }
    if (subtitleText) {
        subtitleText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.028f, 14.f, 36.f)));
        centerTextOrigin(*subtitleText);
        subtitleText->setPosition({cx, h * 0.33f});
    }

    const sf::Vector2f btnSize{
        std::clamp(w * 0.22f, 200.f, 420.f),
        std::clamp(h * 0.075f, 44.f, 84.f)
    };
    const float btnSpacing = btnSize.y * 1.35f;

    if (loginButton) {
        loginButton->setCenter({cx, h * 0.50f}, btnSize);
    }
    if (createPlayerButton) {
        createPlayerButton->setCenter({cx, h * 0.50f + btnSpacing}, btnSize);
    }
    if (settingsButton) {
        settingsButton->setCenter({cx, h * 0.50f + btnSpacing * 2.f}, btnSize);
    }

    const float radius = std::clamp(minDim * 0.036f, 18.f, 48.f);
    spinnerRing.setRadius(radius);
    spinnerRing.setOrigin({radius, radius});
    spinnerRing.setOutlineThickness(std::max(2.f, radius * 0.15f));
    spinnerRing.setPosition({cx, h * 0.45f});

    if (loadingTitleText) {
        loadingTitleText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.044f, 20.f, 54.f)));
        centerTextOrigin(*loadingTitleText);
        loadingTitleText->setPosition({cx, h * 0.54f});
    }
    if (loadingStatusText) {
        loadingStatusText->setCharacterSize(static_cast<unsigned int>(std::clamp(minDim * 0.025f, 13.f, 32.f)));
        centerTextOrigin(*loadingStatusText);
        loadingStatusText->setPosition({cx, h * 0.60f});
    }
}

StateID MenuState::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Resized>()) {
        layoutUi();
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            pendingTransition = StateID::Quit;
        }
    }

    const bool healthy = serverHealthy.load();

    if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2f mousePos = context.window.mapPixelToCoords(moved->position);
        if (healthy) {
            if (loginButton) loginButton->updateHover(mousePos);
            if (createPlayerButton) createPlayerButton->updateHover(mousePos);
        }
        if (settingsButton) settingsButton->updateHover(mousePos);
    } else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (pressed->button == sf::Mouse::Button::Left) {
            const sf::Vector2f clickPos = context.window.mapPixelToCoords(pressed->position);
            if (healthy && loginButton && loginButton->contains(clickPos)) {
                pendingTransition = StateID::Login;
            } else if (healthy && createPlayerButton && createPlayerButton->contains(clickPos)) {
                pendingTransition = StateID::CreatePlayer;
            } else if (settingsButton && settingsButton->contains(clickPos)) {
                pendingTransition = StateID::Settings;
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
        if (settingsButton) settingsButton->draw(context.window);
        return;
    }

    if (subtitleText) context.window.draw(*subtitleText);
    if (loginButton) loginButton->draw(context.window);
    if (createPlayerButton) createPlayerButton->draw(context.window);
    if (settingsButton) settingsButton->draw(context.window);
}