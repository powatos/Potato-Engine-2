/** @file PhysicsManager.cpp */

#include <limits>
#include <array>
#include <unordered_set>
#include <ranges>
#include <cmath>

#include "Game/Actor.hpp"
#include "Game/Hitbox.hpp"
#include "Core/GameInstance.hpp"
#include "Game/HitResult.hpp"

#include "Util/GameplayHelper.hpp"
#include "Debug/Log.hpp"

#include "PhysicsManager.hpp"


namespace {
    struct SweepManifoldHash {
        std::size_t operator()(const PhysicsManager::SweepManifold& manifold) const noexcept {
            auto hash1 = std::hash<Hitbox*>{}(manifold.h1);
            auto hash2 = std::hash<Hitbox*>{}(manifold.h2);

            return hash1 ^ (hash2 + 0x9e3779b9 + (hash1 << 6) + (hash1 >> 2));
        }
    };
    struct SweepManifoldEqual {
        std::size_t operator()(const PhysicsManager::SweepManifold& m1, const PhysicsManager::SweepManifold& m2) const noexcept {
            return m1.h1 == m2.h1 && m1.h2 == m2.h2;
        }
    };

    using SweepManifoldSet = std::unordered_set<PhysicsManager::SweepManifold, SweepManifoldHash, SweepManifoldEqual>;

    /// @brief checks whether two hitboxes are blocking; assumes neither is CollisionType::None
    bool IsBlockingResponse(const Hitbox* h1, const Hitbox* h2) {
        return (h1->CollisionResponse == CollisionType::Block && h2->CollisionResponse == CollisionType::Block);
    }

    float getMOI(Hitbox* hitbox) {
        static constinit float one_twelfth = 1.0 / 12.0;

        float moi;
        switch (hitbox->GetShape()) {
            case HitboxShape::Box: {
                moi = one_twelfth * hitbox->Mass * static_cast<float>(std::pow(hitbox->Size.x, 2) + std::pow(hitbox->Size.y, 2));
                break;
            }
            case HitboxShape::Circle: {
                moi = 0.5f * hitbox->Mass * static_cast<CircleHitbox*>(hitbox)->radius;
                break;
            }

            default: {
                moi = 0.f;
            }
        }

        return moi;
    }

    float getInvMass(Hitbox* hitbox) {
        if (hitbox->Movability == HitboxMovability::Static) { return 0.f; }

        return 1.f / hitbox->Mass;
    }

    float getInvInertia(Hitbox* hitbox) {
        if (hitbox->Movability == HitboxMovability::Static) { return 0.f; }

        return 1.f / getMOI(hitbox);
    }

    /// @brief Gets sign; returns 1 for an input of 0.0
    double getSign(const double v) {
        return (v > 0.0) ? 1.0 : -1.0;
    }

    Vector2 perp(const Vector2& a) {
        return {a.y, -a.x};
    }

    float crossCW(const Vector2& a, const Vector2& b) {
        // return a.y * b.x - b.y * a.x;
        return -a.Cross(b);
    }

    double CalculateBoundingRadius(const Hitbox* h) {
        if (h->GetShape() == HitboxShape::Box) {
            const auto box = static_cast<const BoxHitbox*>(h);
            return 0.5 * std::sqrt(box->Size.x * box->Size.x + box->Size.y * box->Size.y);
        }

        return static_cast<const CircleHitbox*>(h)->radius;
    }

    void GenerateBoxGeometry(const PhysicsManager::HitboxTransform<BoxHitbox>& box, Vector2 (&geometry)[4]) {
        // std::unordered_map<const PhysicsManager::HitboxTransform<BoxHitbox>, Vector2*> cache;
        //
        // if (const auto it = cache.find(box); it != cache.end()) {
        //     std::copy_n(geometry, 4, it->second);
        // }

        const Vector2 halfExtents = box.hitbox->Size / 2;

        Vector2 geo[4] = {
            Vector2{-halfExtents.x, -halfExtents.y}.Rotate(box.rotation) + box.position,
            Vector2{halfExtents.x, -halfExtents.y}.Rotate(box.rotation) + box.position,
            Vector2{halfExtents.x, halfExtents.y}.Rotate(box.rotation) + box.position,
            Vector2{-halfExtents.x, halfExtents.y}.Rotate(box.rotation) + box.position
        };
        // cache[box] = geo;
        std::copy_n(geometry, 4, geo);
    }

    void CalculatePointingAxes(const PhysicsManager::HitboxTransform<BoxHitbox>& b1, const PhysicsManager::HitboxTransform<BoxHitbox>& b2, Vector2 (&axes)[4]) {
        // std::unordered_map<const BoxHitbox*, std::vector<std::pair<const BoxHitbox*, Vector2*>>> cache;
        //
        // if (const auto it = cache.find(b1); it != cache.end()) {
        //
        //     if (const auto it2 = std::ranges::find_if(it->second, [b2](const auto& p) -> bool {return p.first == b2;}); it2 != it->second.end()) {
        //         std::copy_n(axes, 4, it2->second);
        //     }
        // }

        Vector2 _axes[] = {
            Vector2{ static_cast<float>(std::cos(b1.rotation * PI/180)) , static_cast<float>(-std::sin(b1.rotation * PI/180)) }, // b1x
            Vector2{ static_cast<float>(std::sin(b1.rotation * PI/180)) , static_cast<float>(std::cos(b1.rotation * PI/180))}, // b1y
            Vector2{ static_cast<float>(std::cos(b2.rotation * PI/180)) , static_cast<float>(-std::sin(b2.rotation * PI/180)) }, // b2x
            Vector2{ static_cast<float>(std::sin(b2.rotation * PI/180)) , static_cast<float>(std::cos(b2.rotation * PI/180))} // b2y
        };
        // cache[b1].emplace_back(b2, _axes);
        std::copy_n(axes, 4, _axes);
    }


}

