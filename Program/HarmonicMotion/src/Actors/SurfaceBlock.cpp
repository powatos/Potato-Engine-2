/** @file "SurfaceBlock.cpp" */

#include "SurfaceBlock.hpp"

SurfaceBlock::SurfaceBlock() {
    SetHitboxType<BoxHitbox>();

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
    hitbox->Position = pos;
}

void SurfaceBlock::ResizeToCorner(const Vector2& pos) {
    const Vector2& hPos = hitbox->Position;

    Vector2 newSize;

    if (pos.x <= hPos.x) {
        newSize.x = 0;
    } else {
        newSize.x = pos.x - hPos.x;
    }

    if (pos.y >= hPos.y) {
        newSize.y = 0;
    } else {
        newSize.y = hPos.y - pos.y;
    }

    hitbox->Size = newSize;
}
