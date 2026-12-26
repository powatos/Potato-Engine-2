/** @file "HarmonicGm.cpp" */

#include "HarmonicGm.hpp"

#include "Actors/Pivot.hpp"
#include "Actors/SurfaceBlock.hpp"
#include "Core/GameInstance.hpp"
#include "Debug/Log.hpp"

#include "Actors/Rod.hpp"
#include "Core/InputController.hpp"
#include "Util/GameplayHelper.hpp"

#include "UI/StateDisplay.hpp"
#include "UI/UIManager.hpp"

SET_DEFAULT_SUBCLASS(Gamemode, HarmonicGM)

namespace
{
    Actor* GetSelectedActor(ObjectVariant obj) {
        return std::visit([](auto concreteActor) -> Actor* {
            if constexpr (std::is_same_v<decltype(concreteActor), std::monostate>) {
                return nullptr;
            } else {
                return concreteActor;
            }
        }, obj);
    }
}

HarmonicGM::HarmonicGM() {
    programState = ProgramState::None;

    bProgramStateLocked = false;
    currentResizingObject = nullptr;

    flashingObject = nullptr;

    overlay = nullptr;
    overlayTarget = nullptr;
    isOverlayActive = false;

    SelectionColor = Color(0x55'ff'ff'00);
    HoverColor = Color(0x55'87'ce'eb);
}


void HarmonicGM::BeginPlay() {
    GameInstance* instance = GameInstance::Get();
    World* world = instance->GetWorld();

    GenerateFlashingActors();

}

template<typename T> requires IsValidObject<T>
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

    HideFlashingObject();
    return obj;

}

template<typename T> requires IsValidObject<T>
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

template<typename T> requires IsValidObject<T>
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

    if (isOverlayActive) {
        overlay->hitbox->Position = overlayTarget->hitbox->Position;
    }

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

bool HarmonicGM::SelectObject(Actor* actor) {
    if (!actor) {
        SelectedObject = std::monostate{};
        ShowOverlay(nullptr);
        LOG(LogType::INFO, "Object Deselected");
        return false;
    }

    auto obj = ToVariant(actor);

    if (holds_alternative<std::monostate>(obj)) {
        LOG(LogType::WARNING, "Unexpected actor tried to select object");
        return false;
    }

    SelectedObject = obj;

    ShowOverlay(actor);

    LOG(LogType::INFO, "Object Selected");
    return true;
}

bool HarmonicGM::DeleteSelectedObject() {
    if (holds_alternative<std::monostate>(SelectedObject)) { return false; }

    auto* actor = GetSelectedActor(SelectedObject);

    if (!actor) { return false; }

    GameInstance::Get()->GetWorld()->DestroyActor(actor);

    ShowOverlay(nullptr);

    LOG(LogType::INFO, "Selected object deleted");
    return true;
}


void HarmonicGM::ShowOverlay(const Actor* actor, bool isSelection) {
    if (!actor) {
        overlay->SetVisibility(false);
        isOverlayActive = false;
        overlayTarget = nullptr;
        return;
    }

    const Color overlayColor = isSelection ? SelectionColor : HoverColor;
    overlay->simpleColor = overlayColor;

    delete overlay->hitbox;
    overlay->hitbox = actor->hitbox->clone();
    overlay->hitbox->Movability = HitboxMovability::Static;
    overlay->hitbox->CollisionResponse = CollisionType::None;

    overlay->SetZIndex(actor->GetZIndex() + 1);

    overlay->SetVisibility(true);
    isOverlayActive = true;
    overlayTarget = actor;

}

#pragma region Program States

ProgramState HarmonicGM::GetProgramState() const {
    return programState;
}

bool HarmonicGM::ChangeProgramState(ProgramState state) {
    if (IsProgramStateLocked()) { return false; }

    programState = state;

    if (programState != ProgramState::ObjectSelected) {
        SelectObject(nullptr);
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

void HarmonicGM::HideFlashingObject() const {
    flashingObject->SetVisibility(false);
}

#pragma endregion Program States


ObjectVariant HarmonicGM::ToVariant(Actor* actor) const {
    // generalizing this is very annoying

    if (actor == nullptr) {
        LOG(LogType::ERROR, "Invalid actor passed to construct variant");
        return std::monostate{};
    }

    const auto& t = typeid(*actor);

    if (t == typeid(Pivot)) {
        return static_cast<Pivot*>(actor);
    }
    if (t == typeid(BlockMass)) {
        return static_cast<BlockMass*>(actor);
    }
    if (t == typeid(Rod)) {
        return static_cast<Rod*>(actor);
    }
    if (t == typeid(SurfaceBlock)) {
        return static_cast<SurfaceBlock*>(actor);
    }

    return std::monostate{};
}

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

    overlay = world->SpawnActor<Actor>();
    overlay->SetUsingSimpleTexture(true);
    overlay->simpleColorFill = true;
    overlay->hitbox->Movability = HitboxMovability::Static;
    overlay->hitbox->CollisionResponse = CollisionType::None;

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

