//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_CREATEPLAYERSTATE_H
#define HIDEFROMALON_CREATEPLAYERSTATE_H


#include "../../engine/AppContext.h"
#include "../State.h"
#include "../../engine/Ui/UiButton.h"
#include "../../engine/Ui/UiTextField.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <array>
#include <cstddef>
#include <optional>
#include <string>

class CreatePlayerState final : public State {
public:
    explicit CreatePlayerState(AppContext& context);

    StateID handleEvent(const sf::Event& event) override;
    StateID update(float dt) override;
    void render() override;

private:
    enum class ActiveField {
        None,
        Username,
        Password,
        ConfirmPassword
    };

    struct ColorOption {
        std::string name;
        sf::Color color;
        sf::CircleShape swatch;
    };

    void layoutUi();
    void setActiveField(ActiveField field);
    void selectColor(std::size_t index);
    void submitCreatePlayer();

    AppContext& context;
    sf::Font font;
    bool fontLoaded{false};

    ActiveField activeField{ActiveField::Username};
    float caretTimer{0.f};
    bool showCaret{true};

    std::array<ColorOption, 6> colorOptions;
    std::size_t selectedColorIndex{0};
    sf::CircleShape selectionRing;

    std::optional<sf::Text> titleText;
    std::optional<sf::Text> colorLabelText;
    std::optional<sf::Text> statusText;
    std::optional<UiTextField> usernameField;
    std::optional<UiTextField> passwordField;
    std::optional<UiTextField> confirmPasswordField;
    std::optional<UiButton> createButton;
    std::optional<UiButton> backButton;

    StateID pendingTransition{StateID::None};
    bool redirectToMenu{false};
    float redirectTimer{0.0f};
};


#endif //HIDEFROMALON_CREATEPLAYERSTATE_H