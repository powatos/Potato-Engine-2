/** @file "OutputManager.hpp" */
#pragma once

#include <unordered_map>

#include "Core/EngineSubsystem.hpp"
#include "Core/IWindowController.hpp"
#include "Core/Tickable.hpp"
#include "Game/Actor.hpp"
#include "UI/UIRenderer.hpp"

#include "UI/UIManager.hpp"

//TODO: globalize 1 unit (Vector(1,0) is 10 cm)) and change world gravity accordingly to be realistic

class Camera;

class OutputManager : public EngineSubsystem<OutputManager>, public IWindowController, public Tickable, public Internal::UIRenderer
{
    ENGINE_SUBSYSTEM(OutputManager)
public:
    void Resolve() noexcept override;
    void BeginPlay() override;

    void* RequestRenderingContext() const override;
    void* RequestTTFEngine() const override;

    void ShowBootstrapScreen() override;
    void HideBootstrapScreen() override;

    void SetScreenResolution(const Vector2& resolution) override;
    void SetWindowSize(const Vector2& size) override;
    void SetWindowMode(WindowMode mode) override;
    void SetRescaleMode(WindowRescaleMode mode) override;
    void SetShowBorder(bool show) override;
    void SetIsResizable(bool isResizable) override;

    void Render(const struct Widget* ui, Vector2 uiPos, Vector2 uiSize) override;
    void Render(const struct TextElement* ui, Vector2 uiPos, Vector2 uiSize) override;
    void Render(const struct BoxElement* ui, Vector2 uiPos, Vector2 uiSize) override;
    void Render(const struct ProgressBarElement* ui, Vector2 uiPos, Vector2 uiSize) override;

private:
    OutputManager();
    ~OutputManager() override;

    bool bootstrapScreenEnabled;

    void DrawLevel();
    void DrawBoxHitbox(const Actor* actor, const Camera* camera, const Vector2& ScaleFactor);
    void DrawCircleHitbox(const Actor* actor, const Camera* camera, const Vector2& ScaleFactor);

    void DrawDebugObjects();
    void DrawHUD();
    void Recurse_DrawUI(const UIHierarchy* ui, Vector2 parentAbsPos, Vector2 parentAbsSize);
    void DrawBars();

protected:
    void Draw();

    void Tick(float dt) override;
    void Internal_TickRender(float dt) override;

    void* MainWindow;
    void* Renderer;

    void* TextEngine;

};
