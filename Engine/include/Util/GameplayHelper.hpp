/** @file GameplayHelper.hpp */
#pragma once

#include "Util/Vector2.hpp"

struct UIVector;
class Camera;
class Actor;

/**
 * @brief Helper class with useful runtime functions
 * @details This class is uninstantiable. All helpers are `static`
 */
class GameplayHelper {
    GameplayHelper() = delete;

public:
    /**
     * @brief Converts a UIVector to an absolute screen position
     * @param UIVec UIVector to convert
     * @returns Screen position
     */
    static Vector2 GetAbsoluteScreenVectorPos(const UIVector& UIVecPos);
    /**
     * @brief Converts world position to screen position relative to a camera
     * @details World origin is game-relative (0,0). Screen origin is in the top left corner
     * of the terminal window. Use this function to convert world coordinates to screen-relative
     * @param worldPos position to convert
     * @param scaleFactor optional scale factor; computed inline if left empty or (0,0)
     * @returns converted screen position as vector
     */
    static Vector2 VecToScreenVec(const Vector2& worldPos, const Camera* camera, const Vector2& scaleFactor = Vector2{});
    /**
     * @brief Casts a screen position, getting the world position at that pixel
     * @param screenPos Screen coordinates to cast from
     * @param camera Camera to cast from
     * @returns World position at the pixel
     */
    static Vector2 CastScreenToWorldVec(const Vector2& screenPos, const Camera* camera);
    static Vector2 CastScreenToWorldVec(const UIVector& screenPos, const Camera* camera); //todo: test formula
    /**
     * @brief Gets list of overlapping actors
     * @param actor actor to check for overlaps
     * @param ignoreNoncolliding Skips check for actors that have CollisionType::None
     * @returns vector of actor pointers that are overlapping
     */
    static std::vector<Actor*> GetOverlappingActors(const Actor* actor, bool ignoreNoncolliding = false);
    /**
     * @brief Gets list of overlapping actors at a point
     * @param point to check
     * @param ignoreNoncolliding Skips check for actors that have CollisionType::None
     * @returns list of actor pointers that are overlapping
     */
    static std::vector<Actor*> GetOverlappingActors(const Vector2& point, bool ignoreNoncolliding = false);
    /**
     * @brief Checks if two actors are overlapping
     * @param actor1 first actor
     * @param actor2 second actor
     * @param ignoreNoncolliding Skips check for actors that have CollisionType::None (unless a1 = a2)
     * @returns true if overlapping
     */
    static bool IsActorOverlapping(const Actor* actor1, const Actor* actor2, bool ignoreNoncolliding = false);



};