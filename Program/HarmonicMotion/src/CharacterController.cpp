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

}

void CharacterController::BeginPlay() {

}

void CharacterController::Tick(float dt) {
    PlayerController::Tick(dt);
}

void CharacterController::MouseClicked() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    switch (gm->GetProgramState()) {
        case ProgramState::PlacingPivot: {
            const Vector2 mousePos = PotatoEngine::GetInputController()->GetMousePosition();
            const Vector2 worldPos = GameplayHelper::CastScreenToWorldVec(mousePos, GetCamera());

            gm->PlacePivot(worldPos);
            gm->UnlockProgramState();
            gm->ChangeProgramState(ProgramState::None);

            break;
        }

        default:
            break;
    }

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


void CharacterController::SetupInputBindings() {
    PlayerController::SetupInputBindings();

    auto InputController = PotatoEngine::GetInputController();

    InputController->RegisterInputBinding({
        InputBinding(Keycode::Mouse1, InputType::Impulse, "click", this, &CharacterController::MouseClicked),
        InputBinding(Keycode::A, InputType::Impulse, "enterPivotPlaceMode", this, &CharacterController::TogglePivotPlaceMode)
    });

}
