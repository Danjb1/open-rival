#include "entity/Projectile.h"

#include "gfx/RenderUtils.h"

namespace Rival {

Projectile::Projectile(AttackDef attackDef, int attackerId)
    : Entity(staticEntityType, /* isBig = */ false)
    , attackDef(attackDef)
    , attackerId(attackerId)
{
}

std::string Projectile::getName() const
{
    // This is never displayed in-game
    return getDebugName();
}

std::string Projectile::getDebugName() const
{
    return "[Projectile] " + attackDef.name + " (" + std::to_string(id) + ")";
}

float Projectile::getZOffset() const
{
    // Projectiles should be rendered on top of other entities!
    return RenderUtils::zOffsetProjectiles;
}

}  // namespace Rival
