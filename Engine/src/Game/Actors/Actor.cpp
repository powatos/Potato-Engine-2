/** @file Actor.cpp */

#include <algorithm>

#include "Core/GameInstance.hpp"
#include "Core/EventManager.hpp"
#include "Core/PotatoEngine.hpp"
#include "Game/World.hpp"

#include "Debug/Log.hpp"
#include "Util/Vector2.hpp"

#include "Game/Actor.hpp"

#include "Core/AssetManager.hpp"
#include <utility>


ARCHIVE_STATIC(Actor)

Actor::Actor()
{

    Position = Vector2();
    Size = Vector2();
    Velocity = Vector2();

    Bounciness = 0.f;
    Mass = 10.f;
    SimulatePhysics = true;
    UseAsymmetricGravity = false;
    Movability = ActorMovability::Movable;
    CollisionResponse = CollisionType::Block;

    zIndex = 0;

    bUseSimpleTexture = false;
    simpleColorFill = false;
    simpleColor = Color{};

    ActorTexture = AssetManager::Get()->GetAsset<Texture>(""); // fallbacks to default texture
    transparency = 1.f;

    isInPlay = false;
    Visible = true;

}

// Actor::Actor(const Actor& other) {
//     Position = other.Position;
//     Velocity = other.Velocity;
//     Forces = other.Forces;
//     Size = other.Size;
//
//     Movability = other.Movability;
//     CollisionResponse = other.CollisionResponse;
//
//     zIndex = other.zIndex;
//
//     Bounciness = other.Bounciness;
//     Mass = other.Mass;
//     Visible = other.Visible;
//     SimulatePhysics = other.SimulatePhysics;
//     UseAsymmetricGravity = other.UseAsymmetricGravity;
//
//     isInPlay = other.isInPlay;
//
//     transparency = other.transparency;
//
//
// }
// Actor& Actor::operator=(const Actor& other) {
//     if (this != &other) {
//         Actor _(other);
//         swap_actor(_);
//     }
//
//     return *this;
// }

void Actor::DispatchBeginPlay() {
    if (isInPlay) { return; }
    isInPlay = true;

    BeginPlay();
}

void Actor::BeginPlay() {
    // if (!bUseSimpleTexture && !ActorTexture) {
    //     // if using Texture but it's invalid
    //     LOG(LogType::WARNING, "Actor texture invalid");
    // }

}

void Actor::Tick(float dt) {
    Tickable::Tick(dt);
}

void Actor::OnHit(const HitResult& hitResult) {
    // LOG(LogType::DEBUG, "Actor hit at {} with {} overlap", hitResult.hitPosition.ToString(), hitResult.hitOverlap.ToString());
}

Actor::~Actor() {

}

#pragma region Accessors and Mutators

Vector2 Actor::GetPosition() const { 
    return Position; 
}
void Actor::SetPosition(const Vector2 &position) { 
    Position = position;
}
void Actor::AddLocalOffset(const Vector2& offset) {
    SetPosition(Position + offset);
}

Vector2 Actor::GetSize() const { 
    return Size; 
}
void Actor::SetSize(const Vector2 &size) { 
    Size = size;
}
void Actor::ResizeToTexture() {
    // Size = ActorTexture.GetBoundingBox();
}

bool Actor::isVisible() const {
    return Visible;
}
void Actor::SetVisibility(bool visibility) {
    Visible = visibility;
}

Vector2 Actor::GetVelocity() const { 
    return Velocity; 
}
void Actor::SetVelocity(const Vector2& velocity) { 
    Velocity = velocity;
}
void Actor::AddImpulse(const Vector2& force) {
    Velocity += force;
}

float Actor::GetMass() const {
    return Mass;
}
void Actor::SetMass(float mass) {
    Mass = mass;
}

bool Actor::isSimulatingPhysics() const {
    return SimulatePhysics;
}
void Actor::SetSimulatingPhysics(bool enabled) {
    SimulatePhysics = enabled;
}

Vector2 Actor::GetForces() const {
    return Forces;
}
void Actor::AddForce(const Vector2& force) {
    Forces += force;
}
void Actor::ClearForces() {
    Forces = Vector2(0.f, 0.f);
}

bool Actor::IsUsingAsymmetricGravity() const {
    return UseAsymmetricGravity;
}
void Actor::SetUseAsymmetricGravity(bool useAsymmetricGravity) {
    UseAsymmetricGravity = useAsymmetricGravity;
}

ActorMovability Actor::GetMovability() const {
    return Movability;
}
void Actor::SetMovability(ActorMovability movability) {
    Movability = movability;
}

CollisionType Actor::GetCollisionType() const {
    return CollisionResponse;
}
void Actor::SetCollisionType(CollisionType collisionType) {
    CollisionResponse = collisionType;
}

float Actor::GetBounce() const {
    return Bounciness;
}
void Actor::SetBounce(float bounce) {
    Bounciness = bounce;
}

int Actor::GetZIndex() const {
    return zIndex;
}
void Actor::SetZIndex(int ZIndex) {
    if (zIndex == ZIndex) { return; }

    zIndex = ZIndex;
    GameInstance::Get()->GetWorld()->ReorderActorByZIndex(this);
}

Texture* Actor::GetTexture() const {
    return ActorTexture;
}
void Actor::SetTexture(const std::string& texturePath) {
    ActorTexture = AssetManager::Get()->GetAsset<Texture>(texturePath);
}
void Actor::SetTexture(Texture* texture) {
    ActorTexture = texture;
}

bool Actor::IsUsingSimpleTexture() const {
    return bUseSimpleTexture;
}
void Actor::SetUsingSimpleTexture(bool enabled) {
    bUseSimpleTexture = enabled;
}

float Actor::GetTransparency() const {
    return transparency;
}
void Actor::SetTransparency(float newTransparency) {
    if (newTransparency > 0.f && newTransparency < 1.f) {
        transparency = newTransparency;
    } else {
        LOG(LogType::WARNING, "Attempt to set transparency {}", newTransparency);
    }
}

// void Actor::swap_actor(Actor& other) noexcept {
//     using std::swap;
//
//     swap(Position, other.Position);
//     swap(Velocity, other.Velocity);
//     swap(Forces, other.Forces);
//     swap(Size, other.Size);
//
//     swap(Movability, other.Movability);
//     swap(CollisionResponse, other.CollisionResponse);
//
//     swap(zIndex, other.zIndex);
//
//     swap(Bounciness, other.Bounciness);
//     swap(Mass, other.Mass);
//     swap(Visible, other.Visible);
//     swap(SimulatePhysics, other.SimulatePhysics);
//     swap(UseAsymmetricGravity, other.UseAsymmetricGravity);
//
//     swap(isInPlay, other.isInPlay);
//
//     swap(transparency, other.transparency);
//     swap(bUseSimpleTexture, other.bUseSimpleTexture);
//
//     swap(simpleShape, other.simpleShape);
//
//     swap(simpleColor, other.simpleColor);
//
//     swap(simpleColorFill, other.simpleColorFill);
// }


#pragma endregion


