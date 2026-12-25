/** @file Engine.cpp */

#include <chrono>
#include <thread>
#include <execution>

#include "Core/GameInstance.hpp"
#include "Core/EventManager.hpp"
#include "Core/TickManager.hpp"

#include "Debug/Log.hpp"

#include "Engine.hpp"

#include <SDL3/SDL_timer.h>

#include "OutputManager.hpp"

Engine::Engine() {

    LOG(LogType::VITAL, "Engine constructed");

}

void Engine::BeginPlay() {

}

int Engine::main() {
    namespace stdc = std::chrono;
    using ms = stdc::milliseconds;

    bool FIRST_TICK = true;

    LOG(LogType::VITAL, "Engine main loop started");
    
    GameInstance* Instance = GameInstance::Get();
    const OutputManager* outManager = OutputManager::Get();
    TickManager* tickManager = TickManager::Get();

    const ms idealDelay(static_cast<int>(1000.f / outManager->GetTargetFrameRate()));
    auto lastTick = stdc::steady_clock::now();

    auto lastTickRateCheck = stdc::steady_clock::now();
    int framesSinceLastTickRateCheck = 0;
    constexpr ms tickCounterInterval{500};

    while (Instance->Internal_IsMainTickRunning == true) {
        const auto currentTick = stdc::steady_clock::now();

        const stdc::duration<float> elapsed = currentTick - lastTick;
        lastTick = currentTick;

        float dt = elapsed.count();

        const int tickRate = 1.0/dt;
        TICKLOG(LogType::BARE, "{}", tickRate);

        ++framesSinceLastTickRateCheck;
        if (currentTick >= lastTickRateCheck + tickCounterInterval) {
            const stdc::duration<float> measurementDuration = currentTick - lastTickRateCheck;
            Instance->Internal_tickRate = static_cast<float>(framesSinceLastTickRateCheck)/measurementDuration.count();
            lastTickRateCheck = currentTick;
            framesSinceLastTickRateCheck = 0;
        }

        if (dt >= 0.5f) { dt = 0.5f; } // clamp max dt

        if (FIRST_TICK) {
            FIRST_TICK = false;
            goto FinishTicks;
        }

        {
            tickManager->Fire(dt, TickGroup::PreInput);

            tickManager->Fire(dt, TickGroup::Internal_Input);

            tickManager->Fire(dt, TickGroup::Update);
            tickManager->Fire(dt, TickGroup::PostUpdate);

            tickManager->Fire(dt, TickGroup::Internal_Physics);

            tickManager->Fire(dt, TickGroup::PostPhysics);

            tickManager->Fire(dt, TickGroup::Internal_Render);

            tickManager->Fire(dt, TickGroup::PostRender);
        }

FinishTicks:
        auto end = stdc::steady_clock::now();
        auto tickDuration = stdc::duration_cast<ms>(end - currentTick);

        if (tickDuration >= idealDelay) { continue; } // no sleep if passed ideal tick time

        const auto correctionDelay = duration_cast<stdc::nanoseconds>((idealDelay - tickDuration));

        SDL_DelayPrecise(static_cast<uint64_t>(correctionDelay.count()));

    }
    
    LOG(LogType::VITAL, "Engine main loop finished");

    return 0;
}

void Engine::Resolve() noexcept {
    LOG(LogType::VITAL, "Resolving Engine");
}

Engine::~Engine() {
}