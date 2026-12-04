/** @file "HarmonicGm.cpp" */

#include "HarmonicGm.hpp"

#include "Actors/Pivot.hpp"
#include "Core/GameInstance.hpp"
#include "Debug/Log.hpp"

#include <chrono>

#include "Core/InputController.hpp"
#include "Util/GameplayHelper.hpp"

SET_DEFAULT_SUBCLASS(Gamemode, HarmonicGM)

HarmonicGM::HarmonicGM() {
    programState = ProgramState::None;

    bProgramStateLocked = false;

    flashingPivotDelayMS = 500;
    lastFlashTime = 0;
}

void HarmonicGM::BeginPlay() {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    flashingPivot = world->SpawnActor<Pivot>();
    flashingPivot->SetVisibility(false);
    flashingPivot->SetTransparency(0.3f);
    flashingPivot->enabled = false;
}


void HarmonicGM::PlacePivot(const Vector2& worldPos) const {

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    auto p = world->SpawnActor<Pivot>(worldPos);
    p->AddLocalOffset(p->GetSize() * Vector2(-.5,.5));

    flashingPivot->SetVisibility(false);
}

ProgramState HarmonicGM::GetProgramState() const {
    return programState;
}

bool HarmonicGM::ChangeProgramState(ProgramState state) {
    if (IsProgramStateLocked()) { return false; }

    programState = state;
    LOG(LogType::DEBUG, "Changed Program State: {}", static_cast<uint16_t>(state));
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

void HarmonicGM::Tick(float dt) {
    Tickable::Tick(dt);

    switch (programState) {
        case (ProgramState::PlacingPivot): {
            doFlashPivot();
            break;
        }


        default:
            break;
    }


}

void HarmonicGM::doFlashPivot() {
    GameInstance* instance = GameInstance::Get();



    const uint64_t nowMS = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
    if (nowMS - lastFlashTime > flashingPivotDelayMS) {
        lastFlashTime = nowMS;


        if (flashingPivot->isVisible()) {
            flashingPivot->SetVisibility(false);
            return;
        }

        flashingPivot->SetVisibility(true);
    }

    if (flashingPivot->isVisible()) {

        const Vector2 mouseWorldPos = GameplayHelper::CastScreenToWorldVec(
            PotatoEngine::GetInputController()->GetMousePosition(),
            instance->GetPlayerController()->GetCamera()
        );

        flashingPivot->SetPosition(mouseWorldPos + flashingPivot->GetSize() * Vector2(-.5,.5));

    }

}
