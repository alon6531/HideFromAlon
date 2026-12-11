//
// Created by User on 04/12/2026.
//

#ifndef HIDEFROMALON_SETTINGSSTATE_H
#define HIDEFROMALON_SETTINGSSTATE_H


#include "../../engine/AppContext.h"
#include "../State.h"
#include "../../engine/Ui/UiButton.h"
#include "../../engine/Ui/UiTextField.h"
#include <array>
#include <cstddef>
#include <optional>
#include <string>

class SettingsState final : public State {
public:
    explicit SettingsState(AppContext& context);

    StateID handleEvent(const sf::Event& event) override;
    StateID update(float dt) override;
    void render() override;

private:
    enum class ActiveField {
        None,
        ApiHost,
        ApiPort
    };

    void layoutUi();
    void clearStatus();
    void setActiveField(ActiveField field);
    void cycleResolution();
    void cycleFrameLimit();
    void toggleFullscreen();
    void saveSettings();

    AppContext& context;
    sf::Font font;
    bool fontLoaded{false};

    ActiveField activeField{ActiveField::None};
    float caretTimer{0.f};
    bool showCaret{true};

    std::vector<sf::Vector2u> resolutionPresets;
    std::size_t resolutionIndex{0};

    static constexpr std::array<unsigned int, 4> kFramePresets{60, 120, 144, 240};
    std::size_t framePresetIndex{0};
    bool fullscreenDraft{false};

    std::optional<sf::Text> titleText;
    std::optional<sf::Text> statusText;
    std::optional<UiTextField> apiHostField;
    std::optional<UiTextField> apiPortField;
    std::optional<UiButton> resolutionButton;
    std::optional<UiButton> fpsButton;
    std::optional<UiButton> fullscreenButton;
    std::optional<UiButton> saveButton;
    std::optional<UiButton> backButton;

    StateID pendingTransition{StateID::None};
};


#endif //HIDEFROMALON_SETTINGSSTATE_H