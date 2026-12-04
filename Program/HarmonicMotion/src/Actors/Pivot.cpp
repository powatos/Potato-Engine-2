/** @file "Pivot.cpp" */

#include "Pivot.hpp"

#include "Core/AssetManager.hpp"

Pivot::Pivot() {

    LOG(LogType::INFO, "Pivot spawned");

    SetMovability(ActorMovability::Static);
    SetSimulatingPhysics(false);
    SetCollisionType(CollisionType::Overlap);

    auto* circleTex = AssetManager::Get()->GetAsset<Texture>("Pivot.bmp");
    circleTex->SetKeyColor(Color(0xff'ff'00'ff));

    SetTexture(circleTex);
    SetUsingSimpleTexture(false);

    SetSize(Vector2(4,4));
    SetVisibility(true);

    enabled = false;
}
