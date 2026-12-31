#include "OutputManager.hpp"

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_hints.h>
#include <SDL3_ttf/SDL_ttf.h>

#include "Core/AssetManager.hpp"
#include "Core/FontManager.hpp"
#include "Core/GameInstance.hpp"
#include "Debug/DebugObjectManager.hpp"
#include "Debug/Log.hpp"
#include "UI/BoxElement.hpp"
#include "UI/ProgressBarElement.hpp"
#include "UI/TextElement.hpp"
#include "Util/GameplayHelper.hpp"
#include "Util/GameplayUtil.hpp"

#define sdl_ren SDL_Renderer* renderer = static_cast<SDL_Renderer*>(Renderer);
#define sdl_win SDL_Window* window = static_cast<SDL_Window*>(MainWindow);

namespace {
    // note: if index order changes, ensure vertex order in GetPoints and GetVerticies is consistent
    constexpr int indices[6] = {
        0, 1, 3,
        1, 2, 3
    };

    std::array<SDL_FPoint, 5> GetPoints(const Hitbox* hitbox, float rot, auto transform) {
        const Vector2& pos = hitbox->Position;
        const Vector2& size = hitbox->Size;

        const auto sine = std::sin(rot * DEG_TO_RAD);
        const auto cosine = std::cos(rot * DEG_TO_RAD);

        const auto tl = transform((size * Vector2(-0.5f, 0.5f)).Rotate(rot, sine, cosine) + pos);
        const auto tr = transform((size * Vector2(0.5f, 0.5f)).Rotate(rot, sine, cosine) + pos);
        const auto br = transform((size * Vector2(0.5f, -0.5f)).Rotate(rot, sine, cosine) + pos);
        const auto bl = transform((size * Vector2(-0.5f, -0.5f)).Rotate(rot, sine, cosine) + pos);

        return {
            {
                {tl.x, tl.y},
                {tr.x, tr.y},
                {br.x, br.y},
                {bl.x, bl.y},
                {tl.x, tl.y}
            }
        };
    }

    std::array<SDL_Vertex, 4> GetVertices(const Hitbox* hitbox, const SDL_FColor& col, float rot, auto transform) {

        const auto points = GetPoints(hitbox, rot, transform);

        return {
            {
                // render pos, fcolor, uv pos (for texture)
                {points[0], col, {0, 0}},
                {points[1], col, {1, 0}},
                {points[2], col, {1, 1}},
                {points[3], col, {0, 1}}
            }
        };
    }
}

OutputManager::OutputManager() {
    LOG(LogType::VITAL, "OutputManager constructed");

    // SDL_SetHint(SDL_HINT_VIDEO_WAYLAND_ALLOW_LIBDECOR, "1");
    // SDL_SetHint(SDL_HINT_VIDEO_WAYLAND_PREFER_LIBDECOR, "1");

    SDL_InitSubSystem(SDL_INIT_VIDEO);

    SDL_Window* window;
    SDL_Renderer* renderer;

    SDL_CreateWindowAndRenderer(
        Internal::EngineGlobals::appName.c_str(),
        static_cast<int>(windowSize.x), static_cast<int>(windowSize.y),
        SDL_WINDOW_MOUSE_FOCUS |
        SDL_WINDOW_INPUT_FOCUS |
        (windowMode == WindowMode::Windowed ? SDL_WINDOW_RESIZABLE : 0x0) |
        (windowMode == WindowMode::Fullscreen ? SDL_WINDOW_FULLSCREEN : 0x0) |
        (ShowBorder ? 0x0 : SDL_WINDOW_BORDERLESS),
        &window,
        &renderer
    );
    MainWindow = window;
    Renderer = renderer;

    if (MainWindow == nullptr || Renderer == nullptr) {
        LOG(LogType::ERROR, "Failed to create display context: {}", SDL_GetError());
    }

    SDL_SetRenderVSync(renderer, 0);

    SetScreenResolution(screenResolution);
    SDL_SetWindowResizable(window, IsResizable);

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    TTF_Init();

    TTF_TextEngine* textEngine = TTF_CreateRendererTextEngine(renderer);
    TextEngine = textEngine;

    bootstrapScreenEnabled = false;
}



