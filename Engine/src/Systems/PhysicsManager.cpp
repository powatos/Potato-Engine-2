/** @file PhysicsManager.cpp */

#include "PhysicsManager.hpp"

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

#include <algorithm>

constexpr double ContactEpsilon = 1e-4;

namespace {
    struct SweepManifoldHash {
        std::size_t operator()(const PhysicsManager::SweepManifold& manifold) const noexcept {
            auto hash1 = std::hash<Hitbox*>{}(manifold.h1);
            auto hash2 = std::hash<Hitbox*>{}(manifold.h2);

            return hash1 ^ (hash2 + 0x9e3779b9 + (hash1 << 6) + (hash1 >> 2));
        }
    };
    struct SweepManifoldEqual {
        bool operator()(const PhysicsManager::SweepManifold& m1, const PhysicsManager::SweepManifold& m2) const noexcept {
            return m1.h1 == m2.h1 && m1.h2 == m2.h2;
        }
    };

    using SweepManifoldSet = std::unordered_set<PhysicsManager::SweepManifold, SweepManifoldHash, SweepManifoldEqual>;

    bool IsPairInContacts(const std::vector<PhysicsManager::ContactManifold>& list, Hitbox* h1, Hitbox* h2) {
        return std::ranges::find_if(list, [&](const auto& contact) -> bool {
            return std::ranges::find(contact.contact, h1) != contact.contact.end() &&
                std::ranges::find(contact.contact, h2) != contact.contact.end();
        }) != list.end();
    }

    /// @note for event generation only
    PhysicsManager::SweepManifold ContactToRepresentativeSweep(const PhysicsManager::ContactManifold& contact) {
        if (!contact.isContact || contact.ContactPoints.empty()) { return {.collides = false}; }

        Vector2 averagePos;
        for (const auto& q : contact.ContactPoints) {
            averagePos += q;
        }
        averagePos = averagePos / static_cast<float>(contact.ContactPoints.size());

        float maxPen = 0.f;

        for (const auto& p : contact.Penetrations) {
            maxPen = std::max(maxPen, p);
        }

        return {contact.contact[0], contact.contact[1], 0.f, true, PhysicsManager::DistanceQuery{
            averagePos,
            averagePos,
            contact.CollisionNormal,
            -maxPen,
        }};
    }

    float getMOI(Hitbox* hitbox) {
        // todo: cache
        static constinit float one_twelfth = 1.0 / 12.0;

        float moi;
        switch (hitbox->GetShape()) {
            case HitboxShape::Box: {
                moi = one_twelfth * hitbox->Mass * static_cast<float>(std::pow(hitbox->Size.x, 2) + std::pow(hitbox->Size.y, 2));
                break;
            }
            case HitboxShape::Circle: {
                moi = 0.5f * hitbox->Mass * std::pow(static_cast<CircleHitbox*>(hitbox)->radius, 2);
                break;
            }

            default: {
                moi = 0.f;
            }
        }

        return moi;
    }

    float getInvMass(Hitbox* hitbox) {
        // todo: cache
        if (hitbox->Movability == HitboxMovability::Static) { return 0.f; }

        return 1.f / hitbox->Mass;
    }

    float getInvInertia(Hitbox* hitbox) {
        // todo: cache
        // return 0.f;
        if (hitbox->Movability == HitboxMovability::Static) { return 0.f; }

        return 1.f / getMOI(hitbox);
    }

    Vector2 perp(const Vector2& a) {
        return {a.y, -a.x};
    }

    double CalculateBoundingRadius(const Hitbox* h) {
        // todo: cache
        if (h->GetShape() == HitboxShape::Box) {
            const auto box = static_cast<const BoxHitbox*>(h);
            return 0.5 * std::sqrt(box->Size.x * box->Size.x + box->Size.y * box->Size.y);
        }

        return static_cast<const CircleHitbox*>(h)->radius;
    }

    void GenerateBoxGeometry(const PhysicsManager::HitboxTransform<BoxHitbox>& box, Vector2 (&geometry)[4]) {
        // todo: cache

        const Vector2 halfExtents = box.hitbox->Size / 2;

        Vector2 geo[4] = {
            Vector2{-halfExtents.x, -halfExtents.y}.Rotate(box.rotation) + box.position,
            Vector2{halfExtents.x, -halfExtents.y}.Rotate(box.rotation) + box.position,
            Vector2{halfExtents.x, halfExtents.y}.Rotate(box.rotation) + box.position,
            Vector2{-halfExtents.x, halfExtents.y}.Rotate(box.rotation) + box.position
        };
        std::copy_n(geo, 4, geometry);
    }

