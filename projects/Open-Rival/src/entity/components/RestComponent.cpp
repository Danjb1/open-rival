#include "entity/components/RestComponent.h"

#include "entity/Entity.h"
#include "entity/Unit.h"
#include "entity/components/AttackComponent.h"
#include "entity/components/HealthComponent.h"

namespace Rival {

const std::string RestComponent::key = "rest";

RestComponent::RestComponent()
    : EntityComponent(key)
{
}

void RestComponent::onEntityFirstAddedToWorld(World*)
{
    weakHealthComp = entity->getComponentWeak<HealthComponent>(HealthComponent::key);
    weakAttackComp = entity->getComponentWeak<AttackComponent>(AttackComponent::key);
}

void RestComponent::update(int delta)
{
    if (!isResting())
    {
        restTimeElapsed = 0;
        return;
    }

    restTimeElapsed += delta;
    const int healthToRestore = restTimeElapsed / msPerHealthPoint;
    if (healthToRestore > 0)
    {
        restTimeElapsed %= msPerHealthPoint;
        weakHealthComp.lock()->addHealth(healthToRestore);
    }
}

bool RestComponent::isResting() const
{
    const auto healthComp = weakHealthComp.lock();
    if (!healthComp || healthComp->getHealth() >= healthComp->getMaxHealth())
    {
        return false;
    }

    const Unit* unit = entity->as<Unit>();
    if (!unit || unit->getState() != UnitState::Idle)
    {
        return false;
    }

    const auto attackComp = weakAttackComp.lock();
    return !attackComp || !attackComp->hasValidCurrentOrRequestedTarget();
}

}  // namespace Rival
