/** @file PhysicsManager.cpp */

#include <limits>
#include <unordered_map>

#include "Game/Actor.hpp"
#include "Game/Hitbox.hpp"
#include "Core/GameInstance.hpp"
#include "Game/HitResult.hpp"

#include "Util/GameplayHelper.hpp"
#include "Debug/Log.hpp"

#include "PhysicsManager.hpp"

namespace {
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
        return a.y * b.x - b.y * a.x;
    }

    double CalculateBoundingRadius(const Hitbox* h) {
        if (h->GetShape() == HitboxShape::Box) {
            const auto box = static_cast<const BoxHitbox*>(h);
            return 0.5 * std::sqrt(box->Size.x * box->Size.x + box->Size.y * box->Size.y);
        }

        return static_cast<const CircleHitbox*>(h)->radius;
    }


}

PhysicsManager::PhysicsManager() {
    LOG(LogType::VITAL, "PhysicsManager constructed");

    tickClock = tickRemaining = 0;
    cachedDownGravity = cachedUpGravity = 0.f;

    CollisionCorrectionIterationCount = 10;
    PenetrationCorrectionIterationCount = 5;
    PenetrationCorrectionFraction = 0.2;

}

void PhysicsManager::Internal_TickPhysics(float dt) {
    return;
    const World* world = GameInstance::Get()->GetWorld();
    const ActorPool& actorPool = world->GetAllActors();

    tickClock = 0;
    tickRemaining = dt;

    cachedDownGravity = world->Settings.downGravity;
    cachedUpGravity = world->Settings.upGravity;

    for (std::size_t i{}; i < actorPool.size(); ++i) {
        Actor* actor1 = actorPool[i];

        AddGravityForce(actor1->hitbox);
        IntegrateActorVelocity(actor1->hitbox, dt);

        // note: broadphase not implemented

        const auto h1Response = actor1->hitbox->CollisionResponse;

        if (h1Response != CollisionType::Block) { continue; }
        for (std::size_t j{i+1}; j < actorPool.size(); ++j) {
            Actor* actor2 = actorPool[j];

            const auto h2Response = actor2->hitbox->CollisionResponse;
            if (h2Response != CollisionType::Block) { continue; }

            DelegateContactCheck(actor1->hitbox, actor2->hitbox);
        }
    }

    CorrectCollisions();
    CorrectPenetrations(world->Settings.clipAllowed);

    while (tickRemaining > 0) {

        for (std::size_t i{}; i < actorPool.size(); ++i) {
            Actor* actor1 = actorPool[i];
            if (actor1->hitbox->CollisionResponse == CollisionType::None) { continue; }

            for (std::size_t j{i+1}; j < actorPool.size(); ++j) {
                Actor* actor2 = actorPool[j];
                if (actor2->hitbox->CollisionResponse == CollisionType::None) { continue; }

                DelegateSweep(actor1->hitbox, actor2->hitbox, tickClock);

            }
        }



    }

}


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

#pragma endregion

#pragma region Contacts

void PhysicsManager::CorrectCollisions() {
    for (std::size_t _{}; _ < CollisionCorrectionIterationCount; ++_) {
        for (auto& contact : allContacts) {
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

                const auto c1 = crossCW(r1, contact.CollisionNormal);
                const auto c2 = crossCW(r2, contact.CollisionNormal);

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

                h1->AngularVelocity -= getInvInertia(h1) * crossCW(r1, impulseVector);
                h1->AngularVelocity += getInvInertia(h1) * crossCW(r2, impulseVector);

            }

        }
    }
}

void PhysicsManager::CorrectPenetrations(const float clipAllowed) {
    for (size_t _{}; _ < PenetrationCorrectionIterationCount; ++_) {
        for (const auto& contact : allContacts) {

            for (size_t i{}; i < contact.Penetrations.size(); ++i) {
                const auto& q = contact.ContactPoints[i];
                const auto p = contact.Penetrations[i];
                const auto& h1 = contact.contact[0];
                const auto& h2 = contact.contact[1];

                const auto r1 = q - h1->Position;
                const auto r2 = q - h2->Position;

                const auto c1 = crossCW(r1, contact.CollisionNormal);
                const auto c2 = crossCW(r2, contact.CollisionNormal);

                // normal inverse effective mass (mass on normal), 0 for static hitboxes
                const auto invEffMass = getInvMass(h1) + getInvMass(h2) + getInvInertia(h1)*c1*c1 + getInvInertia(h2)*c2*c2;


                const auto amountCorrectionRequired = std::max(0.f, p - clipAllowed);
                const auto correctionMagnitude = PenetrationCorrectionFraction * amountCorrectionRequired / invEffMass;

                h1->Position -= getInvMass(h1) * correctionMagnitude * contact.CollisionNormal;
                h2->Position += getInvMass(h2) * correctionMagnitude * contact.CollisionNormal;

                h1->Rotation -= getInvInertia(h1) * crossCW(r1, contact.CollisionNormal);
                h2->Rotation += getInvInertia(h2) * crossCW(r2, contact.CollisionNormal);




            }

        }
    }
}