    void CalculatePointingAxes(const PhysicsManager::HitboxTransform<BoxHitbox>& b1, const PhysicsManager::HitboxTransform<BoxHitbox>& b2, Vector2 (&axes)[4]) {
        // todo: cache

        Vector2 _axes[] = {
            Vector2::Right().Rotate(b1.rotation), // b1x
            Vector2::Up().Rotate(b1.rotation), // b1y
            Vector2::Right().Rotate(b2.rotation), // b2x
            Vector2::Up().Rotate(b1.rotation) // b2y
        };
        // cache[b1].emplace_back(b2, _axes);
        std::copy_n(_axes, 4, axes);
    }


}

PhysicsManager::PhysicsManager() {
    LOG(LogType::VITAL, "PhysicsManager constructed");

    tickRemaining = 0;
    cachedDownGravity = cachedUpGravity = 0.f;

    CollisionCorrectionIterationCount = 10;
    PenetrationCorrectionIterationCount = 5;
    PenetrationCorrectionFraction = 0.2;

    SweepTOITolerance = 1e-5;

    ImpulseIterationCount = 10;

    MaximumCCDIterationCount = 64;
    MaximumSweepIterationCount = 32;
}

void PhysicsManager::Internal_TickPhysics(float dt) {
    return;
    const World* world = GameInstance::Get()->GetWorld();
    const ActorPool& actorPool = world->GetAllActors();

    tickRemaining = dt;

    cachedDownGravity = world->Settings.downGravity;
    cachedUpGravity = world->Settings.upGravity;

    IntegrateAll(dt);


    SweepManifoldSet TrueOverlapHits;
    SweepManifoldSet TrueBlockHits;

    std::vector<ContactManifold> contacts;
    contacts = FindCurrentBlockingContacts();

    for (const auto& contact : contacts) {
        auto sweep = ContactToRepresentativeSweep(contact);
        if (sweep.collides) { TrueBlockHits.insert(sweep); }
    }

    ResolveCollisions({}, contacts);
    CorrectPenetrations(contacts);

    size_t ccdIterationCount{0};
    while (tickRemaining > 0 && ccdIterationCount++ < MaximumCCDIterationCount) {

        double minToi = std::numeric_limits<double>::max();

        auto currentContacts = FindCurrentBlockingContacts();

        std::vector<SweepManifold> blockingHits;
        std::vector<SweepManifold> overlapsCandidates;

        SweepFutureContacts(minToi, blockingHits, overlapsCandidates, currentContacts);

        if (blockingHits.empty()) {
            for (const auto& sweep : overlapsCandidates) {
                TrueOverlapHits.insert(sweep);
            }

            AdvanceHitboxes(tickRemaining);
            break;
        }

        for (const auto& sweep : overlapsCandidates) {
            if (sweep.toi <= minToi) { TrueOverlapHits.insert(sweep); }
        }

        // tickRemaining is updated in the function
        AdvanceHitboxes(minToi);

        // { // DEBUG
        //     for (const auto& sweep : blockingHits) {
        //         const auto contact =
        //             DelegateContactCheck(sweep.h1, sweep.h2);
        //
        //         LOG(LogType::DEBUG,
        //             "TOI: {:.10f}, Separation: {:.10f}, Contact: {}",
        //             sweep.toi,
        //             sweep.query.signedSeparation,
        //             contact.isContact
        //         );
        //     }
        // }

        auto activeContacts = FindCurrentBlockingContacts();

        for (const auto& contact : activeContacts) {
            auto sweep = ContactToRepresentativeSweep(contact);

            if (sweep.collides) { TrueBlockHits.insert(sweep); }
        }

        ResolveCollisions(blockingHits, activeContacts);
        CorrectPenetrations(activeContacts);

    }

    if (ccdIterationCount >= MaximumCCDIterationCount && tickRemaining > 0.f) {
        LOG(LogType::WARNING, "CCD iteration limit reached with {}s of remaining time!", tickRemaining);
    }

    // try correcting contacts that started penetrating after displacement if persistent rotating contacts are jittering
    // {
    //     auto finalContacts = FindCurrentBlockingContacts();
    //     ResolveCollisions({}, finalContacts);
    //     CorrectPenetrations(finalContacts);
    // }

    ResetForcesAndTorques();

    // queue events
    HitEvents.reserve(2 * TrueBlockHits.size() + TrueOverlapHits.size());
    for (const auto& sweep : std::array{std::views::all(TrueBlockHits), std::views::all(TrueOverlapHits)} | std::views::join) {

        const auto pos = (sweep.query.q1 + sweep.query.q2) / 2;
        const auto d = std::abs(sweep.query.signedSeparation);

        HitEvents.emplace_back(sweep.h1, HitResult{
            .otherHitbox = sweep.h2,
            .hitPosition = pos,
            .hitNormal = -sweep.query.normal,
            .distance = d
        });
        HitEvents.emplace_back(sweep.h2, HitResult{
            .otherHitbox = sweep.h1,
            .hitPosition = pos,
            .hitNormal = sweep.query.normal,
            .distance = d
        });
    }

}

