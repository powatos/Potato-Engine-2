/** @file "SurfaceBlock.cpp" */

#include "SurfaceBlock.hpp"

SurfaceBlock::SurfaceBlock() {
    SetHitboxType<BoxHitbox>();

    hitbox->showCollisionDebug = true;

    SetUsingSimpleTexture(true);
    simpleColorFill = true;
    simpleColor = Color::BLACK();

    SetVisibility(true);

    hitbox->Size = Vector2(5,5);
    hitbox->Movability = HitboxMovability::Static;
    hitbox->CollisionResponse = CollisionType::Block;
    hitbox->Bounciness = 0;
}

void SurfaceBlock::SetCornerPosition(const Vector2& pos) {
    hitbox->Position = pos + hitbox->Size * Vector2(0.5f, -0.5f);
}

void SurfaceBlock::ResizeToCorner(const Vector2& cornerPos) {
    const Vector2& pos = hitbox->Position;
    const Vector2 tlPos = pos + hitbox->Size * Vector2(-0.5f, 0.5f);

    Vector2 newSize = (cornerPos - tlPos) * Vector2(1.f, -1.f);

    hitbox->Size.x = std::max(newSize.x, 0.f);
    hitbox->Size.y = std::max(newSize.y, 0.f);

    hitbox->Position = tlPos + hitbox->Size * Vector2(0.5f, -0.5f);
}
