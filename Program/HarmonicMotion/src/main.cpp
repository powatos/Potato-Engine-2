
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

#include "HarmonicGm.hpp"
#include "Core/IWindowController.hpp"
#include "UI/KeybindsDisplay.hpp"
#include "UI/SelectionInfo.hpp"
#include "UI/StateDisplay.hpp"
#include "UI/TextElement.hpp"
#include "UI/UIManager.hpp"
#include "Util/GameplayUtil.hpp"
#include "Util/TimerManager.hpp"

PROJECT("HarmonicMotion")

int main()
{
    /// ENGINE SETUP
    PotatoEngine& engine = PotatoEngine::Get();
    engine.LoadSubclasses();

    GameInstance* instance = GameInstance::Get();

    IWindowController* windowController = PotatoEngine::GetWindowController();
    windowController->SetTargetFrameRate(60.f);
    windowController->SetBackgroundColor(Color(0x00, 0xaa, 0xff, 0xff));
    windowController->SetRescaleMode(WindowRescaleMode::Letterbox);
    windowController->SetWindowMode(WindowMode::Windowed);

    /// LEVEL SETUP
    [[maybe_unused]] World* world = instance->GetWorld();
    world->Settings.enableDefaultWalls = true;
    world->Settings.doGravity = false;

    /// PLAYER SETUP
    PlayerController* playerController = instance->GetPlayerController();
    Player* player = playerController->GetPlayer();
    player->SetUsingSimpleTexture(true);
    player->simpleColor = Color::BLANK();
    player->hitbox->CollisionResponse = CollisionType::None;
    player->hitbox->SimulateGravity = false;

    /// UI SETUP
    UIManager* uim = UIManager::Get();

    auto* stateDisplay = uim->AddUI<StateDisplay>("StateDisplay");
    auto* keybindsDisplay = uim->AddUI<KeybindsDisplay>("KeybindsDisplay");
    auto* infoDisplay = uim->AddUI<SelectionInfo>("SelectionInfo");

    /// DEBUG
    auto* inputController = PotatoEngine::Get().GetInputController();
    inputController->RegisterInputBinding(
        InputBinding(Keycode::Space, InputType::Impulse, "rotate", []() {
            dynamic_cast<HarmonicGM*>(GameInstance::Get()->GetGamemode())->GetSelectedActor()->hitbox->Rotation += 15.f;
        })
    );

    /// PLAY
    engine.BeginPlay();

    engine.Resolve();

    return 0;
}