void PhysicsManager::TickPostPhysics(float dt) {
    Tickable::TickPostPhysics(dt);

    for (const auto& [target, event] : HitEvents) {
        target->Internal_FireHit(event);
    }

    HitEvents.clear();

}

#pragma region Distance Queries
// todo: cache/broad-phase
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
    for (int i = 0; i < 4; ++i) {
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

        DistanceQuery result {
            {},
            {},
            smallestAxis,
            -smallestPenetration,
            smallestAxisIndex < 2,
            smallestAxisIndex % 2 == 0
        };

        result.generatedBoxContacts = GenerateBoxContacts(b1, b2, result);
        const auto& points = result.generatedBoxContacts;

        if (!points.empty()) {
            Vector2 q1Sum;
            Vector2 q2Sum;

            for (const auto& point : points) {
                q1Sum += point.p1;
                q2Sum += point.p2;
            }

            const float& ct = static_cast<float>(points.size());

            result.q1 = q1Sum / ct;
            result.q2 = q2Sum / ct;
        } else {
            // shouldn't really happen unless box sizes were weird
            result.q1 = b1.position;
            result.q2 = b2.position;
        }

        return result;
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

    const auto normal = centerDist > 0.f ? d / centerDist : Vector2::Up();

    const auto q1 = c1.position + c1.hitbox->radius * normal;
    const auto q2 = c2.position - c2.hitbox->radius * normal;

    const auto sep = centerDist - (c1.hitbox->radius + c2.hitbox->radius);

    return {q1, q2, normal, sep};
}
#pragma endregion Distance Queries

#pragma region Integration

void PhysicsManager::IntegrateAll(float dt) {
    const World* world = GameInstance::Get()->GetWorld();
    const ActorPool& actorPool = world->GetAllActors();

    for (std::size_t i{}; i < actorPool.size(); ++i) {
        auto* hitbox = actorPool[i]->hitbox;

        // for static hitboxes, set velocities to 0 forcibly to prevent annoying stuff
        if (hitbox->Movability == HitboxMovability::Static) {
            hitbox->Velocity = Vector2{};
            hitbox->AngularVelocity = 0.f;
            continue;
        }

        // clamp massless hitboxes
        if (hitbox->Mass <= 0.f) {
            hitbox->Mass = 1e-5f;
        }

        AddGravityForce(hitbox);
        IntegrateActorVelocity(hitbox, dt);
        IntegrateActorAngularVelocity(hitbox, dt);


    }
}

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

    // displacement step doesn't happen here due to sweeping
}

void PhysicsManager::IntegrateActorAngularVelocity(Hitbox* hitbox, float dt) {
    if (hitbox->Movability == HitboxMovability::Static) { return; }

    const float moi = getMOI(hitbox);

    const float angAccel = (hitbox->Torques / moi) * RAD_TO_DEG;
    const float dw = angAccel * dt;

    hitbox->AngularVelocity += dw;

    // rotation step doesn't happen here due to sweeping
}

#pragma endregion Integration

#pragma region Contacts

