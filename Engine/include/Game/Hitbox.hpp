/** @file Hitbox.hpp */
#pragma once
#include "HitResult.hpp"
#include "Util/Vector2.hpp"

enum class HitboxShape
{
    None,
    Box,
    Circle
};

/**
 * @brief Enum representing movability of a Hitbox
 */
enum class HitboxMovability
{
    Movable, ///< @brief Physics can move hitbox
    Static ///< @brief Hitbox is physics-immovable
};

/**
 * @brief Enum representing collision response of a hitbox
 */
enum class CollisionType
{
    Overlap, ///< @brief Hitbox generates hit events without collision correction
    Block, ///< @brief Hitbox generates hit events with collision correction
    None ///< @brief Hitbox doesn't collide nor generate hit events
};

struct Hitbox
{
    virtual constexpr HitboxShape GetShape() const = 0;

    Hitbox();
    virtual ~Hitbox() = default;

    void AddLocalOffset(const Vector2& offset); /**< @brief Adds to location vector @param offset Offset to add */
    void AddImpulse(const Vector2& impulse); /**< @brief Adds impulse to velocity @param impulse Impulse to add */
    void AddForce(const Vector2& force); /**< @brief Adds force to actor @param force Force to add */
    void ClearForces(); /**< @brief Clears all forces applied to actor */

    Vector2 Position;
    Vector2 Velocity;
    Vector2 Forces;
    Vector2 Size;
    float Torques;
    float AngularVelocity;
    float Rotation;
    
    float Bounciness;
    float Mass;
    float friction_static;
    float friction_kinetic;

    bool SimulateGravity;
    bool UseAsymmetricGravity;
    HitboxMovability Movability;
    CollisionType CollisionResponse;

    bool showCollisionDebug;
    
    void Internal_FireHit(const HitResult& hit);

    virtual Hitbox* clone() const = 0;
};

struct BoxHitbox : Hitbox
{
    constexpr HitboxShape GetShape() const override { return HitboxShape::Box; }

    using Hitbox::Hitbox;

    Hitbox* clone() const override {
        return new BoxHitbox(*this);
    };

};

struct CircleHitbox : Hitbox
{
    constexpr HitboxShape GetShape() const override { return HitboxShape::Circle; }

    using Hitbox::Hitbox;

    float radius;

    Hitbox* clone() const override {
        return new CircleHitbox(*this);
    }
};