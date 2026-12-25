/** @file "HarmonicGm.cpp" */

#include "HarmonicGm.hpp"

#include "Actors/Pivot.hpp"
#include "Actors/SurfaceBlock.hpp"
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
    currentResizingObject = nullptr;

    flashingObject = nullptr;
}


void HarmonicGM::BeginPlay() {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    GenerateFlashingActors();

}

template<typename T>
T* HarmonicGM::PlaceObject(const Vector2& worldPos) const {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    T* obj = world->SpawnActor<T>(worldPos);

    if constexpr (!std::is_same_v<T, SurfaceBlock>) {
        obj->hitbox->AddLocalOffset(obj->hitbox->Size * Vector2(-.5,.5));
    }

    if constexpr (std::is_same_v<T, Rod>) {
        Pivot* targetPivot = nullptr;

        for (auto* actor : GameplayHelper::GetOverlappingActors(worldPos, true)) {
            if (auto* currentTarget = dynamic_cast<Pivot*>(actor)) {
                targetPivot = currentTarget;
                break;
            }
        }

        if (targetPivot == nullptr) {
            LOG(LogType::INFO, "Rod targeting failed");
            world->DestroyActor(obj);
            return nullptr;
        }

        obj->hitbox->Position = targetPivot->hitbox->Position + Vector2(0.5 * targetPivot->hitbox->Size.x , (obj->hitbox->Size.y - targetPivot->hitbox->Size.y) / 2);
        static_cast<Rod*>(obj)->Head = targetPivot;
    } else {

        // checks for overlap collisions; flashing actors should be set to None collision
        const auto& overlaps = GameplayHelper::GetOverlappingActors(obj, true);
        if (!overlaps.empty()) {
            world->DestroyActor(obj);
            LOG(LogType::INFO, "Placing object failed; object destroyed;");
            return nullptr;
        }

    }

    flashingObject->SetVisibility(false);
    return obj;

}

template<typename T>
bool HarmonicGM::ResizeObject(const Vector2& worldPos) {

    auto* resizingObj = dynamic_cast<T*>(currentResizingObject);
    if (!resizingObj) {
        LOG(LogType::WARNING, "Resize called while mismatched or no object resizing");
        return false;
    }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    // todo: make sure rod resizing works after rotation physics update
    if constexpr (std::is_same_v<T, Rod>) {
        const auto overlaps = GameplayHelper::GetOverlappingActors(resizingObj, true);
        if (overlaps.size() == 1 && overlaps[0] != resizingObj->Head) {
            LOG(LogType::INFO, "Resizing rod failed");
            return false;
        }
    } else {
        const auto overlaps = GameplayHelper::GetOverlappingActors(resizingObj, true);
        if (!overlaps.empty()) {
            LOG(LogType::INFO, "Resizing object failed");
            return false;
        }
    }

    if constexpr (std::is_same_v<T, Rod>) {
        resizingObj->EndPoint = worldPos;
    } else if constexpr (std::is_same_v<T, SurfaceBlock>) {

        resizingObj->ResizeToCorner(worldPos);

        if (resizingObj->hitbox->Size.x == 0.f || resizingObj->hitbox->Size.y == 0.f) {
            LOG(LogType::INFO, "Resizing surface caused flat width; failed");
            return false;
        }

    }

    currentResizingObject = nullptr;
    return true;

}

template<typename T>
bool HarmonicGM::StartResizingObject(T* obj) {
    if (!obj) { return false; }

    currentResizingObject = obj;
    return true;
}

void HarmonicGM::Tick(float dt) {
    Tickable::Tick(dt);

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    const Vector2 mouseWorldPos = GameplayHelper::CastScreenToWorldVec(
        PotatoEngine::GetInputController()->GetMousePosition(),
        instance->GetPlayerController()->GetCamera()
    );

    switch (programState) {
        case ProgramState::PlacingPivot: {
            auto* flashingPivot = GetFlashingObject<Pivot>();

            flashingPivot->hitbox->Position = mouseWorldPos + flashingPivot->hitbox->Size * Vector2(-.5,.5);
            flashingPivot->SetVisibility(true);
            flashingObject = flashingPivot;

            break;
        }
        case ProgramState::PlacingRod: {
            break;
        }
        case ProgramState::PlacingSurface: {
            auto* flashingSurfaceBlock = GetFlashingObject<SurfaceBlock>();

            flashingSurfaceBlock->SetCornerPosition(mouseWorldPos);
            flashingSurfaceBlock->SetVisibility(true);
            flashingObject = flashingSurfaceBlock;

            break;
        }

        case ProgramState::ResizingRod: {

            if (auto* rod = dynamic_cast<Rod*>(currentResizingObject)) {
                rod->EndPoint = mouseWorldPos;
            }

            break;
        }
        case ProgramState::ResizingSurface: {

            if (auto* surface = dynamic_cast<SurfaceBlock*>(currentResizingObject)) {
                surface->ResizeToCorner(mouseWorldPos);
            }

            break;
        }

        default:
            break;
    }


}

#pragma region Program States

ProgramState HarmonicGM::GetProgramState() const {
    return programState;
}

bool HarmonicGM::ChangeProgramState(ProgramState state) {
    if (IsProgramStateLocked()) { return false; }

    programState = state;

    if (auto ui = dynamic_cast<StateDisplay*>(UIManager::Get()->GetUI("StateDisplay"))) {
        ui->UpdateText(GetProgramStatePlainText(programState));
    }

    LOG(LogType::INFO, "Changed Program State: {}", GetProgramStatePlainText(state));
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

#pragma endregion Program States


void HarmonicGM::GenerateFlashingActors() {

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    auto* flashingPivot = world->SpawnActor<Pivot>();
    flashingPivot->SetVisibility(false);
    flashingPivot->SetTransparency(0.3f);
    flashingPivot->hitbox->CollisionResponse = CollisionType::None;
    flashingPivot->enabled = false;

    auto* flashingSurfaceBlock = world->SpawnActor<SurfaceBlock>();
    flashingSurfaceBlock->SetVisibility(false);
    flashingSurfaceBlock->simpleColor.A = static_cast<std::uint8_t>(255 * 0.3);
    flashingSurfaceBlock->hitbox->CollisionResponse = CollisionType::None;

    flashingActors = {
        {typeid(Pivot), flashingPivot},
        {typeid(SurfaceBlock), flashingSurfaceBlock}
    };
}

#pragma region Template Explicit Instantiators

#define inst(type) \
    template type* HarmonicGM::PlaceObject(const Vector2& worldPos) const;

    inst(Pivot)
    inst(Rod)
    inst(SurfaceBlock)
#undef inst
#define inst(type) \
    template bool HarmonicGM::ResizeObject<type>(const Vector2& worldPos);

    inst(Rod)
    inst(SurfaceBlock)
#undef inst
#define inst(type) \
    template bool HarmonicGM::StartResizingObject(type* obj);

    inst(Rod)
    inst(SurfaceBlock)
#undef inst

#pragma endregion Template Explicit Instantiators