PhysicsManager::PhysicsManager() {
    LOG(LogType::VITAL, "PhysicsManager constructed");

    tickRemaining = 0;
    cachedDownGravity = cachedUpGravity = 0.f;

    CollisionCorrectionIterationCount = 10;
    PenetrationCorrectionIterationCount = 5;
    PenetrationCorrectionFraction = 0.2;

    SweepTOITolerance = 0.001;

    ImpulseIterationCount = 10;

}

void PhysicsManager::Internal_TickPhysics(float dt) {
    return;
    const World* world = GameInstance::Get()->GetWorld();
    const ActorPool& actorPool = world->GetAllActors();

    tickRemaining = dt;

    cachedDownGravity = world->Settings.downGravity;
    cachedUpGravity = world->Settings.upGravity;

    std::vector<ContactManifold> contacts;

    for (std::size_t i{}; i < actorPool.size(); ++i) {
        Actor* actor1 = actorPool[i];

        AddGravityForce(actor1->hitbox);
        IntegrateActorVelocity(actor1->hitbox, dt);

        // note: broad-phase not implemented

        if (const auto h1Response = actor1->hitbox->CollisionResponse; h1Response != CollisionType::Block) { continue; }
        for (std::size_t j{i+1}; j < actorPool.size(); ++j) {
            Actor* actor2 = actorPool[j];

            const auto h2Response = actor2->hitbox->CollisionResponse;
            if (h2Response != CollisionType::Block) { continue; }

            contacts.push_back(DelegateContactCheck(actor1->hitbox, actor2->hitbox));
        }
    }

    CorrectCollisions(contacts);
    CorrectPenetrations(contacts);

    SweepManifoldSet TrueOverlapHits;
    SweepManifoldSet TrueBlockHits;

    while (tickRemaining > 0) {

        double minToi = std::numeric_limits<double>::max();

        std::vector<SweepManifold> blockingHits;
        std::vector<SweepManifold> overlapsCandidates;

        for (std::size_t i{}; i < actorPool.size(); ++i) {
            Actor* actor1 = actorPool[i];
            if (actor1->hitbox->CollisionResponse == CollisionType::None) { continue; }

            const bool isH1Overlap = actor1->hitbox->CollisionResponse == CollisionType::Overlap;

            for (std::size_t j{i+1}; j < actorPool.size(); ++j) {
                Actor* actor2 = actorPool[j];
                if (actor2->hitbox->CollisionResponse == CollisionType::None) { continue; }

                auto result = DelegateSweep(actor1->hitbox, actor2->hitbox, static_cast<float>(tickRemaining));

                if (!result.collides) { continue; }

                if (isH1Overlap || actor2->hitbox->CollisionResponse == CollisionType::Overlap) {
                    overlapsCandidates.push_back(result);
                } else {
                    // both blocking
                    if (result.toi < minToi && minToi - result.toi <= SweepTOITolerance) {
                        // less than minTOI and more than just a little less
                        minToi = result.toi;
                        blockingHits.clear();
                        blockingHits.push_back(result);
                    } else if (std::abs(minToi - result.toi) <= SweepTOITolerance) {
                        blockingHits.push_back(result);
                    }

                }

            }
        }

        for (const auto& sweep : overlapsCandidates) {
            if (sweep.toi <= minToi) { TrueOverlapHits.insert(sweep); }
        }

        // tickRemaining is updated in the function
        AdvanceHitboxes(minToi);

        ResolveCollisions(blockingHits);
        CorrectPenetrationsPostResolution(blockingHits);

        for (const auto& sweep : blockingHits) {
            TrueBlockHits.insert(sweep);
        }

    }

    // fire events
    for (const auto& sweep : std::array{std::views::all(TrueBlockHits), std::views::all(TrueOverlapHits)} | std::views::join) {

        const auto pos = (sweep.query.q1 + sweep.query.q2) / 2;
        const auto d = std::abs(sweep.query.signedSeparation);

        const auto a = HitResult{
            .otherHitbox = sweep.h2,
            .hitPosition = pos,
            .hitNormal = -sweep.query.normal,
            .distance = d
        };

        const auto b = HitResult{
            .otherHitbox = sweep.h1,
            .hitPosition = pos,
            .hitNormal = sweep.query.normal,
            .distance = d
        };

        sweep.h1->Internal_FireHit(a);
        sweep.h2->Internal_FireHit(b);
    }

    ResetForcesAndTorques();

}

