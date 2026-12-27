/** @file "CharacterController.cpp" */

#include "CharacterController.hpp"

#include "HarmonicGm.hpp"

#include "Actors/Pivot.hpp"
#include "Actors/Rod.hpp"
#include "Actors/SurfaceBlock.hpp"
#include "Actors/BlockMass.hpp"

#include "Core/GameInstance.hpp"
#include "Core/Input.hpp"
#include "Core/InputBinding.hpp"
#include "Core/InputController.hpp"
#include "Core/PotatoEngine.hpp"
#include "UI/KeybindsDisplay.hpp"
#include "UI/SelectionInfo.hpp"
#include "UI/UIManager.hpp"
#include "Util/GameplayHelper.hpp"
#include "Util/UIVector.hpp"

SET_DEFAULT_SUBCLASS(PlayerController, CharacterController)

CharacterController::CharacterController() {

    CameraFollowsPlayer = true;
    moveSpeed = 3.f;

    zoomSpeed = 0.1f;

    Keybindings = {
        {"moveUp", {Keycode::ArrowUp, InputType::Ongoing, &CharacterController::MoveUp}},
        {"moveDown", {Keycode::ArrowDown, InputType::Ongoing, &CharacterController::MoveDown}},
        {"moveLeft", {Keycode::ArrowLeft, InputType::Ongoing, &CharacterController::MoveLeft}},
        {"moveRight", {Keycode::ArrowRight, InputType::Ongoing, &CharacterController::MoveRight}},
        {"", {}},
        {"zoomIn", {Keycode::RBracket, InputType::Impulse, &CharacterController::ZoomIn}},
        {"zoomOut", {Keycode::LBracket, InputType::Impulse, &CharacterController::ZoomOut}},
        {"", {}},
        {"click", {Keycode::Mouse1, InputType::Impulse, &CharacterController::MouseClicked}},
        {"toggleKeybinds", {Keycode::K, InputType::Impulse, &CharacterController::ToggleKeybindsVisibility}},
        {"", {}},
        {"togglePivotPlaceMode", {Keycode::A, InputType::Impulse, &CharacterController::TogglePivotPlaceMode}},
        {"toggleRodPlaceMode", {Keycode::R, InputType::Impulse, &CharacterController::ToggleRodPlaceMode}},
        {"toggleSurfacePlaceMode", {Keycode::B, InputType::Impulse, &CharacterController::ToggleSurfacePlaceMode}},
        {"", {}},
        {"deleteSelected", {Keycode::X, InputType::Impulse, &CharacterController::DeleteSelected}},
        {"", {}},
        {"toggleSelectionInfo", {Keycode::I, InputType::Impulse, &CharacterController::ToggleSelectionInfoVisibility}}
    };

}

void CharacterController::BeginPlay() {
}

void CharacterController::Tick(float dt) {
    PlayerController::Tick(dt);

    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    const auto& state = gm->GetProgramState();

    if (state == ProgramState::None) {
        CheckHover();
    }

}

void CharacterController::CheckHover() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    const Vector2 mousePos = PotatoEngine::GetInputController()->GetMousePosition();
    const Vector2 worldPos = GameplayHelper::CastScreenToWorldVec(mousePos, GetCamera());

    const auto& overlaps = GameplayHelper::GetOverlappingActors(worldPos, true);
    if (overlaps.empty()) {
        gm->ShowOverlay(nullptr);
        return;
    }

    gm->ShowOverlay(overlaps[0], false);

}

void CharacterController::TogglePivotPlaceMode() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    if (gm->GetProgramState() == ProgramState::PlacingPivot) {
        gm->UnlockProgramState();
        gm->ChangeProgramState(ProgramState::None);
        gm->HideFlashingObject();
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
        gm->HideFlashingObject();

        return;
    }

    if (gm->IsProgramStateLocked()) { return; }

    gm->ChangeProgramState(ProgramState::PlacingRod);
    gm->LockProgramState();
}