auto PhysicsManager::FindCurrentBlockingContacts() -> std::vector<ContactManifold> {
    const World* world = GameInstance::Get()->GetWorld();
    const ActorPool& actorPool = world->GetAllActors();

    std::vector<ContactManifold> contacts;
    for (std::size_t i{}; i < actorPool.size(); ++i) {
        Actor* actor1 = actorPool[i];

        if (const auto h1Response = actor1->hitbox->CollisionResponse; h1Response != CollisionType::Block) { continue; }
        for (std::size_t j{i+1}; j < actorPool.size(); ++j) {
            Actor* actor2 = actorPool[j];

            const auto h2Response = actor2->hitbox->CollisionResponse;
            if (h2Response != CollisionType::Block) { continue; }

            auto contact = DelegateContactCheck(actor1->hitbox, actor2->hitbox);

            if (contact.isContact) {
                contacts.push_back(std::move(contact));
            }
        }
    }

    return contacts;
}

void PhysicsManager::CorrectPenetrations(std::vector<ContactManifold> contacts) {
    const auto world = GameInstance::Get()->GetWorld();

    for (size_t _{}; _ < PenetrationCorrectionIterationCount; ++_) {
        for (const auto& originalContact : contacts) {

            if (!originalContact.isContact) { continue; }

            auto contact = DelegateContactCheck(originalContact.contact[0], originalContact.contact[1]);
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

                if (invEffMass <= 0) { continue; }

                const auto amountCorrectionRequired = std::max(0.f, p - world->Settings.clipAllowed);
                const auto correctionMagnitude = PenetrationCorrectionFraction * amountCorrectionRequired / invEffMass;

                const auto P = correctionMagnitude * contact.CollisionNormal;

                h1->Position -= getInvMass(h1) * P;
                h2->Position += getInvMass(h2) * P;

                h1->Rotation -= RAD_TO_DEG * getInvInertia(h1) * -r1.Cross(P);
                h2->Rotation += RAD_TO_DEG * getInvInertia(h2) * -r2.Cross(P);

            }

        }
    }
}

auto PhysicsManager::GenerateBoxContacts(HitboxTransform<BoxHitbox> b1, HitboxTransform<BoxHitbox> b2, const DistanceQuery& query) -> std::vector<BoxContact> {
    const auto* world = GameInstance::Get()->GetWorld();

    if (query.signedSeparation > 0.f) { return {}; }

    const auto& referenceBox = query.axisFromB1 ? b1 : b2;
    const auto& incidentBox  = query.axisFromB1 ? b2 : b1;

    const Vector2 referenceNormal = query.axisFromB1 ? query.normal : -query.normal;
    const Vector2 referenceHE = referenceBox.hitbox->Size / 2.f;

    const float normalHalfExtent = query.axisFromX ? referenceHE.x : referenceHE.y;
    const float tangentHalfExtent = query.axisFromX ? referenceHE.y : referenceHE.x;

    const Vector2 referenceFaceCenter = referenceBox.position + normalHalfExtent * referenceNormal;
    const Vector2 tangent = perp(referenceNormal);

    const Vector2 f0 = referenceFaceCenter - tangentHalfExtent * tangent;
    const Vector2 f1 = referenceFaceCenter + tangentHalfExtent * tangent;

    Vector2 incidentVerts[4];

    GenerateBoxGeometry(incidentBox, incidentVerts);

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

    if (!clip(0.f, true)) {
        return {};
    }
    if (!clip(L, false)) {
        return {};
    }

    std::vector<BoxContact> contactPoints;
    contactPoints.reserve(2);

    for (const Vector2& q : {q0, q1})
    {
        const float s = (q - f0).Dot(referenceNormal);

        if (s > world->Settings.clipAllowed + ContactEpsilon) { continue; }

        const float penetration = std::max(0.f, -s);

        const Vector2 qRef = q - s * referenceNormal;

        if (query.axisFromB1) {
            contactPoints.emplace_back(qRef, q, penetration);
        } else {
            contactPoints.emplace_back(q, qRef, penetration);
        }
    }

    if (contactPoints.empty())
    {
        LOG(LogType::WARNING,
            "SAT separation: {}, s0: {}, s1: {}, "
            "Reference normal: ({}, {}), "
            "Axis from B1: {}, Axis from X: {}",
            query.signedSeparation,
            (q0 - f0).Dot(referenceNormal),
            (q1 - f0).Dot(referenceNormal),
            referenceNormal.x,
            referenceNormal.y,
            query.axisFromB1,
            query.axisFromX
        );
    }

    return contactPoints;
}

