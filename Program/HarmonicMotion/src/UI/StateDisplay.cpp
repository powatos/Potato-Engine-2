/** @file "StateDisplay.cpp" */

#include "StateDisplay.hpp"

#include "Core/AssetManager.hpp"
#include "UI/TextElement.hpp"
#include "UI/UIManager.hpp"

void StateDisplay::Setup() {
    Widget::Setup();

    UIManager* uim = UIManager::Get();

    Preset* preset = AssetManager::Get()->GetAsset<Preset>("StateDisplay.preset.json");
    uim->LoadWithPreset(this, preset);

    text = dynamic_cast<TextElement*>(uim->GetUI("StateText", Node));
}

void StateDisplay::UpdateText(std::string_view str) const {
    if (text == nullptr) { return; }

    text->SetText(std::string(str));
}
