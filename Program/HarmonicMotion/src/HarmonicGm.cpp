/** @file "HarmonicGm.cpp" */

#include "HarmonicGm.hpp"

#include "Actors/Pivot.hpp"
#include "Core/GameInstance.hpp"
#include "Debug/Log.hpp"

#include "Actors/Rod.hpp"
#include "Core/InputController.hpp"
#include "Util/GameplayHelper.hpp"

#include <chrono>
#include <algorithm>

#include "UI/StateDisplay.hpp"
#include "UI/UIManager.hpp"

SET_DEFAULT_SUBCLASS(Gamemode, HarmonicGM)

HarmonicGM::HarmonicGM() {
    programState = ProgramState::None;

    bProgramStateLocked = false;
    flashingPivot = nullptr;
    currentResizingRod = nullptr;
}

void HarmonicGM::BeginPlay() {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    flashingPivot = world->SpawnActor<Pivot>();
    flashingPivot->SetVisibility(false);
    flashingPivot->SetTransparency(0.3f);
    flashingPivot->enabled = false;

}


Pivot* HarmonicGM::PlacePivot(const Vector2& worldPos) const {
    if (programState != ProgramState::PlacingPivot) { return nullptr; }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    auto p = world->SpawnActor<Pivot>(worldPos);
    p->hitbox->AddLocalOffset(p->hitbox->Size * Vector2(-.5,.5));

    if (GameplayHelper::GetOverlappingActors(p).size() > 2) {
        world->DestroyActor(p);
        return nullptr;
    }

    flashingPivot->SetVisibility(false);

    return p;
}

Rod* HarmonicGM::PlaceRod(const Vector2& worldPos) const {
    if (programState != ProgramState::PlacingRod) { return nullptr; }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    Pivot* targetPivot = nullptr;

    for (auto* actor : GameplayHelper::GetOverlappingActors(worldPos)) {
        if (actor != flashingPivot && dynamic_cast<Pivot*>(actor)) {
            targetPivot = static_cast<Pivot*>(actor);
            break;
        }
    }

    if (targetPivot == nullptr) {
        return nullptr;
    }

    auto r = world->SpawnActor<Rod>(targetPivot->hitbox->Position);
    r->hitbox->AddLocalOffset(Vector2(0.5 * flashingPivot->hitbox->Size.x , (r->hitbox->Size.y - flashingPivot->hitbox->Size.y) / 2));
    r->Head = targetPivot;

    return r;


}

bool HarmonicGM::ResizeRod(const Vector2& worldPos) {
    if (programState != ProgramState::ResizingRod) { return false; }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    const auto overlaps = GameplayHelper::GetOverlappingActors(worldPos);

    // camera
    if (overlaps.size() > 1) {
        return false;
    }

    currentResizingRod = nullptr;
    return true;

}

bool HarmonicGM::StartResizingRod(Rod* rod) {
    if (programState != ProgramState::ResizingRod) { return false; }
    if (!rod) { return false; }

    currentResizingRod = rod;
    return true;
}


void HarmonicGM::Tick(float dt) {
    Tickable::Tick(dt);

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    switch (programState) {
        case (ProgramState::PlacingPivot): {
            const Vector2 mouseWorldPos = GameplayHelper::CastScreenToWorldVec(
                PotatoEngine::GetInputController()->GetMousePosition(),
                instance->GetPlayerController()->GetCamera()
            );
            flashingPivot->hitbox->Position = mouseWorldPos + flashingPivot->hitbox->Size * Vector2(-.5,.5);

            flashingPivot->SetVisibility(true);
            break;
        }

        case (ProgramState::ResizingRod): {
            const Vector2 mouseWorldPos = GameplayHelper::CastScreenToWorldVec(
                PotatoEngine::GetInputController()->GetMousePosition(),
                instance->GetPlayerController()->GetCamera()
            );

            currentResizingRod->EndPoint = mouseWorldPos;

        }

        default:
            break;
    }


}

ProgramState HarmonicGM::GetProgramState() const {
    return programState;
}

bool HarmonicGM::ChangeProgramState(ProgramState state) {
    if (IsProgramStateLocked()) { return false; }

    programState = state;

    if (state == ProgramState::None) {
        flashingPivot->SetVisibility(false);
    }

    if (auto ui = dynamic_cast<StateDisplay*>(UIManager::Get()->GetUI("StateDisplay"))) {
        ui->UpdateText(GetProgramStatePlainText(programState));
    }

    LOG(LogType::DEBUG, "Changed Program State: {}", GetProgramStatePlainText(state));
    return true;
}

bool HarmonicGM::IsProgramStateLocked() const {
    return bProgramStateLocked;
}

bool HarmonicGM::LockProgramState() {
    if (IsProgramStateLocked()) {
        return false;
    }

    bProgramStateLocked = true;
    return true;
}

void HarmonicGM::UnlockProgramState() {
    bProgramStateLocked = false;
}