void OutputManager::BeginPlay() {
    GameInstance* instance = GameInstance::Get();

}

void OutputManager::DrawLevel() {
    sdl_ren

    SDL_SetRenderDrawColor(renderer, backgroundColor.R, backgroundColor.G, backgroundColor.B, backgroundColor.A);

    // todo: decide what to do for window/rendering context separation
    { // toggle comment this whole block for bars
        SDL_RenderClear(renderer);
        // SDL_FRect sky {0,0,screenResolution.x, screenResolution.y};
        // SDL_RenderFillRect(renderer, &sky);
    }

    const GameInstance* Instance = GameInstance::Get();
    const World* world = Instance->GetWorld();
    const ActorPool& renderActors = world->GetAllActors();

    const Camera* camera = Instance->GetPlayerController()->GetCamera();

    // const float aspectRatio = screenResolution.x / screenResolution.y;
    // const float cameraRenderHeight = camera->GetViewHeight() / camera->GetZoom();
    const Vector2 ScaleFactor = Vector2( screenResolution / camera->hitbox->Size );

    for ( Actor* actor : renderActors ) {
        if (actor == nullptr) {
            LOG(LogType::WARNING, "nullptr actor found in actor pool while drawing - skipped actor");
            continue;
        }

        const bool showActor = actor->isVisible();
        const bool showDebug = actor->hitbox->showCollisionDebug;

        if (!showActor && !showDebug) { continue; }

        // if (!GameplayHelper::IsActorOverlapping(actor, camera)) { continue; }

        // todo: better control flow for debug hitboxes and global hitboxes boolean
        if (actor->hitbox->GetShape() == HitboxShape::Box) {
            DrawBoxHitbox(actor, camera, ScaleFactor);
        } else {
            // todo: impl
            DrawCircleHitbox(actor, camera, ScaleFactor);
        }

    } // actor loop
}

void OutputManager::DrawBoxHitbox(const Actor* actor, const Camera* camera, const Vector2& ScaleFactor) {
    sdl_ren

    const bool showDebug = actor->hitbox->showCollisionDebug;

    const Vector2 actorPos = actor->hitbox->Position;
    const Vector2 actorSize = actor->hitbox->Size;

    const Vector2 actorRenderSize = actorSize * ScaleFactor;
        const auto trans = [&camera, &ScaleFactor](const Vector2& pos) -> Vector2 { return GameplayHelper::VecToScreenVec(pos, camera, ScaleFactor); };

        const auto& rot = GameplayUtil::NormalizeRotation(actor->hitbox->Rotation);

        Vector2 tlScreenVector;
        SDL_FRect rect;

        if (rot == 0.f) {
            tlScreenVector = trans(actorPos - actorSize * Vector2(0.5f, -0.5f));
            rect = {
                .x = tlScreenVector.x,
                .y = tlScreenVector.y,
                .w = actorRenderSize.x,
                .h = actorRenderSize.y
            };
        }

        bool simpleTex = actor->IsUsingSimpleTexture();
        const Color simpleCol = actor->simpleColor;

        std::array<SDL_Vertex, 4> verts{};
        if (rot != 0.f) {
            SDL_FColor col;

            if (simpleTex) {
                col = {
                    .r = static_cast<float>(simpleCol.R) / 255.f,
                    .g = static_cast<float>(simpleCol.G) / 255.f,
                    .b = static_cast<float>(simpleCol.B) / 255.f,
                    .a = static_cast<float>(simpleCol.A) / 255.f
                };
            } else {
                col = {1.f, 1.f, 1.f, actor->GetTransparency()};
            }

            verts = GetVertices(actor->hitbox, col, rot, trans);
        }

        if (simpleTex) {

            if (rot != 0.f) {
                // simple texture and rotated
                if (actor->simpleColorFill) {
                    // simple texture and rotated and fill

                    SDL_RenderGeometry(
                        renderer,
                        nullptr, // no texture
                        verts.data(),
                        4,
                        indices,
                        6
                    );
                } else {
                    // simple texture and rotated and border only
                    SDL_RenderLines(renderer, GetPoints(actor->hitbox, rot, trans).data(), 5);
                }

            } else {
                // simple texture and non-rotated
                SDL_SetRenderDrawColor(renderer, simpleCol.R, simpleCol.G, simpleCol.B, simpleCol.A);

                if (actor->simpleColorFill) {
                    SDL_RenderFillRect(
                        renderer,
                        &rect
                    );
                } else {
                    SDL_RenderRect(
                        renderer,
                        &rect
                    );
                }
            }
        } else {
            // complex texture
            Texture* actor_tex = actor->GetTexture();
            if (actor_tex == nullptr) {
                LOG(LogType::WARNING, "Invalid texture found while rendering actor: {}", actor_tex->path.string());
                return;
            }

            auto* tex = static_cast<SDL_Texture*>(actor_tex->Internal_GetTexture());

            if (rot != 0.f) {
                // complex texture and rotated

                SDL_RenderGeometry(
                    renderer,
                    tex,
                    verts.data(),
                    4,
                    indices,
                    6
                );
            } else {
                // complex texture and non-rotated
                const bool doAlpha = actor->GetTransparency() != 1.f;

                if (doAlpha) {
                    SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
                    SDL_SetTextureAlphaMod(tex, static_cast<Uint8>(255 * actor->GetTransparency()));
                }

                SDL_RenderTexture(renderer, tex, nullptr, &rect);

                if (doAlpha) {
                    SDL_SetTextureAlphaMod(tex, 255);
                }

            }
        }

        if (showDebug) {
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);

            if (rot != 0.f) {
                SDL_RenderLines(renderer, GetPoints(actor->hitbox, rot, trans).data(), 5);
            } else {
                SDL_RenderRect(renderer, &rect);
            }
        }


}

