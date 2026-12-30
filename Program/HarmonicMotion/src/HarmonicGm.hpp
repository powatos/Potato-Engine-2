/** @file "HarmonicGm.hpp" */
#pragma once
#include <typeindex>
#include <variant>

#include "Enums.hpp"
#include "Actors/Block.hpp"
#include "Actors/BlockMass.hpp"
#include "Core/Gamemode.hpp"
#include "Core/Tickable.hpp"
#include "Util/Vector2.hpp"


class SurfaceBlock;
class Rod;
class Pivot;

// todo: convert other actor members to this variant
// todo: why am i using a variant
using ObjectVariant = std::variant<
    std::monostate,
    Pivot*,
    BlockMass*,
    Rod*,
    SurfaceBlock*
>;

template<typename T>
concept IsValidObject = requires {
    requires std::derived_from<T, Actor>;
};

class HarmonicGM : public Gamemode, public Tickable
{
public:
    void BeginPlay() override;

    HarmonicGM();
    void GenerateFlashingActors();

    Actor* GetSelectedActor() const;

    Color SelectionColor;
    Color HoverColor;

    template<typename T> requires IsValidObject<T>
    T* PlaceObject(const Vector2& worldPos) const;

    template<typename T> requires IsValidObject<T>
    bool ResizeObject(const Vector2& worldPos);

    template<typename T> requires IsValidObject<T>
    bool StartResizingObject(T* obj);

    bool SelectObject(Actor* actor);

    bool DeleteSelectedObject();

    ProgramState GetProgramState() const;
    bool ChangeProgramState(ProgramState state); ///< @returns Whether change was successful or not

    bool IsProgramStateLocked() const;
    bool LockProgramState(); ///< @returns Whether lock was successful or not
    void UnlockProgramState();

    void HideFlashingObject() const;

    void ShowOverlay(const Actor* actor, bool isSelection = true);
protected:
    void Tick(float dt) override;

    ObjectVariant ToVariant(Actor* actor) const;
private:
    ProgramState programState;
    bool bProgramStateLocked;

    ObjectVariant SelectedObject;

    Actor* currentResizingObject;

    Actor* flashingObject;
    std::unordered_map<std::type_index, Actor*> flashingActors;

    Actor* overlay;
    const Actor* overlayTarget;
    bool isOverlayActive;

    template<typename T>
    T* GetFlashingObject() const {
        const auto it = flashingActors.find(typeid(T));
        if (it == flashingActors.end()) {
            return nullptr;
        }

        return dynamic_cast<T*>(it->second);
    }
};
