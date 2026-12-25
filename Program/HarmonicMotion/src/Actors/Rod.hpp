/** @file "Rod.hpp" */
#pragma once

#include "Actors/Block.hpp"

class BlockMass;
class Pivot;

class Rod : public Block
{

protected:
    void Tick(float dt) override;

public:
    Rod();


    Pivot* Head;
    BlockMass* Object;

    Vector2 EndPoint;
    float Length;
};
