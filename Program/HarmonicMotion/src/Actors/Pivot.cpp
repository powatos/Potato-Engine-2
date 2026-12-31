/** @file "Pivot.cpp" */

#include "Pivot.hpp"

#include "Core/AssetManager.hpp"

Pivot::Pivot() {

    hitbox->Movability = HitboxMovability::Static;
    hitbox->SimulateGravity = false;
    hitbox->CollisionResponse = CollisionType::Overlap;

    auto* circleTex = AssetManager::Get()->GetAsset<Texture>("Pivot.bmp");
    circleTex->SetKeyColor(Color(0xff'ff'00'ff));

    SetTexture(circleTex);
    SetUsingSimpleTexture(false);

    hitbox->Size = Vector2(4,10);
    SetVisibility(true);

    enabled = false;
}
