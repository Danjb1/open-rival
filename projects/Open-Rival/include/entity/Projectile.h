#pragma once

#include <string>

#include "entity/Entity.h"
#include "game/AttackDef.h"
#include "game/MapUtils.h"

namespace Rival {

/** A projectile that can be added to the world. */
class Projectile : public Entity
{
public:
    static constexpr EntityType staticEntityType = EntityType::Projectile;

public:
    Projectile(AttackDef attackDef);

    std::string getName() const override;
    std::string getDebugName() const override;

    const AttackDef* getAttackDef() const
    {
        return &attackDef;
    }

    float getZOffset() const override;

private:
    AttackDef attackDef;
};

}  // namespace Rival
