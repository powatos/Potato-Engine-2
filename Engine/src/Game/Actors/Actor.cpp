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


    zIndex = 0;

    bUseSimpleTexture = false;
    simpleColorFill = false;
    simpleColor = Color{};

    ActorTexture = AssetManager::Get()->GetAsset<Texture>(""); // fallbacks to default texture
    transparency = 1.f;

    isInPlay = false;
    Visible = true;
    zIndex = 0;

    hitbox = new BoxHitbox();

}

Actor::Actor(const Actor& other) {

    zIndex = other.zIndex;
    Visible = other.Visible;

    isInPlay = other.isInPlay;

    simpleShape = other.simpleShape;
    simpleColor = other.simpleColor;
    simpleColorFill = other.simpleColorFill;

    transparency = other.transparency;
    ActorTexture = other.ActorTexture; // intended pointer copy

    hitbox = other.hitbox ? other.hitbox->clone() : new BoxHitbox();
}
Actor& Actor::operator=(const Actor& other) {
    if (this == &other) { return *this; }

    zIndex = other.zIndex;
    Visible = other.Visible;

    isInPlay = other.isInPlay;

    simpleShape = other.simpleShape;
    simpleColor = other.simpleColor;
    simpleColorFill = other.simpleColorFill;

    transparency = other.transparency;
    ActorTexture = other.ActorTexture; // intended pointer copy

    hitbox = other.hitbox ? other.hitbox->clone() : new BoxHitbox();

    return *this;
}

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
    delete hitbox;
}

#pragma region Accessors and Mutators

void Actor::ResizeToTexture() {
    // Size = HitboxTexture.GetBoundingBox();
}

bool Actor::isVisible() const {
    return Visible;
}
void Actor::SetVisibility(bool visibility) {
    Visible = visibility;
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


