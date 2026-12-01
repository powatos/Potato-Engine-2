/** @file Tickable.hpp */
#pragma once

class TickManager;

/**
 * @brief Abstract class that route ticking functionality
 * @note This class \em must be inherited from for object classes that should tick.
 * This class has no inherent functionality.
 * @details `dt` represents the time elapsed since last frame in ms
 * @note Always call base method when overriding: 
 * @code
 * void Class::TickPreInput() {
 *     BaseClass::TickPreInput();
 *     // ...
 * }
 * @endcode
 */
class Tickable 
{
    friend class TickManager;

public:
    Tickable(Tickable&&) noexcept = default;
    Tickable& operator =(Tickable&&) noexcept = default;

protected:
    Tickable(); // protected constructor lets ONLY derived classes call it
    virtual ~Tickable() = 0; // protected destructor stops compiler from allocating new, pure virtual makes abstract

    virtual void TickPreInput(float dt) {} ///< @brief Tick event called prior to the Input step
    virtual void Internal_TickInput(float dt) {}
    virtual void Tick(float dt) {}; ///< @brief Tick event called on the Update step
    virtual void TickPostUpdate(float dt) {} ///< @brief Tick event called after the Update step
    virtual void Internal_TickPhysics(float dt) {}
    virtual void TickPostPhysics(float dt) {} ///< @brief Tick event after the Physics step, and before the Render step
    virtual void Internal_TickRender(float dt) {}
    virtual void TickPostRender(float dt) {} ///< @brief Tick event after the Render step, and before debouncing to the next frame

};
