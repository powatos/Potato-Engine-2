/** @file Input.hpp */
#pragma once

#include <array>
#include <string_view>

/**
 * @file Input.hpp
 * @brief Global input enum definitions
 */

/**
 * @enum Keycode
 * @brief Enum representing input keys
 * @details Keycode::UNKOWN and Keycode::Mouse are intended for internal use
 */
enum class Keycode
{

    /// NOTE: DO NOT CHANGE ORDERING OF ENUM DECLARATION

    UNKNOWN = 0,

    // ASCII
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,

    // ARROWS

    ArrowRight,
    ArrowLeft,
    ArrowDown,
    ArrowUp,

    // FUNCTION KEYS
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

    // MOUSE
    Mouse1,
    Mouse2,
    Mouse3,
    Mouse4,
    Mouse5,

    MouseScrollUp,
    MouseScrollDown,

    // SPECIAL
    Space,
    Enter,
    Escape,
    Tab,
    Backspace,
    CapsLock,

    // MODIFIERS
    LShift,
    RShift,
    LCtrl,
    RCtrl,
    LAlt,
    RAlt,

    // Other
    Minus,
    Equal,
    Slash,
    Backslash,
    Tilde,
    Comma,
    Period,
    Semicolon,
    Apostrophe,

    LBracket,
    RBracket,

};
namespace Internal
{
    struct KeycodeHash {
        size_t operator ()(const Keycode& key) const noexcept{
            return static_cast<size_t>(key);
        }
    };
}

inline constexpr auto KeycodePlainText =
    std::to_array<std::pair<Keycode, std::string_view>>({
        {Keycode::UNKNOWN, "UNKNOWN"},

        // ASCII
        {Keycode::A, "A"},
        {Keycode::B, "B"},
        {Keycode::C, "C"},
        {Keycode::D, "D"},
        {Keycode::E, "E"},
        {Keycode::F, "F"},
        {Keycode::G, "G"},
        {Keycode::H, "H"},
        {Keycode::I, "I"},
        {Keycode::J, "J"},
        {Keycode::K, "K"},
        {Keycode::L, "L"},
        {Keycode::M, "M"},
        {Keycode::N, "N"},
        {Keycode::O, "O"},
        {Keycode::P, "P"},
        {Keycode::Q, "Q"},
        {Keycode::R, "R"},
        {Keycode::S, "S"},
        {Keycode::T, "T"},
        {Keycode::U, "U"},
        {Keycode::V, "V"},
        {Keycode::W, "W"},
        {Keycode::X, "X"},
        {Keycode::Y, "Y"},
        {Keycode::Z, "Z"},

        {Keycode::Num0, "Num0"},
        {Keycode::Num1, "Num1"},
        {Keycode::Num2, "Num2"},
        {Keycode::Num3, "Num3"},
        {Keycode::Num4, "Num4"},
        {Keycode::Num5, "Num5"},
        {Keycode::Num6, "Num6"},
        {Keycode::Num7, "Num7"},
        {Keycode::Num8, "Num8"},
        {Keycode::Num9, "Num9"},

        // ARROWS
        {Keycode::ArrowRight, "ArrowRight"},
        {Keycode::ArrowLeft, "ArrowLeft"},
        {Keycode::ArrowDown, "ArrowDown"},
        {Keycode::ArrowUp, "ArrowUp"},

        // FUNCTION KEYS
        {Keycode::F1, "F1"},
        {Keycode::F2, "F2"},
        {Keycode::F3, "F3"},
        {Keycode::F4, "F4"},
        {Keycode::F5, "F5"},
        {Keycode::F6, "F6"},
        {Keycode::F7, "F7"},
        {Keycode::F8, "F8"},
        {Keycode::F9, "F9"},
        {Keycode::F10, "F10"},
        {Keycode::F11, "F11"},
        {Keycode::F12, "F12"},

        // MOUSE
        {Keycode::Mouse1, "Mouse1"},
        {Keycode::Mouse2, "Mouse2"},
        {Keycode::Mouse3, "Mouse3"},
        {Keycode::Mouse4, "Mouse4"},
        {Keycode::Mouse5, "Mouse5"},

        {Keycode::MouseScrollUp, "MouseScrollUp"},
        {Keycode::MouseScrollDown, "MouseScrollDown"},

        // SPECIAL
        {Keycode::Space, "Space"},
        {Keycode::Enter, "Enter"},
        {Keycode::Escape, "Escape"},
        {Keycode::Tab, "Tab"},
        {Keycode::Backspace, "Backspace"},
        {Keycode::CapsLock, "CapsLock"},

        // MODIFIERS
        {Keycode::LShift, "LeftShift"},
        {Keycode::RShift, "RightShift"},
        {Keycode::LCtrl, "LeftCtrl"},
        {Keycode::RCtrl, "RightCtrl"},
        {Keycode::LAlt, "LeftAlt"},
        {Keycode::RAlt, "RightAlt"},

        // OTHER
        {Keycode::Minus, "Minus"},
        {Keycode::Equal, "Equal"},
        {Keycode::Slash, "Slash"},
        {Keycode::Backslash, "Backslash"},
        {Keycode::Tilde, "Tilde"},
        {Keycode::Comma, "Comma"},
        {Keycode::Period, "Period"},
        {Keycode::Semicolon, "Semicolon"},
        {Keycode::Apostrophe, "Apostrophe"},

        {Keycode::LBracket, "LeftBracket"},
        {Keycode::RBracket, "RightBracket"}
    }
);

constexpr std::string_view GetKeycodePlainText(Keycode key) {
    return KeycodePlainText[static_cast<size_t>(key)].second;
}

/**
 * @enum InputType
 * @brief Enum representing input states
 */
enum class InputType
{
    Started, ///< @brief Input starts
    Ongoing, ///< @brief Input is active
    Completed, ///< @brief Input ends
    Impulse ///@brief Same as InputType::Started; used for compatibility/usage hinting
};