void CharacterController::ToggleSurfacePlaceMode() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    if (gm->GetProgramState() == ProgramState::PlacingSurface) {
        gm->UnlockProgramState();
        gm->ChangeProgramState(ProgramState::None);
        gm->HideFlashingObject();

        return;
    }

    if (gm->IsProgramStateLocked()) { return; }

    gm->ChangeProgramState(ProgramState::PlacingSurface);
    gm->LockProgramState();

}

void CharacterController::DeleteSelected() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    if (gm->GetProgramState() != ProgramState::ObjectSelected) { return; }

    if (gm->DeleteSelectedObject()) {
        gm->UnlockProgramState();
        gm->ChangeProgramState(ProgramState::None);

        if (auto* info = dynamic_cast<SelectionInfo*>(UIManager::Get()->GetUI("SelectionInfo"))) {
            info->ChangeSelection(nullptr);
        }
    }
}

void CharacterController::MouseClicked() {
    GameInstance* instance = GameInstance::Get();
    auto* gm = dynamic_cast<HarmonicGM*>(instance->GetGamemode());

    const Vector2 mousePos = PotatoEngine::GetInputController()->GetMousePosition();
    const Vector2 worldPos = GameplayHelper::CastScreenToWorldVec(mousePos, GetCamera());

    switch (gm->GetProgramState()) {
        case ProgramState::PlacingPivot: {

            if (auto* pivot = gm->PlaceObject<Pivot>(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::None);
            }

            break;
        }
        case ProgramState::PlacingRod: {

            if (auto* rod = gm->PlaceObject<Rod>(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::ResizingRod);
                gm->LockProgramState();

                gm->StartResizingObject(rod);
            }

            break;
        }
        case ProgramState::PlacingSurface: {
            if (auto* block = gm->PlaceObject<SurfaceBlock>(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::ResizingSurface);
                gm->LockProgramState();

                gm->StartResizingObject(block);
            }

            break;
        }

        case ProgramState::ResizingRod: {
            if (gm->ResizeObject<Rod>(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::None);
            }

            break;
        }
        case ProgramState::ResizingSurface: {
            if (gm->ResizeObject<SurfaceBlock>(worldPos)) {
                gm->UnlockProgramState();
                gm->ChangeProgramState(ProgramState::None);
            }

            break;
        }

        case ProgramState::ObjectSelected: {
            gm->SelectObject(nullptr);
            gm->UnlockProgramState();
            gm->ChangeProgramState(ProgramState::None);

            if (auto* info = dynamic_cast<SelectionInfo*>(UIManager::Get()->GetUI("SelectionInfo"))) {
                info->ChangeSelection(nullptr);
            }

            break;
        }

        case ProgramState::None: {

            const auto& overlaps = GameplayHelper::GetOverlappingActors(worldPos, true);
            if (overlaps.empty()) { break; }

            auto& actor = overlaps[0];

            if (gm->SelectObject(actor)) {
                gm->ChangeProgramState(ProgramState::ObjectSelected);

                if (auto* info = dynamic_cast<SelectionInfo*>(UIManager::Get()->GetUI("SelectionInfo"))) {
                    info->ChangeSelection(actor);
                }
            }

            break;
        }

        default:
            break;
    }

}

void CharacterController::ToggleKeybindsVisibility() {
    if (auto ui = UIManager::Get()->GetUI("KeybindsDisplay")) {
        ui->ToggleVisibility();
    }
}

void CharacterController::ToggleSelectionInfoVisibility() {
    if (auto ui = UIManager::Get()->GetUI("SelectionInfo")) {
        ui->ToggleVisibility();
    }
}

void CharacterController::SetupInputBindings() {
    PlayerController::SetupInputBindings();

    auto InputController = PotatoEngine::GetInputController();

    for (const auto& [name, info] : Keybindings) {
        InputController->RegisterInputBinding(InputBinding(
            std::get<0>(info),
            std::get<1>(info),
            std::string(name),
            this,
            std::get<2>(info)
        ));

    }

}

const BindingsT& CharacterController::GetKeybindMap() const {
    return Keybindings;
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