auto PhysicsManager::DelegateContactCheck(Hitbox* h1, Hitbox* h2) -> ContactManifold {
    // todo: cache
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

    const HitboxTransform t1{b1, b1->Position, b1->Rotation};
    const HitboxTransform t2{b2, b2->Position, b2->Rotation};

    const auto result = QueryDistance(t1, t2);

    if (b2->Mass == 11.f && b1->Mass == 12.f) { // DEBUG

        LOG(LogType::DEBUG,
       "ContactCheck: Separation: {}, Generated points: {}",
       result.signedSeparation,
       result.generatedBoxContacts.size()
       );
    }

    if (result.signedSeparation > world->Settings.clipAllowed + ContactEpsilon) { return {.isContact = false}; }

    if (result.signedSeparation > 0.f) {
        const Vector2 q = (result.q1 + result.q2) / 2.f;

        return {
            std::vector{
                static_cast<Hitbox*>(b1),
                static_cast<Hitbox*>(b2)
            },
            result.normal,
            std::vector{(result.q1 + result.q2) / 2.f},
            std::vector{0.f}
        };
    }

    const auto& points = result.generatedBoxContacts;

    if (points.empty()) {
        return {.isContact = false};
    }

    std::vector<Vector2> contactPoints;
    std::vector<float> penetrations;

    for (const auto& point : points)
    {
        contactPoints.push_back((point.p1 + point.p2) / 2.f);
        penetrations.push_back(point.penetration);
    }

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

    const auto* world = GameInstance::Get()->GetWorld();

    const auto result = QueryDistance({box, box->Position, box->Rotation}, {circ, circ->Position, circ->Rotation});
    if (result.signedSeparation > world->Settings.clipAllowed + ContactEpsilon) { return {.isContact = false}; }

    const Vector2 contactPoint = 0.5f * (result.q1 + result.q2);
    const float penetration = std::max(0.f, -result.signedSeparation);

    return { std::vector{static_cast<Hitbox*>(box), static_cast<Hitbox*>(circ)}, result.normal, std::vector{contactPoint}, std::vector{penetration} };
}

auto PhysicsManager::ContactCheck(CircleHitbox* h1, CircleHitbox* h2) -> ContactManifold {

    const auto* world = GameInstance::Get()->GetWorld();

    const auto query = QueryDistance({h1, h1->Position, h1->Rotation}, {h2, h2->Position, h2->Rotation});

    if (query.signedSeparation > world->Settings.clipAllowed + ContactEpsilon) { return {.isContact = false}; }

    // overlap or touching
    return { std::vector{static_cast<Hitbox*>(h1), static_cast<Hitbox*>(h2)}, query.normal, std::vector{(query.q1 + query.q2)/2}, std::vector{std::max(0.f, -query.signedSeparation)} };
}


#pragma endregion Contacts

#pragma region Sweeps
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

