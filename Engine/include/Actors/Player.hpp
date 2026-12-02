/** @file Player.hpp */
#pragma once

#include "Entity.hpp"

class PlayerController;

/**
 * @brief User controllable character
 */
class Player : public Entity
{

public:
    /**
     * @internal
     * @brief Constructs player
     */
    Player();
    ~Player() override;

protected:
    void BeginPlay() override;
    void Tick(float dt) override;
    void OnHit(const HitResult& hitResult) override;

    /**
     * @brief Sets player's max auto-jump height
     * @details Set to 0 to disable auto-jump
     * @param height max height to set
     */
    void SetAutoJumpHeight(int height);

    /**
     * @brief Gets max auto-jump height
     * @returns Max auto-jump height
     */
    int GetAutoJumpHeight() const;

private:

    int autoJumpHeight;

    void doAutoJump(const HitResult& hit);

};
