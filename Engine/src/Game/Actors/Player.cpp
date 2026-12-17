/** @file Player.cpp */

#include "Core/GameInstance.hpp"
#include "Core/InputController.hpp"
#include "Core/PotatoEngine.hpp"

#include "Debug/Log.hpp"
#include "Util/GameplayHelper.hpp"

#include "Actors/Player.hpp"

#include "Game/Raycast.hpp"

Player::Player() {
    hitbox->Size = Vector2(2,2);
    hitbox->Bounciness = 0.6f;
    hitbox->UseAsymmetricGravity = true;
    hitbox->SimulateGravity = true;

    ResizeToTexture();

    autoJumpHeight = 10;
}

void Player::BeginPlay() {
    Actor::BeginPlay();

}

void Player::Tick([[maybe_unused]] float dt) {
    Entity::Tick(dt);

}

void Player::OnHit(const HitResult& hitResult) {
    Entity::OnHit(hitResult);

    // if (autoJumpHeight > 0) {
    //     doAutoJump(hitResult);
    // }

}

void Player::SetAutoJumpHeight(int height) {
    if (height >= 0) {
        autoJumpHeight = height;
    } else {
        LOG(LogType::WARNING, "Invalid auto-jump height tried to set: {}", height);
    }
}
int Player::GetAutoJumpHeight() const {
    return autoJumpHeight;
}

void Player::doAutoJump(const HitResult& hit) {

    // const auto pos = GetPosition();
    // const auto size = GetSize();
    //
    // const auto hitPos = hit.hitPosition;
    //
    // const auto otherPos = hit.hitActor->GetPosition();
    // const auto otherSize = hit.hitActor->GetSize();
    //
    // // uses ternary to avoid sqrt when normalizing
    // const auto feetPos = Vector2(
    //     pos.x > otherPos.x ? pos.x : pos.x + size.x,
    //     pos.y - size.y
    // );
    // const auto targetPos = Vector2{
    //     pos.x > otherPos.x ? otherPos.x + otherSize.x : otherPos.x,
    //     otherPos.y
    // };
    //
    // if (hitPos.x < pos.x || hitPos.x > pos.x + size.x) { return; }
    // if (feetPos.y >= targetPos.y || hitPos.y <= feetPos.y) { return; } // vertical check
    // if (targetPos.y - feetPos.y > static_cast<float>(autoJumpHeight)) {
    //     return;
    // } // max height check
    //
    // HitResult jumpRaycastHit;
    // Raycast(feetPos, targetPos-feetPos, RaycastSettings(
    //     {this, hit.hitActor},
    //     RaycastOverrideType::Exclude
    // )).Cast(jumpRaycastHit);
    //
    // if (jumpRaycastHit.hitActor != nullptr) { return; }
    //
    // AddLocalOffset(targetPos - feetPos);
    //
    // LOG(LogType::DEBUG, "FeetPos: {} | TargetPos: {}", feetPos.ToString(), targetPos.ToString());

}

Player::~Player() {
}

