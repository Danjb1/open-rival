#pragma once

#include <memory>
#include <string>

#include "entity/components/EntityComponent.h"
#include "entity/components/MovementListener.h"
#include "utils/Rect.h"

namespace Rival {

class MovementComponent;
class SpriteComponent;
struct MapNode;

/**
 * Component that provides an Entity's hitbox.
 */
class HitboxComponent
    : public EntityComponent
    , public MovementListener
{
public:
    HitboxComponent(int width, int height);

    // Begin EntityComponent override
    virtual void onEntityFirstAddedToWorld(World* world) override;
    virtual void destroy() override;
    // End EntityComponent override

    // Begin MovementComponent override
    virtual void onUnitMoveStart(const MapNode* nextNode) override;
    virtual void onUnitPaused() override;
    virtual void onUnitStopped() override;
    // End MovementComponent override

    /**
     * Gets the Entity's hitbox, in pixels, assuming a pixel-perfect game world.
     */
    const Rect& getHitbox() const;

private:
    const Rect createHitbox() const;

public:
    static const std::string key;

private:
    // Offset of a Unit's hitbox, measured from the top-left corner of the containing tile to the center of the bottom
    // edge of the hitbox, in px.
    static constexpr int unitHitboxOffsetX = 31;
    static constexpr int unitHitboxOffsetY = 22;

    std::weak_ptr<MovementComponent> weakMovementComponent;
    std::weak_ptr<SpriteComponent> weakSpriteComponent;

    mutable Rect hitbox;
    int width;
    int height;

    mutable bool dirty = true;
    bool moving = true;
};

}  // namespace Rival
