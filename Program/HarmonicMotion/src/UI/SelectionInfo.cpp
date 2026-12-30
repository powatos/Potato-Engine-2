/** @file "SelectionInfo.cpp" */

#include <type_traits>

#include "Game/Actor.hpp"

#include "SelectionInfo.hpp"

#include "UI/UIManager.hpp"

SelectionInfo::SelectionInfo(const std::string& UID) : Widget(UID) {

    selectedActor = nullptr;

}

void SelectionInfo::Setup() {
    Widget::Setup();

    UIManager* uim = UIManager::Get();

    Preset* preset = AssetManager::Get()->GetAsset<Preset>("SelectionInfo.preset.json");
    uim->LoadWithPreset(this, preset);

    auto* frame = uim->GetUI("Frame", this->Node);

    float size = 0.f;
    float pos = 50.f;

    for (const auto& childNode : frame->Node->Children) {
        auto* text = dynamic_cast<TextElement*>(childNode->Object);

        textMap[text->GetUID()] = text;

        text->SetText(" ");
        text->SetScreenSize(UIVector(1.0, 0, 0, size));
        text->SetScreenPosition(UIVector(0, 0, 0, pos));
        text->SetPtSize(20);
        text->SetTextMode(TextMode::ResizeToFit);

        size = text->GetScreenSize().offset.y;
        pos += size;
    }

    ToggleTextVisibility(false);
}

void SelectionInfo::ChangeSelection(Actor* actor) {
    selectedActor = actor;
}

void SelectionInfo::TickPostUpdate(float dt) {
    Tickable::TickPostUpdate(dt);

    if (!selectedActor) {
        ToggleTextVisibility(false);
        return;
    }

    auto f = [this](const std::string& name, const auto& text) -> void {
        using T = std::remove_cvref_t<decltype(text)>;
        static std::unordered_map<TextElement*, T> cache;

        auto& elem = textMap[name];
        const auto it = cache.find(elem);

        if (it != cache.end() && it->second == text) {
            return;
        }

        auto val = name + ": " + std::format("{}",text);
        elem->SetText(val);
        cache.insert_or_assign(elem, text);
    };

    ToggleTextVisibility(true);

    f("Object Type", std::string("???"));
    f("Mass", selectedActor->hitbox->Mass);
    f("Size", selectedActor->hitbox->Size.ToStringF());
    f("Position", selectedActor->hitbox->Position.ToStringF());
    f("Rotation", selectedActor->hitbox->Rotation);
    f("Velocity", selectedActor->hitbox->Velocity.ToStringF());
    f("Net Force", selectedActor->hitbox->Forces.ToStringF());
    f("Angular Velocity", selectedActor->hitbox->AngularVelocity);
    f("Net Torque", selectedActor->hitbox->Torques);

}

void SelectionInfo::ToggleTextVisibility(bool visible) {
    static bool cached = false;

    if (visible == cached) {
        return;
    }
    cached = visible;

    auto* uim = UIManager::Get();

    const auto* frame = uim->GetUI("Frame", this->Node);
    for (const auto& childNode : frame->Node->Children) {
        childNode->Object->SetVisibility(visible);
    }

    auto* header = dynamic_cast<TextElement*>(uim->GetUI("Header", this->Node));
    header->SetText(
        visible ? "Object Information" : "Select an object to view its properties"
    );

}
