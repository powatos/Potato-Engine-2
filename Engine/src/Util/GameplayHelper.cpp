/** @file GameplayHelper.cpp */

#include <iterator>
#include <algorithm>

#include "Core/GameInstance.hpp"
#include "Game/Actor.hpp"
#include "Game/World.hpp"

#include "Util/Vector2.hpp"

#include "Util/GameplayHelper.hpp"

#include "Core/IWindowController.hpp"
#include "Util/UIVector.hpp"

Vector2 GameplayHelper::GetAbsoluteScreenVectorPos(const UIVector& UIVecPos) {
    return PotatoEngine::GetWindowController()->GetScreenResolution() * UIVecPos.scale + UIVecPos.offset;
}

Vector2 GameplayHelper::CastScreenToWorldVec(const Vector2& screenPos, const Camera* camera) {

    const auto screenRes = PotatoEngine::GetWindowController()->GetScreenResolution();
    const auto scaledRes = ((screenPos - screenRes/2) * camera->hitbox->Size ) / screenRes;

    const auto res = Vector2 {
        scaledRes.x + camera->hitbox->Position.x,
        camera->hitbox->Position.y - scaledRes.y
    };

    return res;
}
Vector2 GameplayHelper::CastScreenToWorldVec(const UIVector& screenPos, const Camera* camera) {
    return CastScreenToWorldVec(GetAbsoluteScreenVectorPos(screenPos), camera);
}

Vector2 GameplayHelper::VecToScreenVec(const Vector2& worldPos, const Camera* camera, const Vector2& hintScaleFactor) {
    // todo: unit test

    // return Vector2{
    //     worldPos.x,
    //     PotatoEngine::GetWindowController()->GetScreenResolution().y - worldPos.y
    // };

    // Note: adapted from OutputManager

    const auto& screenResolution = PotatoEngine::GetWindowController()->GetScreenResolution();

    const Vector2 ScaleFactor = hintScaleFactor != Vector2{} ? hintScaleFactor : Vector2( screenResolution / camera->hitbox->Size );

    const Vector2 screenVector =  Vector2(
        (worldPos.x - camera->hitbox->Position.x),
        (camera->hitbox->Position.y - worldPos.y)
    ) * ScaleFactor + (screenResolution) / 2;

    return screenVector;
}

std::vector<Actor*> GameplayHelper::GetOverlappingActors(const Actor* actor, bool ignoreNoncolliding) {
    if (ignoreNoncolliding && actor->hitbox->CollisionResponse == CollisionType::None) { return {}; }

    std::vector<Actor*> result{};

    std::ranges::copy_if(GameInstance::Get()->GetWorld()->GetAllActors(), std::back_inserter(result),
        [&actor, &ignoreNoncolliding](const auto& otherActor) -> bool {
            if (ignoreNoncolliding && otherActor->hitbox->CollisionResponse == CollisionType::None) { return false; }

            return actor != otherActor && IsActorOverlapping(actor, otherActor);
        }
    );

    return result;
}

std::vector<Actor*> GameplayHelper::GetOverlappingActors(const Vector2& point, bool ignoreNoncolliding) {
    std::vector<Actor*> result{};

    std::ranges::copy_if(GameInstance::Get()->GetWorld()->GetAllActors(), std::back_inserter(result),
        [&point, &ignoreNoncolliding](const auto& actor) -> bool {
            if (ignoreNoncolliding && actor->hitbox->CollisionResponse == CollisionType::None) { return false; }

            const Vector2 p = actor->hitbox->Position;
            const Vector2 s = actor->hitbox->Size;

            return
                point.x >= p.x &&
                point.x <= p.x + s.x &&
                point.y >= p.y - s.y &&
                point.y <= p.y
            ;

        }
    );

    return result;
}

bool GameplayHelper::IsActorOverlapping(const Actor* actor1, const Actor* actor2, bool ignoreNoncolliding) {
    if (actor1 == actor2) { return true; }
    if (ignoreNoncolliding && (actor1->hitbox->CollisionResponse == CollisionType::None || actor2->hitbox->CollisionResponse == CollisionType::None)) { return false; }

    const Vector2 a1Pos = actor1->hitbox->Position;
    const Vector2 a1Siz = actor1->hitbox->Size;
    const Vector2 a2Pos = actor2->hitbox->Position;
    const Vector2 a2Siz = actor2->hitbox->Size;

    return 
        a1Pos.x < a2Pos.x + a2Siz.x &&  // a1 left < a2 right
        a1Pos.x + a1Siz.x > a2Pos.x &&  // a1 right > a2 left
        a1Pos.y > a2Pos.y - a2Siz.y &&  // a1 top > a2 bottom
        a1Pos.y - a1Siz.y < a2Pos.y     // a1 bottom < a2 top
    ;
}




