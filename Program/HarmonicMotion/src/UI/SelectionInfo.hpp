/** @file "SelectionInfo.hpp" */
#pragma once
#include "UI/Widget.hpp"
#include "UI/TextElement.hpp"

class Actor;

class SelectionInfo : public Widget, public Tickable
{
public:
    SelectionInfo(const std::string& UID);

    void Setup() override;

    void ChangeSelection(Actor* actor);

protected:
    void TickPostUpdate(float dt) override;

private:
    Actor* selectedActor;

    std::unordered_map<std::string_view, TextElement*> textMap;

    void ToggleTextVisibility(bool visible);
};