#pragma region Distance Queries

auto PhysicsManager::QueryDistance(HitboxTransform<BoxHitbox> box, HitboxTransform<CircleHitbox> circ) -> DistanceQuery {
    const Vector2 halfExtents = box.hitbox->Size / 2;
    const Vector2 d = circ.position - box.position;

    const Vector2 localCirclePos = d.Rotate(-box.rotation);

    const Vector2 closestPoint = {
        std::clamp(localCirclePos.x, -halfExtents.x, halfExtents.x),
        std::clamp(localCirclePos.y, -halfExtents.y, halfExtents.y)
    };

    const Vector2 offset = localCirclePos - closestPoint;
    const float distance = offset.Magnitude();

    Vector2 normalLocal;
    Vector2 boxPointLocal;
    float signedDistance;

    if (distance > 0.f)
    {
        signedDistance = distance - circ.hitbox->radius;

        normalLocal = offset / distance;
        boxPointLocal = closestPoint;
    }
    else
    {
        const Vector2 nearestFace =
            halfExtents - localCirclePos.Abs();

        if (nearestFace.x < nearestFace.y)
        {
            float sign = localCirclePos.x < 0.f ? -1.f : 1.f;

            normalLocal = {sign, 0.f};
            boxPointLocal = {
                sign * halfExtents.x,
                localCirclePos.y
            };

            signedDistance = -(circ.hitbox->radius + nearestFace.x);
        }
        else
        {
            float sign = localCirclePos.y < 0.f ? -1.f : 1.f;

            normalLocal = {0.f, sign};
            boxPointLocal = {
                localCirclePos.x,
                sign * halfExtents.y
            };

            signedDistance = -(circ.hitbox->radius + nearestFace.y);
        }
    }

    const Vector2 normal = normalLocal.Rotate(box.rotation);

    const Vector2 boxPoint =
        box.position + boxPointLocal.Rotate(box.rotation);

    const Vector2 circlePoint =
        circ.position - normal * circ.hitbox->radius;

    return {boxPoint, circlePoint, normal, signedDistance};


}
auto PhysicsManager::QueryDistance(HitboxTransform<BoxHitbox> b1, HitboxTransform<BoxHitbox> b2) -> DistanceQuery {
    Vector2 b1Verts[4];
    Vector2 b2Verts[4];

    GenerateBoxGeometry(b1, b1Verts);
    GenerateBoxGeometry(b2, b2Verts);

    Vector2 axes[4];
    CalculatePointingAxes(b1, b2, axes);

    float smallestPenetration = std::numeric_limits<float>::max();
    Vector2 smallestAxis;

    int smallestAxisIndex = 0;
    bool separated = false;

    // SAT
    for (int i = 0; i < 4; ++i)
    {
        const Vector2& axis = axes[i];

        float minb1 = std::numeric_limits<float>::max();
        float minb2 = std::numeric_limits<float>::max();

        float maxb1 = std::numeric_limits<float>::lowest();
        float maxb2 = std::numeric_limits<float>::lowest();

        for (const auto& vert : b1Verts)
        {
            const float p = vert.Dot(axis);

            minb1 = std::min(minb1, p);
            maxb1 = std::max(maxb1, p);
        }

        for (const auto& vert : b2Verts)
        {
            const float p = vert.Dot(axis);

            minb2 = std::min(minb2, p);
            maxb2 = std::max(maxb2, p);
        }

        if (maxb1 < minb2 || maxb2 < minb1)
        {
            separated = true;
            break;
        }

        const float posCorrection = maxb1 - minb2;
        const float negCorrection = maxb2 - minb1;

        const float penetration =
            std::min(posCorrection, negCorrection);

        if (penetration < smallestPenetration)
        {
            smallestPenetration = penetration;

            smallestAxis = posCorrection <= negCorrection
                ? axis
                : -axis;

            smallestAxisIndex = i;
        }
    }

    if (!separated) {
        // intersecting boxes
        return {
            {},
            {},
            smallestAxis,
            -smallestPenetration,
            smallestAxisIndex < 2,
            smallestAxisIndex % 2 == 0
        };
    }

    // separated boxes
    DistanceQuery result{};

    float minDistSq = std::numeric_limits<float>::max();

    auto testVerticesAgainstEdges =
        [&](const Vector2* vertices,
            const Vector2* edges,
            bool verticesFromB1)
    {
        for (int i = 0; i < 4; ++i)
        {
            const Vector2& vertex = vertices[i];

            for (int j = 0; j < 4; ++j)
            {
                const Vector2& e0 = edges[j];
                const Vector2& e1 = edges[(j + 1) % 4];

                const Vector2 e = e1 - e0;

                const float denominator = e.Dot(e);

                // Geometry must not contain zero-length edges.
                if (denominator <= 0.f)
                    continue;

                const float t = std::clamp(
                    (vertex - e0).Dot(e) / denominator,
                    0.f,
                    1.f
                );

                const Vector2 closestPoint = e0 + t * e;
                const Vector2 difference = vertex - closestPoint;

                const float distSq = difference.Dot(difference);

                if (distSq < minDistSq)
                {
                    minDistSq = distSq;

                    if (verticesFromB1)
                    {
                        result.q1 = vertex;
                        result.q2 = closestPoint;
                    }
                    else
                    {
                        result.q1 = closestPoint;
                        result.q2 = vertex;
                    }
                }
            }
        }
    };

    // b1 verts against b2 edges
    testVerticesAgainstEdges(b1Verts, b2Verts, true);

    // b2 verts against b1 edges
    testVerticesAgainstEdges(b2Verts, b1Verts, false);

    result.signedSeparation = std::sqrt(minDistSq);

    result.normal =
        (result.q2 - result.q1) / result.signedSeparation;

    // penetrations only
    result.axisFromB1 = false;
    result.axisFromX = false;

    return result;

}
auto PhysicsManager::QueryDistance(HitboxTransform<CircleHitbox> c1, HitboxTransform<CircleHitbox> c2) -> DistanceQuery {

    const auto d = c2.position - c1.position;
    const auto centerDist = d.Magnitude();

    // if coinciding, use deterministic fallback (v2::up)
    const auto normal = d / centerDist;

    const auto q1 = c1.position + c1.hitbox->radius * normal;
    const auto q2 = c2.position - c2.hitbox->radius * normal;

    const auto sep = centerDist - (c1.hitbox->radius + c2.hitbox->radius);

    return {q1, q2, normal, sep};
}

