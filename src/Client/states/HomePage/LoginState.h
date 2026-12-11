//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_LOGINSTATE_H
#define HIDEFROMALON_LOGINSTATE_H


#include "../../engine/AppContext.h"
#include "../State.h"
#include "../../engine/Ui/UiButton.h"
#include "../../engine/Ui/UiTextField.h"
#include <optional>

class LoginState final : public State {
public:
    explicit LoginState(AppContext& context);

    StateID handleEvent(const sf::Event& event) override;
    StateID update(float dt) override;
    void render() override;

private:
    enum class ActiveField {
        None,
        Username,
        Password
    };

    void layoutUi();
    void setActiveField(ActiveField field);
    void submitLogin();

    AppContext& context;
    sf::Font font;
    bool fontLoaded{false};

    ActiveField activeField{ActiveField::Username};
    float caretTimer{0.f};
    bool showCaret{true};

    std::optional<sf::Text> titleText;
    std::optional<sf::Text> statusText;
    std::optional<UiTextField> usernameField;
    std::optional<UiTextField> passwordField;
    std::optional<UiButton> submitButton;
    std::optional<UiButton> backButton;

    StateID pendingTransition{StateID::None};
};

#endif //HIDEFROMALON_LOGINSTATE_H