void PhysicsManager::DelegateContactCheck(Hitbox* h1, Hitbox* h2) {
    switch (h1->GetShape()) {
        case HitboxShape::Box: {
            if (h2->GetShape() == HitboxShape::Box) {
                ContactCheck(static_cast<BoxHitbox*>(h1), static_cast<BoxHitbox*>(h2));
            } else {
                ContactCheck(static_cast<BoxHitbox*>(h1), static_cast<CircleHitbox*>(h2));
            }
        }
        case HitboxShape::Circle: {
            if (h2->GetShape() == HitboxShape::Box) {
                ContactCheck(static_cast<BoxHitbox*>(h2), static_cast<CircleHitbox*>(h1));
            } else {
                ContactCheck(static_cast<CircleHitbox*>(h1), static_cast<CircleHitbox*>(h2));
            }
        }
        default: return;
    }
}

void PhysicsManager::ContactCheck(BoxHitbox* b1, BoxHitbox* b2) {
    // instantaneous SAT using rotated vertices

    const World* world = GameInstance::Get()->GetWorld();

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
    const Vector2 axes[] = {
        Vector2{ static_cast<float>(std::cos(b1->Rotation * PI/180)) , static_cast<float>(-std::sin(b1->Rotation * PI/180)) }, // b1x
        Vector2{ static_cast<float>(std::sin(b1->Rotation * PI/180)) , static_cast<float>(std::cos(b1->Rotation * PI/180))}, // b1y
        Vector2{ static_cast<float>(std::cos(b2->Rotation * PI/180)) , static_cast<float>(-std::sin(b2->Rotation * PI/180)) }, // b2x
        Vector2{ static_cast<float>(std::sin(b2->Rotation * PI/180)) , static_cast<float>(std::cos(b2->Rotation * PI/180))} // b2y
    };


    float smallestSeperation = std::numeric_limits<float>::max();
    Vector2 smallestSeperationAxis;

    bool smallestAxisFromB1 = true;
    bool smallestAxisFromX = true;

    int i = 0;
    for (const auto& axis : axes) {

        float minb1; float minb2 = minb1 = std::numeric_limits<float>::max();
        float maxb1; float maxb2 = maxb1 = std::numeric_limits<float>::min();

        for (const auto& vert : b1Verts) {
            const float p = vert.Dot(axis);

            if (p < minb1) { minb1 = p; }
            if (p > maxb1) { maxb1 = p; }
        }
        for (const auto& vert : b2Verts) {
            const float p = vert.Dot(axis);

            if (p < minb2) { minb2 = p; }
            if (p > maxb2) { maxb2 = p; }
        }

        if ( maxb1 < minb2 || maxb2 < minb1 ) {
            // interval seperated on AT LEAST 1 AXIS
            return;
        }

        const float posCorrection = maxb1 - minb2;
        const float negCorrection = maxb2 - minb1;

        const float penetration = std::min(posCorrection, negCorrection);
        if (penetration < smallestSeperation) {
            smallestSeperation = penetration;
            smallestSeperationAxis = posCorrection <= negCorrection ? axis : -axis;

            smallestAxisFromB1 = (i <= 1);
            smallestAxisFromX = (i == 0 || i == 2);
        }

        ++i;
    }

    auto contactClip = RectContactClip(b1, b2);

    const auto normal = (smallestAxisFromB1) ? smallestSeperationAxis : -smallestSeperationAxis;

    Hitbox* referenceHitbox = (smallestAxisFromB1) ? b1 : b2;

    const auto& referenceHitboxHE = (smallestAxisFromB1) ? b1HalfExtents : b2HalfExtents;

    const auto referenceFaceCenter = referenceHitbox->Position + (smallestAxisFromX ? referenceHitboxHE.x : referenceHitboxHE.y) * normal;
    const auto referenceFaceTangent = perp(normal);

    // vertices of incident face
    const auto f0 = referenceFaceCenter - (smallestAxisFromX ? referenceHitboxHE.y : referenceHitboxHE.x) * normal;
    const auto f1 = referenceFaceCenter + (smallestAxisFromX ? referenceHitboxHE.y : referenceHitboxHE.x) * normal;


    Hitbox* incidentHitbox = (smallestAxisFromB1) ? b2 : b1;
    const auto& incidentHitboxHE = (smallestAxisFromB1) ? b2HalfExtents : b1HalfExtents;

    const auto& incidentHitboxVerts = (smallestAxisFromB1) ? b2Verts : b1Verts;

    float smallestDot = std::numeric_limits<float>::max();
    Vector2 incidentEdgeNormal;

    for (const auto& vert : incidentHitboxVerts) {
        // edges: 0-1 1-2 2-3 3-0
        for (size_t i{}; i < 3; ++i) {
            const auto v1 = b2Verts[i];
            const auto v2 = b2Verts[(i + 1) % 3];
            const auto edge = v2 - v1;

            const auto edgeNormal = perp(edge);

            const auto dot = edgeNormal.Dot(normal);
            if (dot < smallestDot) {
                smallestDot = dot;
                incidentEdgeNormal = edgeNormal;
            }
        }
    }

    const auto incidentFaceCenter = incidentHitbox->Position + (smallestAxisFromX ? incidentHitboxHE.x : incidentHitboxHE.y) * normal;

    auto q0 = incidentFaceCenter - (smallestAxisFromX ? incidentHitboxHE.y : incidentHitboxHE.x) * incidentEdgeNormal;
    auto q1 = incidentFaceCenter + (smallestAxisFromX ? incidentHitboxHE.y : incidentHitboxHE.x) * incidentEdgeNormal;

    const auto referenceFaceLength = (f1 - f0).Magnitude();

    auto u0 = (q0 - f0).Dot(referenceFaceTangent);
    auto u1 = (q1 - f0).Dot(referenceFaceTangent);
    // u is incident vertex projected onto reference face, so a valid vertex should satisfy 0 <= u <= L

    if (u0 < 0 && u1 < 0) { return; }
    if (u0 > referenceFaceLength && u1 > referenceFaceLength) { return; }

    bool recalculateProjections = false;
    {
        const auto lambda = (0 - u0) / (u1 - u0);
        const auto qNew = q0 + lambda * (q1 - q0);

        if (u0 < 0 && u1 >= 0) {
            q0 = qNew;
            recalculateProjections = true;
        } else if (u1 < 0 && u0 >= 0) {
            q1 = qNew;
            recalculateProjections = true;
        }
    }

    if (recalculateProjections) {
        u0 = (q0 - f0).Dot(referenceFaceTangent);
        u1 = (q1 - f0).Dot(referenceFaceTangent);
    }

    {
        const auto lambda = (referenceFaceLength - u0) / (u1 - u0);
        const auto qNew = q0 + lambda * (q1 - q0);

        if (u0 > referenceFaceLength && u1 <= referenceFaceLength) {
            q0 = qNew;
        } else if (u1 > referenceFaceLength && u0 <= referenceFaceLength) {
            q1 = qNew;
        }
    }

    // q0 and q1 are endpoints of clipped incident segment
    const auto s0 = (q0 - f0).Dot(normal);
    const auto s1 = (q1 - f0).Dot(normal);

    // s>0: point outside ref face
    // s=0: point on ref face
    // s<0: point penetrates reference face

    Vector2 cP0, cP1;
    float p0; float p1 = p0 = -1.f;

    if (s0 <= world->Settings.clipAllowed) {
        p0 = std::max(0.f, -s0);

        const auto Q0_ref = q0 - s0*normal;
        cP0 = (q0 + Q0_ref)/2;
    }

    if (s1 <= world->Settings.clipAllowed) {
        p1 = std::max(0.f, -s1);

        const auto Q1_ref = q1 - s1*normal;
        cP1 = (q1 + Q1_ref)/2;
    }

    if (p0 < 0) {
        if (p1 < 0) {
            return;
        }

        allContacts.emplace_back(std::vector{static_cast<Hitbox*>(b1), static_cast<Hitbox*>(b2)}, smallestSeperationAxis, std::vector{cP1}, std::vector{p1});
    } else {
        if (p1 < 0) {
            allContacts.emplace_back(std::vector{static_cast<Hitbox*>(b1), static_cast<Hitbox*>(b2)}, smallestSeperationAxis, std::vector{cP0}, std::vector{p0});
        } else {
            allContacts.emplace_back(std::vector{static_cast<Hitbox*>(b1), static_cast<Hitbox*>(b2)}, smallestSeperationAxis, std::vector{cP0, cP1}, std::vector{p0, p1});
        }
    }
}

