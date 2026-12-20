/** @file PhysicsManager.hpp */
#pragma once

#include <variant>
#include <vector>

#include "Core/Singleton.hpp"
#include "Core/EngineSubsystem.hpp"
#include "Core/Tickable.hpp"

#include "Util/Vector2.hpp"

using HitboxVariant = std::variant<BoxHitbox*, CircleHitbox*>;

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
        std::vector<Hitbox*> contact;

        Vector2 CollisionNormal;

        std::vector<Vector2> ContactPoints;
        std::vector<float> Penetrations = {0.f, 0.f};

        std::vector<float> AccumulatedContactImpulse = {0.f, 0.f};
    };

    struct TwoPointNormal
    {
        Vector2 p1;
        Vector2 p2;
        Vector2 normal;
    };

    struct SweepManifold
    {
        Hitbox* h1 = nullptr;
        Hitbox* h2 = nullptr;

        double toi = 0.0;

        bool collides = false;
    };

    std::vector<ContactManifold> allContacts;

    size_t CollisionCorrectionIterationCount;

    size_t PenetrationCorrectionIterationCount;
    double PenetrationCorrectionFraction;

    double tickClock;
    double tickRemaining;

    float cachedDownGravity;
    float cachedUpGravity;

    // INTEGRATION
    void AddGravityForce(Hitbox* hitbox) const;
    void IntegrateActorVelocity(Hitbox* hitbox, float dt);
    void IntegrateActorAngularVelocity(Hitbox* hitbox, float dt);

    // CONTACTS
    void DelegateContactCheck(HitboxVariant h1, HitboxVariant h2); ///< @brief Delegates to a contact check function based on pair shapes
    void ContactCheck(BoxHitbox* h1, BoxHitbox* h2); ///< @brief Checks contact for box-box
    void ContactCheck(BoxHitbox* h1, CircleHitbox* h2); ///< @brief Checks contact for box-circle
    void ContactCheck(CircleHitbox* h1, BoxHitbox* h2); ///< @brief Checks contact for box-circle
    void ContactCheck(CircleHitbox* h1, CircleHitbox* h2); ///< @brief Checks contact for circle-circle

    static TwoPointNormal RectContactClip(BoxHitbox* h1, BoxHitbox* h2);

    void CorrectCollisions();
    void CorrectPenetrations(const float clipAllowed);

    // SWEEPS
    void DelegateSweep(HitboxVariant h1, HitboxVariant h2, float t);
    SweepManifold DoSweep(BoxHitbox* h1, BoxHitbox* h2, float t);
    SweepManifold DoSweep(BoxHitbox* h1, CircleHitbox* h2, float t);
    SweepManifold DoSweep(CircleHitbox* h1, BoxHitbox* h2, float t);
    SweepManifold DoSweep(CircleHitbox* h1, CircleHitbox* h2, float t);

};