void PhysicsManager::SweepFutureContacts(double& currentMinToi, std::vector<SweepManifold>& blockingHits, std::vector<SweepManifold>& overlapsCandidates, const std::vector<ContactManifold>& currentContacts) {
    const World* world = GameInstance::Get()->GetWorld();
    const ActorPool& actorPool = world->GetAllActors();

    for (std::size_t i{}; i < actorPool.size(); ++i) {
        Actor* actor1 = actorPool[i];
        if (actor1->hitbox->CollisionResponse == CollisionType::None) { continue; }

        const bool isH1Overlap = actor1->hitbox->CollisionResponse == CollisionType::Overlap;

        for (std::size_t j{i+1}; j < actorPool.size(); ++j) {
            Actor* actor2 = actorPool[j];
            if (actor2->hitbox->CollisionResponse == CollisionType::None) { continue; }

            const bool isOverlap = actor2->hitbox->CollisionResponse == CollisionType::Overlap || isH1Overlap;

            if (!isOverlap &&  IsPairInContacts(currentContacts, actor1->hitbox, actor2->hitbox)) {
                // persistent blocking contacts handled by contact solver
                continue;
            }

            auto result = DelegateSweep(actor1->hitbox, actor2->hitbox, static_cast<float>(tickRemaining));

            if (!result.collides) { continue; }

            if (isOverlap) {
                overlapsCandidates.push_back(result);
            } else {
                // both blocking

                currentMinToi = std::min(currentMinToi, result.toi);
                blockingHits.push_back(result);

            }

        }
    }

    // removes contacts that were true in earlier iteration but now no longer past tolerance
    std::erase_if(blockingHits, [&](const auto& hit) -> bool {
        return hit.toi > currentMinToi + SweepTOITolerance;
    });
}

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

    DistanceQuery query;

    size_t sweepIterationCount{0};
    while (localTime <= remainingTime && sweepIterationCount++ < MaximumSweepIterationCount) {
        const auto boxCenter = box->Position + box->Velocity * localTime;
        const auto boxRotation = box->Rotation + box->AngularVelocity * localTime;
        const auto h2Center = h2->Position + h2->Velocity * localTime;
        const auto h2Rotation = h2->Rotation + h2->AngularVelocity * localTime;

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
        const float maxBoxSpeed = box->Movability == HitboxMovability::Static ? 0 : std::abs(box->AngularVelocity) * boxBoundRadius * DEG_TO_RAD;
        const float maxh2Speed = h2->Movability == HitboxMovability::Static || h2->GetShape() == HitboxShape::Circle ? 0 : std::abs(h2->AngularVelocity) * h2BoundRadius * DEG_TO_RAD;
        const float relativeLinearVelocityAlongNormal = (box->Velocity - h2->Velocity).Dot(query.normal);

        // upper bound of separating plane closing speed
        const float S = relativeLinearVelocityAlongNormal + maxBoxSpeed + maxh2Speed;

        if (S <= 0) {
            return {box, h2, -1.0, false, query};
        }

        const double timeToCloseGap = (query.signedSeparation - world->Settings.clipAllowed) / S;
        const auto nextTime = localTime + timeToCloseGap;

        if (nextTime > remainingTime) {
            return {box, h2, -1.0, false, query};
        }
        if (nextTime <= localTime) {
            // occurs when timeToCloseGap is very small and precision error doesn't change nextTime reliably; wastes the rest of the iteration count
            // distinguish between collision, no collision, or dt divergence
        }

        localTime += timeToCloseGap;

    }

    if (sweepIterationCount >= MaximumSweepIterationCount && remainingTime > 0.f) {
        LOG(LogType::WARNING, "Sweep iteration limit reached with {}s of remaining time!", remainingTime);
    }

    return {box, h2, -1.0, false, query};
}

auto PhysicsManager::DoSweep(CircleHitbox* h1, CircleHitbox* h2, float t) -> SweepManifold {

    const auto* world = GameInstance::Get()->GetWorld();

    const auto relPos = h2->Position - h1->Position;
    const auto relVel = h2->Velocity - h1->Velocity;
    const auto combinedRadius = h1->radius + h2->radius + world->Settings.clipAllowed;

    // motion is quadratic; discriminant determines contact
    const auto quadratic_a = relVel.Dot(relVel);
    const auto quadratic_b = 2*relPos.Dot(relVel);
    const auto quadratic_c = relPos.Dot(relPos) - std::pow(combinedRadius, 2);
    const auto motionDiscriminant = std::pow(quadratic_b, 2) - 4 * quadratic_a * quadratic_c;

    if (quadratic_c <= 0.0)
    {
        const auto query = QueryDistance(
            HitboxTransform{h1, h1->Position, h1->Rotation},
            HitboxTransform{h2, h2->Position, h2->Rotation}
        );

        return {h1, h2, 0.0, true, query};
    }

    if (quadratic_a == 0.0) { return {.collides = false}; } // no relative center motion
    if (motionDiscriminant < 0) { return {.collides = false}; } // no contact

    const auto t_entry = (-quadratic_b - std::sqrt(motionDiscriminant)) / (2.f * quadratic_a);
    // const auto t_exit = (-quadratic_b + std::sqrt(motionDiscriminant)) / 2 * quadratic_a;

    if (!(t_entry >= 0 && t_entry <= t)) {
        return {.collides = false};
    }

    const auto query = QueryDistance(
        HitboxTransform{
            h1,
            h1->Position + h1->Velocity * t_entry,
            static_cast<float>(h1->Rotation + h1->AngularVelocity * t_entry)
        },
        HitboxTransform{
        h2,
        h2->Position + h2->Velocity * t_entry,
        static_cast<float>(h2->Rotation + h2->AngularVelocity * t_entry)
        }
    );

    return {h1, h2, t_entry, true, query};
}

#pragma endregion Sweeps

#pragma region Resolution

