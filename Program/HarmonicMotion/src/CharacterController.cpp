/** @file "CharacterController.cpp" */

#include "CharacterController.hpp"

#include "HarmonicGm.hpp"
#include "Actors/Pivot.hpp"
#include "Core/GameInstance.hpp"
#include "Core/Input.hpp"
#include "Core/InputBinding.hpp"
#include "Core/InputController.hpp"
#include "Core/PotatoEngine.hpp"
#include "Util/GameplayHelper.hpp"
#include "Util/UIVector.hpp"

SET_DEFAULT_SUBCLASS(PlayerController, CharacterController)

CharacterController::CharacterController() {

    CameraFollowsPlayer = true;
    moveSpeed = 3.f;

    zoomSpeed = 0.1f;

}

void CharacterController::BeginPlay() {
}

void CharacterController::Tick(float dt) {
    PlayerController::Tick(dt);
}

void CharacterController::TogglePivotPlaceMode() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    if (gm->GetProgramState() == ProgramState::PlacingPivot) {
        gm->UnlockProgramState();
        gm->ChangeProgramState(ProgramState::None);
        return;
    }

    if (gm->IsProgramStateLocked()) { return; }

    gm->ChangeProgramState(ProgramState::PlacingPivot);
    gm->LockProgramState();

}

void CharacterController::ToggleRodPlaceMode() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    if (gm->GetProgramState() == ProgramState::PlacingRod) {
        gm->UnlockProgramState();
        gm->ChangeProgramState(ProgramState::None);
        return;
    }

    if (gm->IsProgramStateLocked()) { return; }

    gm->ChangeProgramState(ProgramState::PlacingRod);
    gm->LockProgramState();
}

void CharacterController::MouseClicked() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    const Vector2 mousePos = PotatoEngine::GetInputController()->GetMousePosition();
    const Vector2 worldPos = GameplayHelper::CastScreenToWorldVec(mousePos, GetCamera());

    switch (gm->GetProgramState()) {
        case ProgramState::PlacingPivot: {

            if (auto* pivot = gm->PlacePivot(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::None);
            }

            break;
        }

        case ProgramState::PlacingRod: {

            if (auto* rod = gm->PlaceRod(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::ResizingRod);
                gm->LockProgramState();

                gm->StartResizingRod(rod);
            }

            break;
        }

        case ProgramState::ResizingRod: {
            if (gm->ResizeRod(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::None);
            }

            break;
        }

        default:
            break;
    }

}

void CharacterController::SetupInputBindings() {
    PlayerController::SetupInputBindings();

    auto InputController = PotatoEngine::GetInputController();

    InputController->RegisterInputBinding({
        InputBinding(Keycode::ArrowUp, InputType::Ongoing, "MoveUp", this, &CharacterController::MoveUp),
        InputBinding(Keycode::ArrowDown, InputType::Ongoing, "MoveDown", this, &CharacterController::MoveDown),
        InputBinding(Keycode::ArrowLeft, InputType::Ongoing, "MoveLeft", this, &CharacterController::MoveLeft),
        InputBinding(Keycode::ArrowRight, InputType::Ongoing, "MoveRight", this, &CharacterController::MoveRight),

        InputBinding(Keycode::RBracket, InputType::Impulse, "ZoomIn", this, &CharacterController::ZoomIn),
        InputBinding(Keycode::LBracket, InputType::Impulse, "ZoomOut", this, &CharacterController::ZoomOut),

        InputBinding(Keycode::Mouse1, InputType::Impulse, "click", this, &CharacterController::MouseClicked),

        InputBinding(Keycode::A, InputType::Impulse, "enterPivotPlaceMode", this, &CharacterController::TogglePivotPlaceMode),
        InputBinding(Keycode::R, InputType::Impulse, "enterRodPlaceMode", this, &CharacterController::ToggleRodPlaceMode)
    });

}


void CharacterController::MoveUp() {
    GetPlayer()->hitbox->AddLocalOffset(Vector2::Up() * moveSpeed);
}
void CharacterController::MoveDown() {
    GetPlayer()->hitbox->AddLocalOffset(-Vector2::Up() * moveSpeed);
}
void CharacterController::MoveLeft() {
    GetPlayer()->hitbox->AddLocalOffset(-Vector2::Right() * moveSpeed);
}
void CharacterController::MoveRight() {
    GetPlayer()->hitbox->AddLocalOffset(Vector2::Right() * moveSpeed);
}

void CharacterController::ZoomIn() {
    GetCamera()->SetZoom( GetCamera()->GetZoom() + zoomSpeed );
}
void CharacterController::ZoomOut() {
    GetCamera()->SetZoom( GetCamera()->GetZoom() - zoomSpeed );
}


