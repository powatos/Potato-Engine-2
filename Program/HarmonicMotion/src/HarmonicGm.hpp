/** @file "HarmonicGm.hpp" */
#pragma once
#include <typeindex>

#include "Enums.hpp"
#include "Actors/Block.hpp"
#include "Core/Gamemode.hpp"
#include "Core/Tickable.hpp"
#include "Util/Vector2.hpp"


class SurfaceBlock;
class Rod;
class Pivot;

class HarmonicGM : public Gamemode, public Tickable
{
public:
    void BeginPlay() override;

    HarmonicGM();
    void GenerateFlashingActors();

    template<typename T>
    T* PlaceObject(const Vector2& worldPos) const;

    template<typename T>
    bool ResizeObject(const Vector2& worldPos);

    template<typename T>
    bool StartResizingObject(T* obj);

    ProgramState GetProgramState() const;
    bool ChangeProgramState(ProgramState state); ///< @returns Whether change was successful or not

    bool IsProgramStateLocked() const;
    bool LockProgramState(); ///< @returns Whether lock was successful or not
    void UnlockProgramState();

protected:
    void Tick(float dt) override;

private:
    ProgramState programState;
    bool bProgramStateLocked;

    Actor* currentResizingObject;

    Actor* flashingObject;
    std::unordered_map<std::type_index, Actor*> flashingActors;

    template<typename T>
    T* GetFlashingObject() const {
        const auto it = flashingActors.find(typeid(T));
        if (it == flashingActors.end()) {
            return nullptr;
        }

        return dynamic_cast<T*>(it->second);
    }
};
