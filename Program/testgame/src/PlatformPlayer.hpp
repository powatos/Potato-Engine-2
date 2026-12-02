#pragma once

#include "Actors/Player.hpp"
#include "Game/Raycast.hpp"

class PlatformPlayer : public Player
{
public:
    PlatformPlayer();

protected:
    void BeginPlay() override;
    void Tick(float dt) override;

    void OnHit(const HitResult& hitResult) override;

private:
    Raycast downraycast;
};