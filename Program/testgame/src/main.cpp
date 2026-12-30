
#include <Core/GameInstance.hpp>
#include <Core/PersistentLevel.hpp>
#include <Core/EventManager.hpp>
#include <Core/InputController.hpp>
#include <Core/PotatoEngine.hpp>
#include <Actors/Block.hpp>
#include <Actors/Player.hpp>
#include <Game/World.hpp>
#include <Widgets/DebugInfo.hpp>
#include <Core/Texture.hpp>

#include <Debug/Log.hpp>
#include <Util/Vector2.hpp>

#include <memory>

#include "Core/IWindowController.hpp"
#include "UI/TextElement.hpp"
#include "UI/UIManager.hpp"
#include "Util/GameplayUtil.hpp"
#include "Util/TimerManager.hpp"

PROJECT("testgame")

int main()
{
    /// ENGINE SETUP
    PotatoEngine& engine = PotatoEngine::Get();
    engine.LoadSubclasses();

    GameInstance* instance = GameInstance::Get();

    IWindowController* windowController = PotatoEngine::GetWindowController();
    windowController->SetTargetFrameRate(120.f);
    windowController->SetBackgroundColor(Color(0x00, 0xaa, 0xff, 0xff));
    // screenController->SetScreenResolution(Vector2(100,100));
    windowController->SetRescaleMode(WindowRescaleMode::Letterbox);
    windowController->SetWindowMode(WindowMode::Windowed);

    /// LEVEL SETUP
    [[maybe_unused]] World* world = instance->GetWorld();
    world->Settings.Size.x *= 2;

    PersistentLevel level("save1.json");
    level.LoadStaticActors();

    world->Settings.enableDefaultWalls = true;

    auto b = world->SpawnActor<Block>(Vector2(25,15));
    b->hitbox->Size = {10,15};
    b->SetVisibility(true);
    b->SetZIndex(2);
    b->hitbox->SimulateGravity = true;
    b->hitbox->Mass = 12.f;
    b->hitbox->Movability = HitboxMovability::Static;

    /// PLAYER SETUP
    PlayerController* playerController = instance->GetPlayerController();
    Player* player = playerController->GetPlayer();
    player->hitbox->Position = Vector2(0,100);

    /// UI SETUP
    UIManager* uim = UIManager::Get();
    
    /// DEBUG
    auto* debugInfoWidget = uim->AddUI<DebugInfo>("W_DebugInfo");
    PotatoEngine::GetInputController()->RegisterInputBinding(InputBinding(
        Keycode::T,
        InputType::Impulse,
        "ToggleDebugInfo",
        debugInfoWidget,
        &DebugInfo::ToggleVisibility
    ));
    PotatoEngine::GetInputController()->RegisterInputBinding(InputBinding(
        Keycode::Y,
        InputType::Ongoing,
        "ToggleDebugInfo",
        []() -> void {
            auto e = dynamic_cast<TextElement*>(UIManager::Get()->GetUI("PlayerPosText"));
            e->SetPtSize(e->GetPtSize() + 1);
        }
    ));
    PotatoEngine::GetInputController()->RegisterInputBinding(InputBinding(
        Keycode::R,
        InputType::Ongoing,
        "ResetPosition",
        []() -> void {
            auto p = GameInstance::Get()->GetPlayerController()->GetPlayer();
            p->hitbox->Position = Vector2(10, 10);
            LOG(LogType::DEBUG, "Reset Position!");
        }
    ));

    /// PLAY
    engine.BeginPlay();

    engine.Resolve();

    return 0; 
}


