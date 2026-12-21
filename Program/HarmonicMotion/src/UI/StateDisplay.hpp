/** @file "StateDisplay.hpp" */
#pragma once
#include "UI/Widget.hpp"


class StateDisplay : public Widget
{
    using Widget::Widget;

public:
    void Setup() override;

    void UpdateText(std::string_view str) const;

private:
    TextElement* text;

};