void PhysicsManager::ContactCheck(BoxHitbox* box, CircleHitbox* circ) {
    const Vector2 halfExtents = box->Size / 2;
    const Vector2 d = box->Position - circ->Position;

    const Vector2 localCirclePos = d.Rotate(-box->Rotation);
    const Vector2 closestPoint = Vector2{
        std::max(-halfExtents.x, std::min(closestPoint.x, halfExtents.x)),
        std::max(-halfExtents.y, std::min(closestPoint.y, halfExtents.y))
    };

    const float circleToBoxDistance = (localCirclePos - closestPoint).Magnitude();


    if (circleToBoxDistance > 0.f) {
        const float seperationDistance = circleToBoxDistance - circ->radius;
        if (seperationDistance > 0.f) { return; }


        const Vector2 normal = ((localCirclePos - closestPoint) / circleToBoxDistance).Rotate(box->Rotation);
        const Vector2 contactPoint = circ->Position - normal * circ->radius;

        allContacts.emplace_back(std::vector{static_cast<Hitbox*>(box), static_cast<Hitbox*>(circ)}, normal, std::vector{contactPoint}, std::vector{-seperationDistance});
        return;
    }

    const Vector2 nearestFace = halfExtents - localCirclePos.Abs();

    Vector2 normal;
    Vector2 boxPoint;

    if (nearestFace.x < nearestFace.y) {
        // nearest is vertical face

        normal = {static_cast<float>(getSign(localCirclePos.x)), 0};
        boxPoint = {static_cast<float>(getSign(nearestFace.x))*halfExtents.x, localCirclePos.y};

    } else {
        // nearest is horizontal face

        normal = {0, static_cast<float>(getSign(localCirclePos.y))};
        boxPoint = {localCirclePos.x, static_cast<float>(getSign(nearestFace.y))*halfExtents.y};

    }

    const float penetration = circ->radius + std::min(nearestFace.x, nearestFace.y);
    const Vector2 circleContactPoint = circ->Position - normal * circ->radius;

    const Vector2 contactPoint = 0.5 * (circleContactPoint + boxPoint);

    allContacts.emplace_back(std::vector{static_cast<Hitbox*>(box), static_cast<Hitbox*>(circ)}, normal, std::vector{contactPoint}, std::vector{penetration});
}

