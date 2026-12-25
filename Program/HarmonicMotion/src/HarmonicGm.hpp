/** @file "HarmonicGm.hpp" */
#pragma once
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

    Pivot* PlacePivot(const Vector2& worldPos) const;
    Rod* PlaceRod(const Vector2& worldPos) const;
    SurfaceBlock* PlaceSurface(const Vector2& worldPos) const;

    bool ResizeRod(const Vector2& worldPos);
    bool StartResizingRod(Rod* rod);
    bool ResizeSurface(const Vector2& worldPos);
    bool StartResizingSurfaceBlock(SurfaceBlock* surfaceBlock);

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

    Rod* currentResizingRod;
    SurfaceBlock* currentResizingSurfaceBlock;

    Pivot* flashingPivot;
    SurfaceBlock* flashingSurfaceBlock;

};
