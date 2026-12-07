/** @file "Rod.hpp" */
#pragma once

#include "Actors/Block.hpp"

class MassType;
class Pivot;

class Rod : public Block
{

protected:
    void Tick(float dt) override;

public:
    Rod();


    Pivot* Head;
    MassType* Object;

    Vector2 EndPoint;
    float Length;
};
