/** @file "CharacterController.hpp" */
#pragma once

#include <unordered_map>
#include <string_view>
#include <tuple>

#include "Game/PlayerController.hpp"


enum class InputType;
enum class Keycode;

class CharacterController;

using BindingsT = std::vector<std::pair<std::string_view, std::tuple<Keycode, InputType, void(CharacterController::*)()>>>;

class CharacterController : public PlayerController
{
public:

    CharacterController();

    void BeginPlay() override;
    void SetupInputBindings() override;

    const BindingsT& GetKeybindMap() const;

protected:
    void Tick(float dt) override;

private:
    BindingsT Keybindings;

    float moveSpeed;
    float zoomSpeed;

    void CheckHover();

    void TogglePivotPlaceMode();
    void ToggleRodPlaceMode();
    void ToggleSurfacePlaceMode();

    void DeleteSelected();

    void MoveUp();
    void MoveDown();
    void MoveLeft();
    void MoveRight();
    void ZoomIn();
    void ZoomOut();

    void MouseClicked();

    void ToggleKeybindsVisibility();
    void ToggleSelectionInfoVisibility();
};
