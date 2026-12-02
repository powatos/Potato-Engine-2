/** @file "InputManager.hpp" */
#pragma once

#include "Core/EngineSubsystem.hpp"
#include "Core/Tickable.hpp"
#include "Core/InputController.hpp"
#include "Util/Vector2.hpp"

using BindingMap = std::unordered_map<Keycode, std::vector<InputBinding>, Internal::KeycodeHash>;

class InputManager : public EngineSubsystem<InputManager>, public IInputController, public Tickable
{
    ENGINE_SUBSYSTEM(InputManager)

public:
    void Resolve() noexcept override;
    void BeginPlay() override;

    void RegisterInputBinding(InputBinding binding) override;
    void RegisterInputBinding(std::initializer_list<InputBinding> bindings) override;
    void UnregisterInputBinding(std::string_view deleteName) override;
    void UnregisterAllInputBindings(void* object) override;

    Vector2 GetMousePosition() const override;

private:
    InputManager();
    ~InputManager();

    void UnregisterBindingFrom(BindingMap& map, std::string_view deleteName);
    void UnregisterAllBindingsFrom(BindingMap& map, void* object);
    void FireBinding(BindingMap& map, Keycode key);

    BindingMap InputBindingsStarted;
    BindingMap InputBindingsOngoing;
    BindingMap InputBindingsCompleted;
    BindingMap InputBindingsImpulse;

    std::vector<Keycode> CurrentActiveKeys;

protected:
    void HandleInput();

    virtual void Internal_TickInput(float dt) override;
};