void OutputManager::DrawCircleHitbox(const Actor* actor, const Camera* camera, const Vector2& ScaleFactor) {

}

void OutputManager::DrawDebugObjects() {
    sdl_ren

    using namespace DebugObjects;

    for (DebugObject* obj : DebugObjectManager::Get()->Internal_GetObjs()) {
        if (obj == nullptr) { continue; }

        const Camera* camera = GameInstance::Get()->GetPlayerController()->GetCamera();
        const Vector2 pos = obj->position;

        const Vector2 ScaleFactor = Vector2( screenResolution / camera->hitbox->Size );
        const Vector2 screenVector =  Vector2(
            (pos.x - camera->hitbox->Position.x),
            (camera->hitbox->Position.y - pos.y)
        ) * ScaleFactor;

        SDL_SetRenderDrawColor(renderer, obj->color.R, obj->color.G, obj->color.B, obj->color.A);

        if (auto* p = dynamic_cast<Point*>(obj)) {

            SDL_RenderPoint(renderer, screenVector.x, screenVector.y);

        } else if (auto* l = dynamic_cast<Line*>(obj)) {

            const Vector2 endpoint = pos + l->line;
            const Vector2 endpointScreenVector = Vector2(
                (endpoint.x - camera->hitbox->Position.x),
                (camera->hitbox->Position.y - endpoint.y)
            ) * ScaleFactor;

            SDL_RenderLine(renderer,
                screenVector.x,
                screenVector.y,
                endpointScreenVector.x,
                endpointScreenVector.y
            );
            // thickness via quad geometry rendering

        } else if (auto* b = dynamic_cast<Box*>(obj)) {

            SDL_FRect rect {
                .x = screenVector.x,
                .y = screenVector.y,
                .w = b->size.x * ScaleFactor.x,
                .h = b->size.y * ScaleFactor.y
            };
            SDL_RenderRect(renderer, &rect);

        } else if (auto* c = dynamic_cast<Circle*>(obj)) {

            const int resolution = std::max(32, static_cast<int>(c->radius * 1.41421356237));
            const float angleStep = 360.f/static_cast<float>(resolution);

            std::vector<SDL_FPoint> points;
            points.reserve(resolution);

            for (size_t i{}; i < resolution; ++i) {
                points.emplace_back(
                    screenVector.x + (c->radius * std::cos(DEG_TO_RAD * angleStep * static_cast<float>(i))),
                    screenVector.y - (c->radius * std::sin(DEG_TO_RAD * angleStep * static_cast<float>(i)))
                );
            }

            const SDL_FPoint* points_arr = points.data();
            SDL_RenderPoints(renderer, points_arr, resolution);

        }


    }
}