#pragma endregion Distance Queries

#pragma region Integration

void PhysicsManager::AddGravityForce(Hitbox* hitbox) const {
    if (!hitbox->SimulateGravity) { return; }
    if (hitbox->Movability == HitboxMovability::Static) { return; }

    if (hitbox->UseAsymmetricGravity && hitbox->Velocity.y > 0) {
        hitbox->Forces.y -= cachedUpGravity * hitbox->Mass;
    } else {
        hitbox->Forces.y -= cachedDownGravity * hitbox->Mass;
    }
}

void PhysicsManager::IntegrateActorVelocity(Hitbox* hitbox, float dt) {
    if (hitbox->Movability == HitboxMovability::Static) { return; }

    const Vector2& a = hitbox->Forces / hitbox->Mass;
    const Vector2& dv = a * dt;

    hitbox->Velocity += dv;

    // hitbox->ClearForces();

    // displacement step doesn't happen here due to sweeping
    // const Vector2& dx = hitbox->Velocity * dt;
    // hitbox->Position += dx;
}

void PhysicsManager::IntegrateActorAngularVelocity(Hitbox* hitbox, float dt) {
    if (hitbox->Movability == HitboxMovability::Static) { return; }

    const float moi = getMOI(hitbox);

    const float angAccel = hitbox->Torques / moi;
    const float dw = angAccel * dt;

    hitbox->AngularVelocity += dw;

    // hitbox->Torques = 0;

    // rotation step doesn't happen here due to sweeping
    // const float d0 = hitbox->AngularVelocity * dt;
    // hitbox->Rotation += d0;
}

void PhysicsManager::AdvanceHitboxes(double toi) {
    const World* world = GameInstance::Get()->GetWorld();
    const ActorPool& actorPool = world->GetAllActors();

    for (auto& actor : actorPool) {
        auto hitbox = actor->hitbox;

        if (hitbox->Movability == HitboxMovability::Static) { continue; }

        hitbox->Position += hitbox->Velocity * toi;
        hitbox->Rotation += hitbox->AngularVelocity * toi;

    }

    tickRemaining -= toi;
}

#pragma endregion Integration

#pragma region Contacts

void PhysicsManager::CorrectCollisions(std::vector<ContactManifold> contacts) {
    for (std::size_t _{}; _ < CollisionCorrectionIterationCount; ++_) {
        for (auto& contact : contacts) {

            if (!contact.isContact) { continue; }

            for (size_t i{}; i < contact.ContactPoints.size(); ++i) {
                const auto& q = contact.ContactPoints[i];
                const auto& h1 = contact.contact[0];
                const auto& h2 = contact.contact[1];

                const auto r1 = q - h1->Position;
                const auto r2 = q - h2->Position;

                Vector2 pVel1, pVel2;

                if (h1->Movability != HitboxMovability::Static) {
                    pVel1 = h1->Velocity + h1->AngularVelocity * perp(r1);
                }
                if (h2->Movability != HitboxMovability::Static) {
                    pVel2 = h1->Velocity + h2->AngularVelocity * perp(r2);
                }

                const auto relativeCVel = pVel2 - pVel1;
                const auto cVelProjection = relativeCVel.Dot(contact.CollisionNormal);
                // velocity projected along normal
                // p < 0: hitboxes approaching
                // p > 0: hitboxes separating
                // p = 0: no relative motion on normal

                const auto c1 = -r1.Cross(contact.CollisionNormal);
                const auto c2 = -r2.Cross(contact.CollisionNormal);

                // normal inverse effective mass (mass on normal), 0 for static hitboxes
                const auto invEffMass = getInvMass(h1) + getInvMass(h2) + getInvInertia(h1)*c1*c1 + getInvInertia(h2)*c2*c2;

                const float velChange = -cVelProjection / invEffMass;

                const float& oldVel = contact.AccumulatedContactImpulse[i];
                const float newVel = std::max(0.f, oldVel + velChange);
                const float DvelApplied = newVel - oldVel;

                // not d-momentum impulse
                const Vector2 impulseVector = DvelApplied * contact.CollisionNormal;

                contact.AccumulatedContactImpulse[i] = newVel;

                h1->Velocity -= getInvMass(h1) * impulseVector;
                h2->Velocity += getInvMass(h2) * impulseVector;

                h1->AngularVelocity -= getInvInertia(h1) * -r1.Cross(impulseVector);
                h1->AngularVelocity += getInvInertia(h1) * -r2.Cross(impulseVector);

            }

        }
    }
}

