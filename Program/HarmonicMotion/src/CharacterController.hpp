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

    void MouseClicked();
    void TogglePivotPlaceMode();

};
