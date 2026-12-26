/** @file "KeybindsDisplay.cpp" */

#include "KeybindsDisplay.hpp"

#include "Core/GameInstance.hpp"
#include "UI/UIManager.hpp"
#include "UI/TextElement.hpp"

#include "CharacterController.hpp"
#include "Core/Input.hpp"

void KeybindsDisplay::Setup() {
    Widget::Setup();

    UIManager* uim = UIManager::Get();

    Preset* preset = AssetManager::Get()->GetAsset<Preset>("KeybindsDisplay.preset.json");
    uim->LoadWithPreset(this, preset);

    // generate text fields
    float size = 0.f;
    float pos = 0.f;

    for (const auto& [name, tup] : dynamic_cast<CharacterController*>(GameInstance::Get()->GetPlayerController())->GetKeybindMap() ) {
        if (name.empty()) {
            pos += size;
            continue;
        }

        auto text = uim->AddUI<TextElement>("display_"+std::string(name), this);
        text->SetText(std::string(name) + " - " + std::string(GetKeycodePlainText(std::get<0>(tup))) );
        text->SetScreenSize(UIVector(1.0, 0, 0, size));
        text->SetScreenPosition(UIVector(0, 0, 0, pos));
        text->SetPtSize(20);
        text->SetTextMode(TextMode::ResizeToFit);

        size = text->GetScreenSize().offset.y;
        pos += size;

    }

}
