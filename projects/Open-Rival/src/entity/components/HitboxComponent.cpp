#include "entity/components/HitboxComponent.h"

#include <glm/vec2.hpp>

#include "entity/Entity.h"
#include "entity/Unit.h"
#include "entity/components/MovementComponent.h"
#include "entity/components/SpriteComponent.h"
#include "game/MapUtils.h"
#include "gfx/RenderUtils.h"

namespace Rival {

const std::string HitboxComponent::key = "hitbox";

HitboxComponent::HitboxComponent(int width, int height)
    : EntityComponent(key)
    , width(width)
    , height(height)
{
}

void HitboxComponent::onEntityFirstAddedToWorld(World*)
{
    weakMovementComponent = entity->requireComponentWeak<MovementComponent>(MovementComponent::key);
    if (auto movementComponent = weakMovementComponent.lock())
    {
        std::weak_ptr<HitboxComponent> weakThis = entity->getComponentWeak<HitboxComponent>(key);
        movementComponent->addListener(weakThis);
    }

    weakSpriteComponent = entity->getComponentWeak<SpriteComponent>(SpriteComponent::key);
}

void HitboxComponent::destroy()
{
    if (auto movementComponent = weakMovementComponent.lock())
    {
        std::weak_ptr<HitboxComponent> weakThis = entity->getComponentWeak<HitboxComponent>(key);
        movementComponent->removeListener(weakThis);
    }
}

void HitboxComponent::onUnitMoveStart(const MapNode*)
{
    dirty = true;
    moving = true;
}

void HitboxComponent::onUnitPaused()
{
    // Do nothing
}

void HitboxComponent::onUnitStopped()
{
    dirty = true;
    moving = false;
}

const Rect& HitboxComponent::getHitbox() const
{
    if (dirty || moving)
    {
        hitbox = createHitbox();
        dirty = false;
    }

    return hitbox;
}

const Rect HitboxComponent::createHitbox() const
{
    /*
     * Entities are always rendered at a fixed pixel offset from the tile
     * they occupy. Thus, if we can figure out the rendered position of
     * this tile sprite (A), we can figure out the rendered position of the
     * entity (B).
     *
     *               B=======+
     *               |       |
     *      A--------|       |--------+
     *      |        |       |        |
     *      |      # |       | #      |
     *      |   #    |       |    #   |
     *      |<       +=======+       >|
     *      |   #                 #   |
     *      |      #           #      |
     *      |         #     #         |
     *      |            #            |
     *      |                         |
     *      |                         |
     *      +-------------------------+
     *
     * Note that the rendered tile position that we calculate is the
     * position BEFORE viewport scaling. If the game is not rendered in a
     * pixel-perfect manner (i.e. if the camera size, in pixels, does not
     * match the viewport), then this will not work correctly.
     *
     * For now, we assume all entities take up only one tile, so this won't
     * work properly for buildings.
     */

    // Find the rendered position of the top-left corner of the entity's tile, in pixels
    const MapNode& pos = entity->getPos();
    float tileX_px = static_cast<float>(RenderUtils::tileToPx_X(pos.x));
    float tileY_px = static_cast<float>(RenderUtils::tileToPx_Y(pos.x, pos.y));

    // Now we can find the center-bottom of the entity's hitbox
    // (this point never changes, regardless of the hitbox size).
    float hitboxOriginX = tileX_px + (unitHitboxOffsetX);
    float hitboxOriginY = tileY_px + (unitHitboxOffsetY);

    // Add a y-offset for flying Units
    if (Unit* unit = entity->as<Unit>())
    {
        hitboxOriginY += unit->getOffsetY();
    }

    // Add the last lerp offset that was used to render the entity
    if (moving)
    {
        if (auto spriteComponent = weakSpriteComponent.lock())
        {
            glm::vec2 lerpOffset = spriteComponent->lastLerpOffset;
            hitboxOriginX += lerpOffset.x;
            hitboxOriginY += lerpOffset.y;
        }
    }

    return { //
        hitboxOriginX - static_cast<float>(width) / 2.f,
        hitboxOriginY - static_cast<float>(height),
        static_cast<float>(width),
        static_cast<float>(height)
    };
}

}  // namespace Rival
