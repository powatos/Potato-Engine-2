/** @file PhysicsManager.hpp */
#pragma once

#include <vector>

#include "Core/Singleton.hpp"
#include "Core/EngineSubsystem.hpp"
#include "Core/Tickable.hpp"
#include "Game/Hitbox.hpp"

#include "Util/Vector2.hpp"

class Actor;

class PhysicsManager : public EngineSubsystem<PhysicsManager>, public Tickable
{
    ENGINE_SUBSYSTEM(PhysicsManager)

public:
    void Resolve() noexcept override;

    template<std::derived_from<Hitbox> T>
    struct HitboxTransform
    {
        T* hitbox;
        Vector2 position;
        float rotation;

    };
    struct BoxContact
    {
        Vector2 p1;
        Vector2 p2;
        float penetration;
    };
    struct DistanceQuery
    {
        Vector2 q1;
        Vector2 q2;
        Vector2 normal;
        float signedSeparation = 0.f; ///< @brief Positive - separated, Negative - intersecting

        // BOXES ONLY
        bool axisFromB1 = false; ///< @brief Is the min axis from the first input to the query (else second)
        bool axisFromX = false; ///< @brief Is the min axes oriented along the box's X (else Y)
        std::vector<BoxContact> generatedBoxContacts;
    };

    struct SweepManifold
    {
        Hitbox* h1 = nullptr;
        Hitbox* h2 = nullptr;

        double toi = 0.0;

        bool collides = false;
        DistanceQuery query;
    };
    struct ContactManifold
    {
        std::vector<Hitbox*> contact;

        Vector2 CollisionNormal;

        std::vector<Vector2> ContactPoints;
        std::vector<float> Penetrations = {0.f, 0.f};

        std::vector<float> AccumulatedContactImpulse = {0.f, 0.f};
        bool isContact = true;
    };

    auto DelegateContactCheck(Hitbox* h1, Hitbox* h2) -> ContactManifold; ///< @brief Delegates to a contact check function based on pair shapes

    static DistanceQuery QueryDistance(HitboxTransform<BoxHitbox> box, HitboxTransform<CircleHitbox> circ);
    static DistanceQuery QueryDistance(HitboxTransform<BoxHitbox> h1, HitboxTransform<BoxHitbox> h2);
    static DistanceQuery QueryDistance(HitboxTransform<CircleHitbox> c1, HitboxTransform<CircleHitbox> c2);

protected:
    PhysicsManager();
    ~PhysicsManager();

    void Internal_TickPhysics(float dt) override;
    void TickPostPhysics(float dt) override;

    std::vector<std::tuple<Hitbox*, HitResult>> HitEvents;
private:

    struct ImpulseContact
    {
        ContactManifold contactInfo;

        std::vector<float> restitutionTargets;
        std::vector<float> accImpulses;

    };

    size_t CollisionCorrectionIterationCount;

    size_t PenetrationCorrectionIterationCount;
    double PenetrationCorrectionFraction;

    double SweepTOITolerance;

    size_t ImpulseIterationCount;

    size_t MaximumCCDIterationCount;
    size_t MaximumSweepIterationCount;

    double tickRemaining;

    float cachedDownGravity;
    float cachedUpGravity;

    // INTEGRATION
    void IntegrateAll(float dt);
    void AddGravityForce(Hitbox* hitbox) const;
    void IntegrateActorVelocity(Hitbox* hitbox, float dt);
    void IntegrateActorAngularVelocity(Hitbox* hitbox, float dt);
    void AdvanceHitboxes(double toi);

    // CONTACTS
    auto FindCurrentBlockingContacts() -> std::vector<ContactManifold>;
    auto ContactCheck(BoxHitbox* h1, BoxHitbox* h2) -> ContactManifold; ///< @brief Checks contact for box-box
    auto ContactCheck(BoxHitbox* h1, CircleHitbox* h2) -> ContactManifold; ///< @brief Checks contact for box-circle
    auto ContactCheck(CircleHitbox* h1, CircleHitbox* h2) -> ContactManifold; ///< @brief Checks contact for circle-circle

    void CorrectPenetrations(std::vector<ContactManifold> contacts);

    static auto GenerateBoxContacts(HitboxTransform<BoxHitbox> b1, HitboxTransform<BoxHitbox> b2, const DistanceQuery& query) -> std::vector<BoxContact>;

    // SWEEPS
    void SweepFutureContacts(double& currentMinToi, std::vector<SweepManifold>& blockingHits, std::vector<SweepManifold>& overlapsCandidates, const std::vector<ContactManifold>& currentContacts);
    SweepManifold DelegateSweep(Hitbox* h1, Hitbox* h2, float t);
    SweepManifold DoSweep(BoxHitbox* box, Hitbox* h2, float t);
    SweepManifold DoSweep(CircleHitbox* h1, CircleHitbox* h2, float t);

    // RESOLUTION
    void ResolveCollisions(const std::vector<SweepManifold>& blockingHits, const std::vector<ContactManifold>& contacts);
    void ResetForcesAndTorques();

};