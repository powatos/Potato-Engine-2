/** @file "Rod.hpp" */
#pragma once

#include "Actors/Block.hpp"

class MassType;
class Pivot;

class Rod : public Block
{

public:
    Pivot* Head;
    MassType* mass;

};
