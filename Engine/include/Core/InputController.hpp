/** @file InputController.hpp */
#pragma once

#include "InputBinding.hpp"

struct Vector2;

/**
 * @brief Interface to manage input binding operations
 */
class IInputController
{
public:
    virtual ~IInputController() = default;

    /**
     * @brief Gets mouse position
     * @returns A two-dimensional vector containing mouse coordinates ((0,0) at top-left corner)
     */
    virtual Vector2 GetMousePosition() const = 0;

    /**
     * @brief Registers a single binding
     * @param binding Binding to register to
     */
    virtual void RegisterInputBinding(InputBinding binding) = 0;
    
    /**
     * @brief Registers list of bindings
     * @details Prefer over RegisterInputBinding(InputBinding) for mass bindings
     * @param bindings List of bindings to register
     */
    virtual void RegisterInputBinding(std::initializer_list<InputBinding> bindings) = 0;
    
    /**
     * @brief Unregisters a single binding
     * @param name Identifier for binding to unregister
     */
    virtual void UnregisterInputBinding(std::string_view name) = 0;
    
    /**
     * @brief Unregisters all bindings tied to an object
     * @param object Object to unregister all bindings for
     */
    virtual void UnregisterAllInputBindings(void* object) = 0;
};