void PhysicsManager::CorrectPenetrations(std::vector<ContactManifold> contacts) {
    const auto world = GameInstance::Get()->GetWorld();

    for (size_t _{}; _ < PenetrationCorrectionIterationCount; ++_) {
        for (const auto& contact : contacts) {

            if (!contact.isContact) { continue; }

            for (size_t i{}; i < contact.Penetrations.size(); ++i) {
                const auto& q = contact.ContactPoints[i];
                const auto p = contact.Penetrations[i];
                const auto& h1 = contact.contact[0];
                const auto& h2 = contact.contact[1];

                const auto r1 = q - h1->Position;
                const auto r2 = q - h2->Position;

                const auto c1 = -r1.Cross(contact.CollisionNormal);
                const auto c2 = -r2.Cross(contact.CollisionNormal);

                // normal inverse effective mass (mass on normal), 0 for static hitboxes
                const auto invEffMass = getInvMass(h1) + getInvMass(h2) + getInvInertia(h1)*c1*c1 + getInvInertia(h2)*c2*c2;


                const auto amountCorrectionRequired = std::max(0.f, p - world->Settings.clipAllowed);
                const auto correctionMagnitude = PenetrationCorrectionFraction * amountCorrectionRequired / invEffMass;

                h1->Position -= getInvMass(h1) * correctionMagnitude * contact.CollisionNormal;
                h2->Position += getInvMass(h2) * correctionMagnitude * contact.CollisionNormal;

                h1->Rotation -= getInvInertia(h1) * -r1.Cross(contact.CollisionNormal);
                h2->Rotation += getInvInertia(h2) * -r2.Cross(contact.CollisionNormal);




            }

        }
    }
}

auto PhysicsManager::DelegateContactCheck(Hitbox* h1, Hitbox* h2) -> ContactManifold {
    switch (h1->GetShape()) {
        case HitboxShape::Box: {
            if (h2->GetShape() == HitboxShape::Box) {
                return ContactCheck(static_cast<BoxHitbox*>(h1), static_cast<BoxHitbox*>(h2));
            } else {
                return ContactCheck(static_cast<BoxHitbox*>(h1), static_cast<CircleHitbox*>(h2));
            }
        }
        case HitboxShape::Circle: {
            if (h2->GetShape() == HitboxShape::Box) {
                return ContactCheck(static_cast<BoxHitbox*>(h2), static_cast<CircleHitbox*>(h1));
            } else {
                return ContactCheck(static_cast<CircleHitbox*>(h1), static_cast<CircleHitbox*>(h2));
            }
        }
        default: return {.isContact = false};
    }
}