#pragma region UI Rendering

void OutputManager::DrawHUD() {

    const UIHierarchy* root = UIManager::Get()->RootWidget_H;

    const Vector2 pos = Vector2();
    const Vector2 size = screenResolution;

    Recurse_DrawUI(root, pos, size);

}

void OutputManager::Recurse_DrawUI(const UIHierarchy* ui, Vector2 parentAbsPos, Vector2 parentAbsSize) {

    UIElement* uiObj = ui->Object;

    if (!uiObj->isVisible()) { return; }

    const UIVector localPos = uiObj->GetScreenPosition();
    const UIVector localSize = uiObj->GetScreenSize();

    const Vector2 absPos = parentAbsPos + parentAbsSize * localPos.scale + localPos.offset;
    const Vector2 absSize = parentAbsSize * localSize.scale + localSize.offset;

    // calls corresponding Render() overload
    uiObj->Internal_RenderPassthrough(this, absPos, absSize);

    for (const UIHierarchy* child : ui->Children) {
        Recurse_DrawUI(child, absPos, absSize);
    }

}

void OutputManager::Render(const class Widget* ui, Vector2 uiPos, Vector2 uiSize) {
}

void OutputManager::Render(const class TextElement* ui, Vector2 uiPos, Vector2 uiSize) {
    sdl_ren

    TTF_Text* text = static_cast<TTF_Text*>(ui->Internal_GetText());

    TTF_DrawRendererText(text, uiPos.x, uiPos.y);

}

void OutputManager::Render(const class BoxElement* ui, Vector2 uiPos, Vector2 uiSize) {
    sdl_ren

    const SDL_FRect rect{
        uiPos.x,
        uiPos.y,
        uiSize.x,
        uiSize.y
    };

    if (ui->BorderWeight != 0) {
        const int t = ui->BorderWeight;

        const SDL_FRect rects[4] = {
            { // top
                rect.x - t,
                rect.y - t,
                rect.w + t*2,
                static_cast<const float>(t)
            },
            { // bottom
                rect.x - t,
                rect.y + rect.h,
                rect.w + t*2,
                static_cast<const float>(t)
            },
            { // left
                rect.x - t,
                rect.y,
                static_cast<const float>(t),
                rect.h
            },
            { // right
                rect.x + rect.w,
                rect.y,
                static_cast<const float>(t),
                rect.h
            }
        };

        const Color col = ui->BorderColor;
        SDL_SetRenderDrawColor(renderer, col.R, col.G, col.B, col.A);

        SDL_RenderFillRects(renderer, rects, 4);
    }

    const Color col = ui->FillColor;
    SDL_SetRenderDrawColor(renderer, col.R, col.G, col.B, col.A);

    SDL_RenderFillRect(renderer, &rect);

}

void OutputManager::Render(const ProgressBarElement* ui, Vector2 uiPos, Vector2 uiSize) {
    sdl_ren

    if (ui->maxValue == 0.f) {
        LOG(LogType::WARNING, "Property bar with 0 maxValue not rendered");
        return;
    }

    SDL_FRect outer {
        uiPos.x,
        uiPos.y,
        uiSize.x,
        uiSize.y
    };
    SDL_FRect bar {
        uiPos.x,
        uiPos.y,
        (ui->value / ui->maxValue) * uiSize.x,
        uiSize.y
    };

    const Color bgC = ui->backgroundColor;
    const Color bC = ui->barColor;

    SDL_SetRenderDrawColor(renderer, bgC.R, bgC.G, bgC.B, bgC.A);
    SDL_RenderFillRect(renderer, &outer);

    SDL_SetRenderDrawColor(renderer, bC.R, bC.G, bC.B, bC.A);
    SDL_RenderFillRect(renderer, &bar);
}

