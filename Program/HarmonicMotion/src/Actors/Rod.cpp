/** @file "Rod.cpp" */

#include "Rod.hpp"

#include "BlockMass.hpp"
#include "Pivot.hpp"

void Rod::Tick(float dt) {
    Block::Tick(dt);

    if (Head == nullptr || Object == nullptr) { return; }

    if (hitbox->Position != Head->hitbox->Position) {
        hitbox->Position = Head->hitbox->Position;
    }

}

Rod::Rod() {
    Length = 10;
    hitbox->Size = {Length, 0};

    EndPoint = Vector2(Length, 0);

    Head = nullptr;
    Object = nullptr;

}
