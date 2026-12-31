
#include "Game/Hitbox.hpp"

Hitbox::Hitbox() {
    Position = Vector2();
    Size = Vector2();
    Velocity = Vector2();

    Torques = 0.f;
    AngularVelocity = 0.f;
    Rotation = 0.f;

    Bounciness = 0.f;
    Mass = 10.f;
    SimulateGravity = true;
    UseAsymmetricGravity = false;
    Movability = HitboxMovability::Movable;
    CollisionResponse = CollisionType::Block;

    showCollisionDebug = false;

    friction_kinetic = 0.f;
    friction_static = 0.f;

}

void Hitbox::AddLocalOffset(const Vector2& offset) {
    Position += offset;
}

void Hitbox::AddImpulse(const Vector2& impulse) {
    Velocity += impulse;
}

void Hitbox::AddForce(const Vector2& force) {
    Forces += force;
}
void Hitbox::ClearForces() {
    Forces = Vector2(0.f, 0.f);
}

void Hitbox::Internal_FireHit(const HitResult& hit) {
    // forward to actor
}

