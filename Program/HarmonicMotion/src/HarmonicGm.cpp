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
    flashingPivot = nullptr;
    currentResizingRod = nullptr;
}

void HarmonicGM::BeginPlay() {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    flashingPivot = world->SpawnActor<Pivot>();
    flashingPivot->SetVisibility(false);
    flashingPivot->SetTransparency(0.3f);
    flashingPivot->hitbox->CollisionResponse = CollisionType::None;
    flashingPivot->enabled = false;

    flashingSurfaceBlock = world->SpawnActor<SurfaceBlock>();
    flashingSurfaceBlock->SetVisibility(false);
    flashingSurfaceBlock->simpleColor.A = static_cast<std::uint8_t>(255 * 0.3);
    flashingSurfaceBlock->hitbox->CollisionResponse = CollisionType::Overlap;

}


Pivot* HarmonicGM::PlacePivot(const Vector2& worldPos) const {
    if (programState != ProgramState::PlacingPivot) { return nullptr; }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    auto p = world->SpawnActor<Pivot>(worldPos);
    p->hitbox->AddLocalOffset(p->hitbox->Size * Vector2(-.5,.5));

    if (GameplayHelper::GetOverlappingActors(p).size() > 2) {
        world->DestroyActor(p);
        LOG(LogType::INFO, "Placing pivot failed; pivot destroyed;");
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
        LOG(LogType::INFO, "Rod targeting failed");
        return nullptr;
    }

    auto r = world->SpawnActor<Rod>(targetPivot->hitbox->Position);
    r->hitbox->AddLocalOffset(Vector2(0.5 * flashingPivot->hitbox->Size.x , (r->hitbox->Size.y - flashingPivot->hitbox->Size.y) / 2));
    r->Head = targetPivot;

    return r;


}

SurfaceBlock* HarmonicGM::PlaceSurface(const Vector2& worldPos) const {
    if (programState != ProgramState::PlacingSurface) { return nullptr; }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    auto* block = world->SpawnActor<SurfaceBlock>(worldPos);
    // block->hitbox->AddLocalOffset(block->hitbox->Size * Vector2(-.5,.5));

    // flashing
    auto _ = GameplayHelper::GetOverlappingActors(block, true);
    if (_.size() > 1) {
        world->DestroyActor(block);
        return nullptr;
    }

    flashingSurfaceBlock->SetVisibility(false);

    return block;

}

bool HarmonicGM::ResizeRod(const Vector2& worldPos) {
    if (programState != ProgramState::ResizingRod) { return false; }
    if (!currentResizingRod) { return false; }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    const auto overlaps = GameplayHelper::GetOverlappingActors(currentResizingRod, true);

    // camera
    if (overlaps.size() > 1) {
        LOG(LogType::INFO, "Rod resizing failed");
        return false;
    }

    currentResizingRod->EndPoint = worldPos;
    currentResizingRod = nullptr;
    return true;

}

bool HarmonicGM::StartResizingRod(Rod* rod) {
    if (programState != ProgramState::ResizingRod) { return false; }
    if (!rod) { return false; }

    currentResizingRod = rod;
    return true;
}

bool HarmonicGM::ResizeSurface(const Vector2& worldPos) {
    if (programState != ProgramState::ResizingSurface) { return false; }
    if (!currentResizingSurfaceBlock) { return false; }

    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    const auto overlaps = GameplayHelper::GetOverlappingActors(currentResizingSurfaceBlock, true);

    // camera
    if (overlaps.size() > 1) {
        LOG(LogType::INFO, "Surface resizing failed");
        return false;
    }

    currentResizingSurfaceBlock->ResizeToCorner(worldPos);

    if (currentResizingSurfaceBlock->hitbox->Size.x == 0.f || currentResizingSurfaceBlock->hitbox->Size.y == 0.f) {
        world->DestroyActor(currentResizingSurfaceBlock);
        LOG(LogType::INFO, "Resizing surface caused flat width; surface destroyed");
    }

    currentResizingSurfaceBlock = nullptr;
    return true;

}

bool HarmonicGM::StartResizingSurfaceBlock(SurfaceBlock* surfaceBlock) {
    if (programState != ProgramState::ResizingSurface) { return false; }
    if (!surfaceBlock) { return false; }

    currentResizingSurfaceBlock = surfaceBlock;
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
            flashingPivot->hitbox->Position = mouseWorldPos + flashingPivot->hitbox->Size * Vector2(-.5,.5);
            flashingPivot->SetVisibility(true);

            break;
        }

        case ProgramState::ResizingRod: {
            currentResizingRod->EndPoint = mouseWorldPos;

            break;
        }

        case ProgramState::PlacingSurface: {
            flashingSurfaceBlock->SetCornerPosition(mouseWorldPos);
            flashingSurfaceBlock->SetVisibility(true);

            break;
        }

        case ProgramState::ResizingSurface: {
            currentResizingSurfaceBlock->ResizeToCorner(mouseWorldPos);

            break;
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
