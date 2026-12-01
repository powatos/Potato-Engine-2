/** @file PotatoEngine.cpp */

#include <cstdio>
#include <cstdlib>

#include "Core/GameInstance.hpp"
#include "Core/Gamemode.hpp"
#include "Core/EventManager.hpp"
#include "Engine.hpp"
#include "Game/World.hpp"
#include "UI/UIManager.hpp"
#include "Core/TickManager.hpp"
#include "PhysicsManager.hpp"
#include "Core/InputController.hpp"
#include "Util/TimerManager.hpp"
#include "InputManager.hpp"
#include "OutputManager.hpp"

#include "Debug/Log.hpp"

#include <SDL3/SDL.h>

#include "Core/PotatoEngine.hpp"

#include "Core/AssetManager.hpp"
#include "Core/FontManager.hpp"
#include "Debug/DebugObjectManager.hpp"


PotatoEngine::PotatoEngine() {

    /// Cache local log path
    char* prefPath = SDL_GetPrefPath(Internal::EngineGlobals::orgName.c_str() ,Internal::EngineGlobals::appName.c_str());
    logPath = std::string(prefPath);
    SDL_free(prefPath);

    // Setup loggers
    LOG.init(logPath + "debug.log");
    TICKLOG.init(logPath + "ticklog.log");

#ifndef DEBUG_BUILD
    LOG.showTerminalOutput = false;
#endif
    TICKLOG.showTerminalOutput = false;

    LOG(LogType::VITAL, "PotatoEngine constructed");

    /// Initialize low level controllers
    SubsystemStack.push_back( Engine::Once_MakeInstance() );
    SubsystemStack.push_back( TickManager::Once_MakeInstance() );

    /// Initialize IO controllers
    SubsystemStack.push_back( OutputManager::Once_MakeInstance() );
    WindowController = OutputManager::Get();

    WindowController->ShowBootstrapScreen();

    SubsystemStack.push_back( InputManager::Once_MakeInstance() );
    InputController = InputManager::Get();

    /// Initialize asset manager
    SubsystemStack.push_back( AssetManager::Once_MakeInstance() );

    /// Initialize game core classes
    SubsystemStack.push_back( GameInstance::Once_MakeInstance() );

    /// Initialize event controller
    SubsystemStack.push_back( EventManager::Once_MakeInstance() );

    /// Initialize physics controllers
    SubsystemStack.push_back( PhysicsManager::Once_MakeInstance() );

    /// Initialize high level controllers
    SubsystemStack.push_back( UIManager::Once_MakeInstance() );
    SubsystemStack.push_back( TimerManager::Once_MakeInstance() );

    // Initialize debug interfaces
    SubsystemStack.push_back( DebugObjectManager::Once_MakeInstance() );

}

PotatoEngine& PotatoEngine::Get()
{
    static PotatoEngine engine;
    return engine;
}

void PotatoEngine::LoadSubclasses() {

    GameInstance::Get()->LoadSubclasses();
}

void PotatoEngine::BeginPlay(bool autoResolve)
{
    Engine* engine = Engine::Get();

    // Bind exit key (intentional lambda to suppress unregisters)
    InputController->RegisterInputBinding(InputBinding(
        Keycode::Escape, 
        InputType::Impulse, 
        "ExitGame", 
        []() { GameInstance::Get()->RequestShutdown(); }
    ));

    // Dispatch on subsystems
    for (IEngineSubsystem* sys : SubsystemStack) {
        sys->BeginPlay();
    }

    if (autoResolve) {
        TimerManager::Get()->AddTimer(
           "AutoResolve",
           5.0,
           GameInstance::Get(),
           &GameInstance::RequestShutdown
        );
    }

    // Begin engine loop
    WindowController->HideBootstrapScreen();

    engine->main();
}

IInputController* PotatoEngine::GetInputController() {
    return InputController;
}

IWindowController* PotatoEngine::GetWindowController() {
    return WindowController;
}

void PotatoEngine::Resolve() noexcept {
    LOG(LogType::VITAL, "Resolving PotatoEngine (Subsystem stack resolve)");

    while (!SubsystemStack.empty()) {
        SubsystemStack.back()->Resolve();
        SubsystemStack.pop_back();
    }

    LOG(LogType::VITAL, "Subsystem stack resolved");
    LOG(LogType::VITAL, "Detailed log files can be found at {}", logPath.c_str());
}


PotatoEngine::~PotatoEngine() {
}