auto PhysicsManager::ContactCheck(BoxHitbox* b1, BoxHitbox* b2) -> ContactManifold {
    const World* world = GameInstance::Get()->GetWorld();

    const auto result = QueryDistance({b1, b1->Position, b1->Rotation}, {b2, b2->Position, b2->Rotation});

    if (result.signedSeparation > 0.f)
        return {.isContact = false};

    BoxHitbox* referenceBox = result.axisFromB1 ? b1 : b2;
    BoxHitbox* incidentBox  = result.axisFromB1 ? b2 : b1;

    const Vector2 referenceNormal = result.axisFromB1 ? result.normal : -result.normal;
    const Vector2 referenceHE = referenceBox->Size / 2.f;

    const float normalHalfExtent = result.axisFromX ? referenceHE.x : referenceHE.y;
    const float tangentHalfExtent = result.axisFromX ? referenceHE.y : referenceHE.x;

    const Vector2 referenceFaceCenter = referenceBox->Position + normalHalfExtent * referenceNormal;
    const Vector2 tangent = perp(referenceNormal);

    const Vector2 f0 = referenceFaceCenter - tangentHalfExtent * tangent;
    const Vector2 f1 = referenceFaceCenter + tangentHalfExtent * tangent;

    Vector2 incidentVerts[4];

    GenerateBoxGeometry({incidentBox, incidentBox->Position, incidentBox->Rotation}, incidentVerts);

    float smallestDot = std::numeric_limits<float>::max();
    int incidentEdgeIndex = 0;

    for (int i = 0; i < 4; ++i)
    {
        const Vector2 edge = incidentVerts[(i + 1) % 4] - incidentVerts[i];
        const Vector2 edgeNormal = perp(edge) / edge.Magnitude();

        const float dot = edgeNormal.Dot(referenceNormal);

        if (dot < smallestDot) {
            smallestDot = dot;
            incidentEdgeIndex = i;
        }
    }

    Vector2 q0 = incidentVerts[incidentEdgeIndex];
    Vector2 q1 = incidentVerts[(incidentEdgeIndex + 1) % 4];

    const float L = (f1 - f0).Magnitude();

    auto clip = [&](float boundary, bool keepGreater) -> bool {
        const float u0 = (q0 - f0).Dot(tangent);
        const float u1 = (q1 - f0).Dot(tangent);

        const bool inside0 = keepGreater ? u0 >= boundary : u0 <= boundary;

        const bool inside1 = keepGreater ? u1 >= boundary : u1 <= boundary;

        if (!inside0 && !inside1) { return false; }

        if (inside0 && inside1) { return true; }

        const float lambda = (boundary - u0) / (u1 - u0);

        const Vector2 intersection = q0 + lambda * (q1 - q0);

        if (!inside0) {
            q0 = intersection;
        } else {
            q1 = intersection;
        }

        return true;
    };


    if (!clip(0.f, true)) { return {.isContact = false}; }
    if (!clip(L, false)) {return {.isContact = false}; }


    std::vector<Vector2> contactPoints;
    std::vector<float> penetrations;

    for (const Vector2& q : {q0, q1})
    {
        const float s = (q - f0).Dot(referenceNormal);

        if (s > world->Settings.clipAllowed) { continue; }

        const float penetration = std::max(0.f, -s);

        const Vector2 qRef = q - s * referenceNormal;
        const Vector2 contactPoint = (q + qRef) / 2.f;

        contactPoints.push_back(contactPoint);
        penetrations.push_back(penetration);
    }

    if (contactPoints.empty()) { return {.isContact = false}; }

    return {
        std::vector{
            static_cast<Hitbox*>(b1),
            static_cast<Hitbox*>(b2)
        },
        result.normal,
        contactPoints,
        penetrations
    };
}

auto PhysicsManager::ContactCheck(BoxHitbox* box, CircleHitbox* circ) -> ContactManifold {

    const auto result = QueryDistance({box, box->Position, box->Rotation}, {circ, circ->Position, circ->Rotation});
    if (result.signedSeparation > 0.f) { return {.isContact = false}; }

    const Vector2 contactPoint = 0.5f * (result.q1 + result.q2);
    const float penetration = -result.signedSeparation;

    return { std::vector{static_cast<Hitbox*>(box), static_cast<Hitbox*>(circ)}, result.normal, std::vector{contactPoint}, std::vector{penetration} };
}

auto PhysicsManager::ContactCheck(CircleHitbox* h1, CircleHitbox* h2) -> ContactManifold {

    const auto query = QueryDistance({h1, h1->Position, h1->Rotation}, {h2, h2->Position, h2->Rotation});

    if (query.signedSeparation <= 0.f) {
        // overlap or touching

        return { std::vector{static_cast<Hitbox*>(h1), static_cast<Hitbox*>(h2)}, query.normal, std::vector{(query.q1 + query.q2)/2}, std::vector{-query.signedSeparation} };
    }

    return {.isContact = false};
}

auto PhysicsManager::RectContactClip(BoxHitbox* b1, BoxHitbox* b2) -> TwoPointNormal {
    const Vector2 b1HalfExtents = b1->Size / 2;
    const Vector2 b2HalfExtents = b2->Size / 2;

    /**
     * 3 2
     * 0 1
     */
    const Vector2 b1Verts[] = {
        Vector2{-b1HalfExtents.x, -b1HalfExtents.y}.Rotate(b1->Rotation) + b1->Position,
        Vector2{b1HalfExtents.x, -b1HalfExtents.y}.Rotate(b1->Rotation) + b1->Position,
        Vector2{b1HalfExtents.x, b1HalfExtents.y}.Rotate(b1->Rotation) + b1->Position,
        Vector2{-b1HalfExtents.x, b1HalfExtents.y}.Rotate(b1->Rotation) + b1->Position
    };
    const Vector2 b2Verts[] = {
        Vector2{-b2HalfExtents.x, -b2HalfExtents.y}.Rotate(b1->Rotation) + b1->Position,
        Vector2{b2HalfExtents.x, -b2HalfExtents.y}.Rotate(b1->Rotation) + b1->Position,
        Vector2{b2HalfExtents.x, b2HalfExtents.y}.Rotate(b1->Rotation) + b1->Position,
        Vector2{-b2HalfExtents.x, b2HalfExtents.y}.Rotate(b1->Rotation) + b1->Position
    };

    float smallestSqDist = std::numeric_limits<float>::max();
    Vector2 smallestDistB1Vert, smallestDistB2Vert;

    for (const auto& vert : b1Verts) {

        // edges: 0-1 1-2 2-3 3-0
        for (size_t i{}; i < 3; ++i) {
            const auto v1 = b2Verts[i];
            const auto v2 = b2Verts[(i + 1) % 3];
            const auto edge = v2 - v1;

            const auto vertexProjectionClamped = std::max(0.f, std::min(1.f, (vert - v1).Dot(edge) / edge.Dot(edge)));
            const auto closestPointOnEdge = v1 + (vertexProjectionClamped * edge);
            const auto sqDist = vert.SquaredDistance(closestPointOnEdge);

            if (sqDist < smallestSqDist) {
                smallestSqDist = sqDist;
                smallestDistB1Vert = v1;
            }
        }

    }
    for (const auto& vert : b2Verts) {

        // edges: 0-1 1-2 2-3 3-0
        for (size_t i{}; i < 3; ++i) {
            const auto v1 = b1Verts[i];
            const auto v2 = b1Verts[(i + 1) % 3];
            const auto edge = v2 - v1;

            const auto vertexProjectionClamped = std::max(0.f, std::min(1.f, (vert - v1).Dot(edge) / edge.Dot(edge)));
            const auto closestPointOnEdge = v1 + (vertexProjectionClamped * edge);
            const auto sqDist = vert.SquaredDistance(closestPointOnEdge);

            if (sqDist < smallestSqDist) {
                smallestSqDist = sqDist;
                smallestDistB2Vert = v1;
            }
        }
    }

    const float closestPointDistance = std::sqrt(smallestSqDist);
    const auto normal = (smallestDistB2Vert - smallestDistB1Vert) / closestPointDistance;

    return {smallestDistB1Vert, smallestDistB2Vert, normal};
}