void PhysicsManager::ResolveCollisions(const std::vector<SweepManifold>& blockingHits, const std::vector<ContactManifold>& contacts) {
    const World* world = GameInstance::Get()->GetWorld();

    std::vector<ImpulseContact> preparedContacts;

    const auto resolve = [&](const ContactManifold& contact, bool calculateResTarget) {
        const auto& h1 = contact.contact[0];
        const auto& h2 = contact.contact[1];

        const float restitution = std::sqrt(h1->Bounciness * h2->Bounciness);

        // todo: cache previous impulses for higher accuracy convergence, lower jittering
        auto& impulse = preparedContacts.emplace_back(contact, std::vector(contact.ContactPoints.size(), 0.f), std::vector(contact.ContactPoints.size(), 0.f));

        if (!calculateResTarget) {
            return;
        }

        for (size_t j{0}; j < contact.ContactPoints.size(); ++j) {
            const auto& q = contact.ContactPoints[j];

            const auto r1 = q - h1->Position;
            const auto r2 = q - h2->Position;

            const auto v1 = h1->Velocity + (h1->AngularVelocity * DEG_TO_RAD) * perp(r1);
            const auto v2 = h2->Velocity + (h2->AngularVelocity * DEG_TO_RAD) * perp(r2);

            const auto relVel = v2 - v1;
            const auto relVelNormal = relVel.Dot(contact.CollisionNormal);

            if (relVelNormal < -world->Settings.bounceThreshold) {
                // new approaching target
                impulse.restitutionTargets[j] = -restitution * relVelNormal;
            }

        }
    };


    for (auto& sweep : blockingHits) {
        auto contact = DelegateContactCheck(sweep.h1, sweep.h2);
        if (!contact.isContact) { continue; }

        resolve(contact, true);
    }
    for (auto& contact : contacts) {
        Hitbox* h1 = contact.contact[0];
        Hitbox* h2 = contact.contact[1];

        const bool isNewImpact = std::ranges::any_of(blockingHits, [&](const SweepManifold& sweep) -> bool {
            return (sweep.h1 == h1 && sweep.h2 == h2) ||
                (sweep.h1 == h2 && sweep.h2 == h1);
            }
        );

        if (!isNewImpact && contact.isContact) {
            resolve(contact, false);
        }
    }

    for (size_t i{}; i < ImpulseIterationCount; ++i) {
        for (auto& contact : preparedContacts) {

            auto& h1 = contact.contactInfo.contact[0];
            auto& h2 = contact.contactInfo.contact[1];

            for (int j{}; j < contact.contactInfo.ContactPoints.size(); ++j) {
                const auto q = contact.contactInfo.ContactPoints[j];

                const auto r1 = q - h1->Position;
                const auto r2 = q - h2->Position;

                const auto v1 = h1->Velocity + (h1->AngularVelocity * DEG_TO_RAD) * perp(r1);
                const auto v2 = h2->Velocity + (h2->AngularVelocity * DEG_TO_RAD) * perp(r2);

                const auto relVel = v2 - v1;
                const auto relVelNormal = relVel.Dot(contact.contactInfo.CollisionNormal);

                const float effectiveInvMass =
                    getInvMass(h1) +
                    getInvMass(h2) +
                    getInvInertia(h1) * std::pow(r1.Cross(contact.contactInfo.CollisionNormal),2.f) +
                    getInvInertia(h2) * std::pow(r2.Cross(contact.contactInfo.CollisionNormal),2.f)
                ;

                if (effectiveInvMass <= 0.f) {
                    continue;
                }

                const float dLambda = (contact.restitutionTargets[j] - relVelNormal)/effectiveInvMass;
                const auto lambdaOld = contact.accImpulses[j];
                const auto lambdaNew = std::max(0.f, contact.accImpulses[j] + dLambda);

                const auto dLambdaApp = lambdaNew - lambdaOld;
                const auto P = dLambdaApp * contact.contactInfo.CollisionNormal;

                contact.accImpulses[j] = lambdaNew;

                h1->Velocity -= getInvMass(h1) * P;
                h2->Velocity += getInvMass(h2) * P;

                h1->AngularVelocity -= RAD_TO_DEG * getInvInertia(h1) * -r1.Cross(P);
                h2->AngularVelocity += RAD_TO_DEG * getInvInertia(h2) * -r2.Cross(P);

            }

        }
    }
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


