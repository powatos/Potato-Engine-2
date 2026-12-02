
#include <Core/PotatoEngine.hpp>
#include <Core/GameInstance.hpp>
#include <Core/InputController.hpp>

#include "CharacterController.hpp"

SET_DEFAULT_SUBCLASS(PlayerController, CharacterController)

CharacterController::CharacterController() {
    CameraFollowsPlayer = true;
}

void CharacterController::SetupInputBindings() {
    PlayerController::SetupInputBindings();

    auto InputController = PotatoEngine::GetInputController();

    InputController->RegisterInputBinding({
        InputBinding(Keycode::MouseScrollDown, InputType::Impulse, "zoomOut", this, &CharacterController::zoomOut),
        InputBinding(Keycode::MouseScrollUp, InputType::Impulse, "zoomIn", this, &CharacterController::zoomIn)
    });

}

void CharacterController::zoomOut() {
    GetCamera()->SetZoom( GetCamera()->GetZoom() - 0.05f );
}

void CharacterController::zoomIn() {
    GetCamera()->SetZoom( GetCamera()->GetZoom() + 0.05f );
}


