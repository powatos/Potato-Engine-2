/** @file "SurfaceBlock.hpp" */
#pragma once
#include "Actors/Block.hpp"


class SurfaceBlock : public Block
{
public:
    SurfaceBlock();

    void SetCornerPosition(const Vector2& pos);
    void ResizeToCorner(const Vector2& cornerPos);
};