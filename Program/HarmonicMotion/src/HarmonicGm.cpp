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

SET_DEFAULT_SUBCLASS(Gamemode, HarmonicGM)

HarmonicGM::HarmonicGM() {
    programState = ProgramState::None;

    bProgramStateLocked = false;

}

void HarmonicGM::BeginPlay() {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    flashingPivot = world->SpawnActor<Pivot>();
    flashingPivot->SetVisibility(false);
    flashingPivot->SetTransparency(0.3f);
    flashingPivot->enabled = false;
}


bool HarmonicGM::PlacePivot(const Vector2& worldPos) const {

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    auto p = world->SpawnActor<Pivot>(worldPos);
    p->AddLocalOffset(p->GetSize() * Vector2(-.5,.5));

    if (GameplayHelper::GetOverlappingActors(p).size() > 2) {
        world->DestroyActor(p);
        return false;
    }

    flashingPivot->SetVisibility(false);

    return true;
}

bool HarmonicGM::PlaceRod(const Vector2& worldPos) const {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    const auto overlaps = GameplayHelper::GetOverlappingActors(worldPos);

    auto it =  std::ranges::find_if(overlaps, [&worldPos](Actor* actor) -> bool {
        return dynamic_cast<Pivot*>(actor);
    });

    if (it == overlaps.end()) {
        return false;
    }

    auto r = world->SpawnActor<Rod>((*it)->GetPosition());
    r->AddLocalOffset(Vector2(0.5 * flashingPivot->GetSize().x , (r->GetSize().y - flashingPivot->GetSize().y) / 2));
    r->Head = static_cast<Pivot*>(*it);

    return true;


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

    GameInstance* instance = GameInstance::Get();

    switch (programState) {
        case (ProgramState::PlacingPivot): {
            const Vector2 mouseWorldPos = GameplayHelper::CastScreenToWorldVec(
                PotatoEngine::GetInputController()->GetMousePosition(),
                instance->GetPlayerController()->GetCamera()
            );
            flashingPivot->SetPosition(mouseWorldPos + flashingPivot->GetSize() * Vector2(-.5,.5));

            flashingPivot->SetVisibility(true);
            break;
        }


        default:
            break;
    }


}
