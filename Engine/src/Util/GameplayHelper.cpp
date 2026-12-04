/** @file GameplayHelper.cpp */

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
    const auto scaledRes = (screenPos * camera->GetSize() ) / screenRes;

    const auto res = Vector2 {
        scaledRes.x + camera->GetPosition().x,
        camera->GetPosition().y - scaledRes.y
    };

    return res;
}
Vector2 GameplayHelper::CastScreenToWorldVec(const UIVector& screenPos, const Camera* camera) {
    return CastScreenToWorldVec(GetAbsoluteScreenVectorPos(screenPos), camera);
}

Vector2 GameplayHelper::VecToScreenVec(const Vector2& worldPos) {

    return Vector2{
        worldPos.x,
        PotatoEngine::GetWindowController()->GetScreenResolution().y - worldPos.y
    };

}

std::vector<Actor*> GameplayHelper::GetOverlappingActors(const Actor* actor) {
    std::vector<Actor*> result{};

    for (Actor* otherActor : GameInstance::Get()->GetWorld()->GetAllActors()) {
        if (actor != otherActor && IsActorOverlapping(actor, otherActor)) {
            result.push_back(otherActor);
        }
    }

    return result;
}

bool GameplayHelper::IsActorOverlapping(const Actor* actor1, const Actor* actor2) {
    if (actor1 == actor2) { return true; }

    const Vector2 a1Pos = actor1->GetPosition();
    const Vector2 a1Siz = actor1->GetSize();
    const Vector2 a2Pos = actor2->GetPosition();
    const Vector2 a2Siz = actor2->GetSize();

    return 
        a1Pos.x < a2Pos.x + a2Siz.x &&  // a1 left < a2 right
        a1Pos.x + a1Siz.x > a2Pos.x &&  // a1 right > a2 left
        a1Pos.y > a2Pos.y - a2Siz.y &&  // a1 top > a2 bottom
        a1Pos.y - a1Siz.y < a2Pos.y     // a1 bottom < a2 top
    ;
}




