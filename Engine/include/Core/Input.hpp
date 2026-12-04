/** @file Input.hpp */
#pragma once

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