#pragma endregion Contacts

#pragma region Sweeps

auto PhysicsManager::DelegateSweep(Hitbox* h1, Hitbox* h2, float remainingTime) -> SweepManifold {

    switch (h1->GetShape()) {
        case HitboxShape::Box: {
            if (h2->GetShape() == HitboxShape::Box) {
                return DoSweep(static_cast<BoxHitbox*>(h1), static_cast<BoxHitbox*>(h2), remainingTime);
            } else {
                return DoSweep(static_cast<BoxHitbox*>(h1), static_cast<CircleHitbox*>(h2), remainingTime);
            }
        }
        case HitboxShape::Circle: {
            if (h2->GetShape() == HitboxShape::Box) {
                return DoSweep(static_cast<BoxHitbox*>(h2), static_cast<CircleHitbox*>(h1), remainingTime);
            } else {
                return DoSweep(static_cast<CircleHitbox*>(h1), static_cast<CircleHitbox*>(h2), remainingTime);
            }
        }
        default: return {};
    }

}

auto PhysicsManager::DoSweep(BoxHitbox* box, Hitbox* h2, float remainingTime) -> SweepManifold {
    const World* world = GameInstance::Get()->GetWorld();

    const auto boxBoundRadius = CalculateBoundingRadius(box);
    const auto h2BoundRadius = CalculateBoundingRadius(h2);

    double localTime = 0.0;

    while (localTime < remainingTime) {
        const auto boxCenter = box->Position + box->Velocity * localTime;
        const auto boxRotation = box->Rotation + box->AngularVelocity * localTime;
        const auto h2Center = h2->Position + h2->Velocity * localTime;
        const auto h2Rotation = h2->Rotation + h2->AngularVelocity * localTime;

        DistanceQuery query;
        {
            auto boxT = HitboxTransform{box, boxCenter, static_cast<float>(boxRotation)};
            if (h2->GetShape() == HitboxShape::Box) {
                query = QueryDistance(boxT, HitboxTransform{static_cast<BoxHitbox*>(h2), h2Center, static_cast<float>(h2Rotation)});
            } else {
                query = QueryDistance(boxT, HitboxTransform{static_cast<CircleHitbox*>(h2), h2Center, static_cast<float>(h2Rotation)});
            }
        }

        if (query.signedSeparation <= world->Settings.clipAllowed) {
            return {box, h2, localTime, true, query};
        }

        // static hitboxes and circles have 0 rotational comps
        const float maxBoxSpeed = box->Movability == HitboxMovability::Static ? 0 : std::abs(box->AngularVelocity) * boxBoundRadius;
        const float maxh2Speed = h2->Movability == HitboxMovability::Static || h2->GetShape() == HitboxShape::Circle ? 0 : std::abs(h2->AngularVelocity) * h2BoundRadius;
        const float relativeLinearVelocityAlongNormal = (box->Velocity - h2->Velocity).Dot(query.normal);

        // upper bound of separating plane closing speed
        const float S = relativeLinearVelocityAlongNormal + maxBoxSpeed + maxh2Speed;

        if (S <= 0) {
            return {box, h2, -1.0, false, query};
        }

        const float timeToCloseGap = (query.signedSeparation - world->Settings.clipAllowed) / S;

        if (localTime + timeToCloseGap > remainingTime) {
            return {box, h2, -1.0, false, query};
        }
            localTime += timeToCloseGap;

    }

    return {};
}