#pragma endregion

void OutputManager::DrawBars() {
    sdl_ren

    SDL_SetRenderLogicalPresentation(renderer, static_cast<int>(screenResolution.x), static_cast<int>(screenResolution.y), SDL_LOGICAL_PRESENTATION_DISABLED);

    SDL_SetRenderDrawColor(renderer, 0,0,0,0xff);
    SDL_RenderClear(renderer);

    const auto mode = static_cast<SDL_RendererLogicalPresentation>(SDL_LOGICAL_PRESENTATION_DISABLED + static_cast<int>(rescaleMode));
    SDL_SetRenderLogicalPresentation(renderer, static_cast<int>(screenResolution.x), static_cast<int>(screenResolution.y), mode);

}


void OutputManager::Draw() {
    sdl_ren

    // DrawBars();

    DrawLevel();

    DrawDebugObjects();

    DrawHUD();

    SDL_RenderPresent(renderer);

}

void OutputManager::Internal_TickRender(float dt) {
    Draw();
}

void OutputManager::Tick(float dt) {

}

void* OutputManager::RequestRenderingContext() const {
    return Renderer;
}

void* OutputManager::RequestTTFEngine() const {
    return TextEngine;
}

void OutputManager::ShowBootstrapScreen() {
    sdl_ren

    if (renderer == nullptr) { return; }

    const std::string text = "Loading Potato Engine...";
    const Vector2 pos = screenResolution/2;

    SDL_SetRenderDrawColor(renderer, 0xff, 0xff, 0xff, 0xff);
    SDL_RenderDebugText(renderer, pos.x, pos.y, text.c_str());
    SDL_RenderPresent(renderer);

    bootstrapScreenEnabled = true;
}
void OutputManager::HideBootstrapScreen() {
    sdl_ren

    if (renderer == nullptr) { return; }
    if (!bootstrapScreenEnabled) { return; }

    SDL_RenderClear(renderer);

}

#pragma region Settings Setters

void OutputManager::SetScreenResolution(const Vector2& resolution) {
    sdl_ren

    screenResolution = resolution;

    SetRescaleMode(rescaleMode);
}

void OutputManager::SetWindowSize(const Vector2& size) {
    sdl_win

    SDL_SetWindowSize(window, static_cast<int>(size.x), static_cast<int>(size.y));
    windowSize = size;

}

void OutputManager::SetWindowMode(WindowMode mode) {
    sdl_win

    switch (mode) {
        case WindowMode::Fullscreen: {
            SetIsResizable(false);
            SDL_SetWindowFullscreen(window, true);
            break;
        }
        case WindowMode::Windowed: {
            SDL_SetWindowFullscreen(window, false);
            SDL_SetWindowBordered(window, true);
            SetIsResizable(true);

            break;
        }
    }

    windowMode = mode;
}

void OutputManager::SetRescaleMode(WindowRescaleMode mode) {
    sdl_ren

    if (mode == WindowRescaleMode::None) {
        return SetRescaleMode(WindowRescaleMode::Stretch);
    }

    const auto _mode = static_cast<SDL_RendererLogicalPresentation>(SDL_LOGICAL_PRESENTATION_DISABLED + static_cast<int>(mode));
    SDL_SetRenderLogicalPresentation(renderer, static_cast<int>(screenResolution.x), static_cast<int>(screenResolution.y), _mode);

    rescaleMode = mode;
}

void OutputManager::SetShowBorder(bool show) {
    sdl_win

    SDL_SetWindowBordered(window, false);
}

void OutputManager::SetIsResizable(bool isResizable) {
    sdl_win

    SDL_SetWindowResizable(window, isResizable);
}

#pragma endregion


void OutputManager::Resolve() noexcept {
    LOG(LogType::VITAL, "Resolving OutputManager");

    TTF_Quit();

    SDL_DestroyRenderer(static_cast<SDL_Renderer*>(Renderer));
    SDL_DestroyWindow(static_cast<SDL_Window*>(MainWindow));

    SDL_QuitSubSystem(SDL_INIT_VIDEO);

}

OutputManager::~OutputManager() {
}
