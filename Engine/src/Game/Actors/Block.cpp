/** @file Block.cpp */

#include "Actors/Block.hpp"

ARCHIVE_STATIC(Block)

Block::Block() {
    hitbox->Size = Vector2(20, 5);
    hitbox->Movability = HitboxMovability::Static;

    SetUsingSimpleTexture(true);

}