auto PhysicsManager::DoSweep(CircleHitbox* h1, CircleHitbox* h2, float t) -> SweepManifold {

    const auto relPos = h2->Position - h1->Position;
    const auto relVel = h2->Velocity - h1->Velocity;
    const auto combinedRadius = h1->radius + h2->radius;

    // motion is quadratic; discriminant determines contact
    const auto quadratic_a = relVel.Dot(relVel);
    const auto quadratic_b = 2*relPos.Dot(relVel);
    const auto quadratic_c = relPos.Dot(relPos) - std::pow(combinedRadius, 2);
    const auto motionDiscriminant = std::pow(quadratic_b, 2) - 4 * quadratic_a * quadratic_c;

    if (quadratic_a == 0.0) { return {}; } // no relative center motion
    if (quadratic_c <= 0.0) { return {}; } // overlapping or touching; should have been handled during contact/penetration resolution; excess contact is okay at this point
    if (motionDiscriminant < 0) { return {}; } // no contact

    const auto t_entry = (-quadratic_b - std::sqrt(motionDiscriminant)) / 2 * quadratic_a;
    // const auto t_exit = (-quadratic_b + std::sqrt(motionDiscriminant)) / 2 * quadratic_a;

    if (!(0.0 <= t_entry && t_entry <= tickRemaining)) { return {.collides = false}; } // enters outside current tick time

    return {h1, h2, t_entry, true};
}

#pragma endregion Sweeps

#pragma region Resolution

void PhysicsManager::ResolveCollisions(const std::vector<SweepManifold>& sweeps) {
    const World* world = GameInstance::Get()->GetWorld();

    std::vector<ImpulseContact> preparedContacts;

    for (auto& sweep : sweeps) {

        auto contact = DelegateContactCheck(sweep.h1, sweep.h2);
        if (!contact.isContact) { continue; }

        const auto& h1 = sweep.h1;
        const auto& h2 = sweep.h2;

        const float restitution = std::sqrt(h1->Bounciness * h2->Bounciness);

        // store previous impulses for higher accuracy convergence, lower jittering
        ImpulseContact impulse{.contactInfo = contact, .restitutionTargets = {0.f, 0.f}, .accImpulses = {0.f, 0.f}};

        for (const auto& q : contact.ContactPoints) {
            const auto r1 = q - h1->Position;
            const auto r2 = q - h2->Position;

            const auto v1 = h1->Velocity + h1->AngularVelocity * perp(r1);
            const auto v2 = h2->Velocity + h2->AngularVelocity * perp(r2);

            const auto relVel = v2 - v1;
            const auto relVelNormal = relVel.Dot(contact.CollisionNormal);

            if (relVelNormal < 0.0f) {
                // new approaching target

                auto vTarget = -restitution * relVelNormal;
                if (vTarget <=  world->Settings.bounceThreshold) {
                    vTarget = 0.f;
                }

                impulse.restitutionTargets.push_back(vTarget);
            }

        }

    }

    for (size_t i{}; i < ImpulseIterationCount; ++i) {
        for (const auto& contact : preparedContacts) {

            auto& h1 = contact.contactInfo.contact[0];
            auto& h2 = contact.contactInfo.contact[1];

            for (int j{}; i < contact.contactInfo.ContactPoints.size(); ++i) {
                const auto q = contact.contactInfo.ContactPoints[j];

                const auto r1 = q - h1->Position;
                const auto r2 = q - h2->Position;

                const auto v1 = h1->Velocity + h1->AngularVelocity * perp(r1);
                const auto v2 = h2->Velocity + h2->AngularVelocity * perp(r2);

                const auto relVel = v2 - v1;
                const auto relVelNormal = relVel.Dot(contact.contactInfo.CollisionNormal);

                const float effectiveInvMass =
                    getInvMass(h1) +
                    getInvMass(h2) +
                    getInvInertia(h1) * std::pow(r1.Cross(contact.contactInfo.CollisionNormal),2.f) +
                    getInvInertia(h2) * std::pow(r2.Cross(contact.contactInfo.CollisionNormal),2.f)
                ;

                const float dLambda = (contact.restitutionTargets[j] - relVelNormal)/effectiveInvMass;
                const auto lambdaNew = std::max(0.f, contact.accImpulses[j] + dLambda);

                const auto dLambdaApp = lambdaNew - contact.accImpulses[j];
                const auto P = dLambdaApp * contact.contactInfo.CollisionNormal;

                h1->Velocity -= getInvMass(h1) * P;
                h2->Velocity += getInvMass(h2) * P;

                h1->AngularVelocity -= getInvInertia(h1) * -r1.Cross(P);
                h2->AngularVelocity += getInvInertia(h2) * -r2.Cross(P);

            }

        }
    }


}

void PhysicsManager::CorrectPenetrationsPostResolution(const std::vector<SweepManifold>& sweeps) {
    const auto world = GameInstance::Get()->GetWorld();

    std::vector<ContactManifold> contacts;

    for (const auto& sweep : sweeps) {
        contacts.push_back(DelegateContactCheck(sweep.h1, sweep.h2));
    }

    CorrectPenetrations(contacts);
}

void PhysicsManager::ResetForcesAndTorques() {
    const auto world = GameInstance::Get()->GetWorld();

    for (const auto& actor : world->GetAllActors()) {
        actor->hitbox->Forces = Vector2();
        actor->hitbox->Torques = 0.f;
    }
}

#pragma endregion Resolution

void PhysicsManager::Resolve() noexcept {
    LOG(LogType::VITAL, "Resolving PhysicsManager");
}

PhysicsManager::~PhysicsManager() {
}


