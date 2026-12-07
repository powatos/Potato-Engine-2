/** @file "CharacterController.hpp" */
#pragma once

#include "Game/PlayerController.hpp"

class CharacterController : public PlayerController
{
public:

    CharacterController();

    void BeginPlay() override;
    void SetupInputBindings() override;

protected:
    void Tick(float dt) override;

private:
    float moveSpeed;
    float zoomSpeed;

    void TogglePivotPlaceMode();
    void ToggleRodPlaceMode();

    void MoveUp();
    void MoveDown();
    void MoveLeft();
    void MoveRight();
    void ZoomIn();
    void ZoomOut();

    void MouseClicked();
};
