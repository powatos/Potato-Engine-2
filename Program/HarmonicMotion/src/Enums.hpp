/** @file Enums.hpp */

#pragma once

#include <cstdint>

enum class ProgramState : uint16_t
{
   None,

   PlacingPivot,

   PlacingRod,
   ResizingRod

};