
#include <Core/GameInstance.hpp>

#include <Debug/Log.hpp>

#include "PlatformPlayer.hpp"

#include "Core/AssetManager.hpp"
#include "Core/InputController.hpp"
#include "Debug/DebugObjectManager.hpp"
#include "Game/Raycast.hpp"

SET_DEFAULT_SUBCLASS(Player, PlatformPlayer)

PlatformPlayer::PlatformPlayer() : downraycast(Raycast()) {
    hitbox->Bounciness = 1.f;

    SetUsingSimpleTexture(false);

    Texture* tex = AssetManager::Get()->GetAsset<Texture>("Capsule.bmp");
    tex->SetKeyColor(Color(0xff'ff'00'ff));
    SetTexture(tex);

    hitbox->Size = Vector2(5, 10);
    hitbox->Mass = 11.f;

    SetZIndex(5);
}

void PlatformPlayer::BeginPlay() {
    downraycast.SetRay(Vector2(0,10));
    downraycast.Settings.OverrideActorsList.insert(this);
    downraycast.Settings.OverrideActorsType = RaycastOverrideType::Exclude;
    downraycast.showDebug = false;
    downraycast.debugDuration = 1.0;

}

void PlatformPlayer::Tick(float dt) {

    // DebugObjects::Circle(
    //     (),
    //     10,
    //     1
    // );

    // HitResult hit;
    // downraycast.origin = () - Vector2::Up();
    // downraycast.Cast(hit);
    //
    // if (hit.hitActor) {
    //     LOG(LogType::DEBUG, "{}", hit.hitActor->Size.ToString());
    // }

    // LOG(LogType::DEBUG, "{}", ().ToStringF());
}

void PlatformPlayer::OnHit(const HitResult& hitResult) {
    Player::OnHit(hitResult);

}
