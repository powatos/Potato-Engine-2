/** @file Enums.hpp */

#pragma once

#include <array>
#include <utility>
#include <string_view>
#include <cstdint>

enum class ProgramState : uint16_t
{
    None = 0,
    ObjectSelected,

    PlacingPivot,

    PlacingRod,
    ResizingRod,

    PlacingSurface,
    ResizingSurface
};

inline constexpr auto ProgramStatePlainText =
    std::to_array<std::pair<ProgramState, std::string_view>>({
        {ProgramState::None, ""},
        {ProgramState::ObjectSelected, "Object Selection"},
        {ProgramState::PlacingPivot, "Placing Pivot"},
        {ProgramState::PlacingRod, "Placing Rod"},
        {ProgramState::ResizingRod, "Resizing Rod"},
        {ProgramState::PlacingSurface, "Placing Surface"},
        {ProgramState::ResizingSurface, "Resizing Surface"}
    }
);

constexpr std::string_view GetProgramStatePlainText(ProgramState state) {
    return ProgramStatePlainText[static_cast<size_t>(state)].second;
}