void PhysicsManager::ContactCheck(CircleHitbox* h1, CircleHitbox* h2) {

    const Vector2 d = h2->Position - h1->Position;
    const float dMagnitude = d.Magnitude();

    const float surfaceSeperation = dMagnitude - (h1->radius + h2->radius);

    if (surfaceSeperation <= 0.f) {
        // overlap or touching

        const Vector2 normal = d / dMagnitude;
        const Vector2 contactPoint = h1->Position + normal * h1->radius;

        allContacts.emplace_back(std::vector{static_cast<Hitbox*>(h1), static_cast<Hitbox*>(h2)}, normal, std::vector{contactPoint}, std::vector{-surfaceSeperation});
    }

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

#pragma endregion

#pragma region Sweeps

void PhysicsManager::DelegateSweep(Hitbox* h1, Hitbox* h2, float t) {

    switch (h1->GetShape()) {
        case HitboxShape::Box: {
            if (h2->GetShape() == HitboxShape::Box) {
                DoSweep(static_cast<BoxHitbox*>(h1), static_cast<BoxHitbox*>(h2), t);
            } else {
                DoSweep(static_cast<BoxHitbox*>(h1), static_cast<CircleHitbox*>(h2), t);
            }
        }
        case HitboxShape::Circle: {
            if (h2->GetShape() == HitboxShape::Box) {
                DoSweep(static_cast<BoxHitbox*>(h2), static_cast<CircleHitbox*>(h1), t);
            } else {
                DoSweep(static_cast<CircleHitbox*>(h1), static_cast<CircleHitbox*>(h2), t);
            }
        }
        default: return;
    }

}

auto PhysicsManager::DoSweep(BoxHitbox* box, Hitbox* h2, float t) -> SweepManifold {

    const auto boxBoundRadius = CalculateBoundingRadius(box);
    const auto h2BoundRadius = CalculateBoundingRadius(h2);

    double localTime = 0.0;
    double allowedTrialTime = tickRemaining;

    const auto boxCenter = box->Position + box->Velocity * localTime;
    const auto boxRotation = box->Rotation + box->AngularVelocity * localTime;
    const auto h2Center = h2->Position + h2->Velocity * localTime;
    const auto h2Rotation = h2->Rotation + h2->AngularVelocity * localTime;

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

    if (!(0.0 <= t_entry && t_entry <= tickRemaining)) { return {}; } // enters outside current tick time

    return {h1, h2, t_entry, true};
}

#pragma endregion

void PhysicsManager::Resolve() noexcept {
    LOG(LogType::VITAL, "Resolving PhysicsManager");
}

PhysicsManager::~PhysicsManager() {
}


