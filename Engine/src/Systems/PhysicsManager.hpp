/** @file PhysicsManager.hpp */
#pragma once

#include <vector>

#include "Core/Singleton.hpp"
#include "Core/EngineSubsystem.hpp"
#include "Core/Tickable.hpp"

#include "Util/Vector2.hpp"

class Actor;

class PhysicsManager : public EngineSubsystem<PhysicsManager>, public Tickable
{
    ENGINE_SUBSYSTEM(PhysicsManager)

public:
    void Resolve() noexcept override;

protected:
    PhysicsManager();
    ~PhysicsManager();

    void Internal_TickPhysics(float dt) override;

private:
    struct ContactManifold
    {
        Hitbox* h1;
        Hitbox* h2;

        Vector2 CollisionNormal;

        Vector2 ContactPoint0;
        float Penetration0;
        Vector2 ContactPoint1;
        float Penetration1;
    };

    struct TwoPointNormal
    {
        Vector2 p1;
        Vector2 p2;
        Vector2 normal;
    };

    std::vector<ContactManifold> allContacts;

    double tickClock;
    double tickRemaining;

    float cachedDownGravity;
    float cachedUpGravity;

    void AddGravityForce(Hitbox* hitbox) const;
    void IntegrateActorVelocity(Hitbox* hitbox, float dt);
    void IntegrateActorAngularVelocity(Hitbox* hitbox, float dt);

    void DelegateContactCheck(Hitbox* h1, Hitbox* h2); ///< @brief Delegates to a contact check function based on pair shapes
    void Circle_CircleContact(CircleHitbox* h1, CircleHitbox* h2); ///< @brief Checks contact for circle-circle
    void Rect_RectContact(BoxHitbox* h1, BoxHitbox* h2); ///< @brief Checks contact for box-box
    void Rect_CircleContact(BoxHitbox* h1, CircleHitbox* h2); ///< @brief Checks contact for box-circle

    TwoPointNormal RectContactClip(BoxHitbox* h1, BoxHitbox* h2);

};