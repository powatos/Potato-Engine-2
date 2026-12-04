/** @file "HarmonicGm.hpp" */
#pragma once
#include "Enums.hpp"
#include "Core/Gamemode.hpp"
#include "Core/Tickable.hpp"
#include "Util/Vector2.hpp"


class Pivot;

class HarmonicGM : public Gamemode, public Tickable
{
public:
    void BeginPlay() override;

    HarmonicGM();

    void PlacePivot(const Vector2& worldPos) const;

    ProgramState GetProgramState() const;
    /// @returns Whether change was successful or not
    bool ChangeProgramState(ProgramState state);

    bool IsProgramStateLocked() const;
    /// @returns Whether lock was successful or not
    bool LockProgramState();
    void UnlockProgramState();

protected:
    void Tick(float dt) override;

private:
    ProgramState programState;
    bool bProgramStateLocked;

    void doFlashPivot();
    Pivot* flashingPivot;
    uint16_t flashingPivotDelayMS;
    uint64_t lastFlashTime;

};
