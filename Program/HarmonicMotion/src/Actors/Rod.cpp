/** @file "Rod.cpp" */

#include "Rod.hpp"

#include "MassType.hpp"
#include "Pivot.hpp"

void Rod::Tick(float dt) {
    Block::Tick(dt);

    if (Head == nullptr || Object == nullptr) { return; }

    if (GetPosition() != Head->GetPosition()) {
        SetPosition(Head->GetPosition());
    }

}

Rod::Rod() {
    Length = 10;
    SetSize({Length, 0});

    EndPoint = Vector2(Length, 0);

    Head = nullptr;
    Object = nullptr;

}
