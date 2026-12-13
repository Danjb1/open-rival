#include "entity/components/AttackComponent.h"

#include "application/Resources.h"
#include "audio/AudioSystem.h"
#include "audio/SoundSource.h"
#include "entity/Entity.h"
#include "entity/EntityFactory.h"
#include "entity/Unit.h"
#include "entity/components/AttackListener.h"
#include "entity/components/FacingComponent.h"
#include "entity/components/MovementComponent.h"
#include "game/AttackUtils.h"
#include "game/UnitDef.h"
#include "game/World.h"
#include "utils/LogUtils.h"
#include "utils/MathUtils.h"

namespace Rival {

const std::string AttackComponent::key = "attack";

AttackComponent::AttackComponent(const AudioStore& audioStore,
        const DataStore& dataStore,
        AudioSystem& audioSystem,
        std::shared_ptr<const EntityFactory> entityFactory,
        std::shared_ptr<std::mt19937> randomizer)
    : EntityComponent(key)
    , audioStore(audioStore)
    , dataStore(dataStore)
    , audioSystem(audioSystem)
    , entityFactory(entityFactory)
    , randomizer(randomizer)
{
}

void AttackComponent::onEntityFirstAddedToWorld(World*)
{
    weakMovementComp = entity->getComponentWeak<MovementComponent>(MovementComponent::key);
    weakFacingComp = entity->getComponentWeak<FacingComponent>(FacingComponent::key);
    weakAnimationComp = entity->getComponentWeak<UnitAnimationComponent>(UnitAnimationComponent::key);

    if (auto animationComp = weakAnimationComp.lock())
    {
        std::weak_ptr<AttackComponent> weakThis = entity->getComponentWeak<AttackComponent>(key);
        animationComp->addListener(weakThis);
    }
}

void AttackComponent::destroy()
{
    if (auto animationComp = weakAnimationComp.lock())
    {
        std::weak_ptr<AttackComponent> weakThis = entity->getComponentWeak<AttackComponent>(key);
        animationComp->removeListener(weakThis);
    }
}

void AttackComponent::onAnimationFinished(UnitAnimationType animType)
{
    if (animType == UnitAnimationType::Attacking)
    {
        deliverAttack();
        attackState = AttackState::Cooldown;
        CollectionUtils::forEachWeakPtr<AttackListener>(
                listeners, [&](auto listener) { listener->onAttackFinished(); });
    }
}

void AttackComponent::update(int delta)
{
    if (attackState == AttackState::WaitingForIdle)
    {
        Unit* unit = entity->as<Unit>();
        if (unit->isBusy())
        {
            return;
        }
        attackState = AttackState::None;
    }

    if (attackState == AttackState::Attacking)
    {
        // Mid-attack (waiting for anim notify)
        return;
    }

    if (attackState == AttackState::Cooldown)
    {
        // Don't return here - we can still move towards the target even if we're on cooldown
        updateCooldown(delta);
    }

    if (hasValidCurrentTarget())
    {
        attackOrMoveToTarget();
    }
}

void AttackComponent::attackOrMoveToTarget()
{
    if (isTargetInRange())
    {
        if (attackState != AttackState::Cooldown)
        {
            requestAttack();
        }
    }
    else
    {
        // TODO: We could call prepareToMove in some kind of "earlyUpdate" method to prevent obstructions between
        // units that all start moving at the same time
        tryMoveToTarget();
    }
}

bool AttackComponent::hasValidCurrentTarget() const
{
    if (std::shared_ptr<Entity> targetEntity = weakTargetEntity.lock())
    {
        return isValidTarget(targetEntity);
    }

    return targetTile.isValid();
}

bool AttackComponent::hasValidCurrentOrRequestedTarget() const
{
    return hasValidCurrentTarget() || isValidTarget(weakRequestedTargetEntity.lock()) || requestedTargetTile.isValid();
}

bool AttackComponent::isValidTarget(std::shared_ptr<const Entity> targetEntity) const
{
    if (!targetEntity)
    {
        // Target does not exist (e.g. it has been destroyed)
        return false;
    }

    const AttackDef* attackToUse = getAttackToUse();
    if (!attackToUse)
    {
        // We have no way of attacking anything
        return false;
    }

    const HealthComponent* healthComp = targetEntity->getComponent<HealthComponent>();
    if (!healthComp)
    {
        // Can't target entities without health
        return false;
    }

    if (healthComp->isDead())
    {
        // Can't target dead entities
        return false;
    }

    const Unit* targetUnit = targetEntity->as<Unit>();
    bool isTargetFlying = targetUnit && targetUnit->isFlying();
    if (isTargetFlying && attackToUse->isMelee())
    {
        // Melee units can't target flying units
        return false;
    }

    return true;
}

void AttackComponent::deliverAttack()
{
    if (!hasValidCurrentTarget())
    {
        // Target is no longer valid - abort!
        // This may result in ranged units performing their attack animation and then no projectile spawning,
        // but this is less strange than a projectile being fired long after the target is dead!
        return;
    }

    std::shared_ptr<Entity> targetEntity = weakTargetEntity.lock();
    MapNode targetPos = getTargetPos();

    const AttackDef* attackToUse = getAttackToUse();
    if (!attackToUse)
    {
        return;
    }

    if (attackToUse->isMelee())
    {
        // targetEntity *should* always be valid at this point, since melee attacks can't target tiles
        if (targetEntity)
        {
            AttackUtils::tryApplyAttack(*attackToUse, *targetEntity, entity->getId(), *randomizer);
        }
    }
    else
    {
        spawnProjectile(*attackToUse, targetPos);
    }

    // Play sound
    const SoundBank* soundBank = audioStore.getSoundBank(attackToUse->sound);
    if (soundBank)
    {
        int soundId = soundBank->getRandomSound();
        audioSystem.playSound(audioStore, soundId);
    }

    // Start cooldown
    // TODO: This should depend on the unit's attack speed
    cooldownDuration = attackToUse->reloadTime;
}

void AttackComponent::spawnProjectile(const AttackDef& attackDef, const MapNode& targetPos)
{
    const ProjectileDef* projectileDef = dataStore.getProjectileDef(attackDef.projectile);
    if (!projectileDef)
    {
        LOG_ERROR("Invalid projectile definition found for attack: {}", attackDef.name);
        return;
    }

    World* world = entity->getWorld();
    MapNode pos = entity->getPos();

    // Projectiles face the same way as the attacker (or towards the target, if the attacker has no facing)
    const auto facingComponent = weakFacingComp.lock();
    const Facing facing = facingComponent ? facingComponent->getFacing() : MapUtils::getDir(pos, targetPos);

    auto projectile = entityFactory->createProjectile(attackDef, *projectileDef, entity->getId(), facing, targetPos);
    world->requestAddEntity(projectile, pos.x, pos.y);
}

void AttackComponent::switchToNewTarget()
{
    auto currentTargetEntity = weakTargetEntity.lock();
    auto newTargetEntity = weakRequestedTargetEntity.lock();
    bool hasChangedTarget = (currentTargetEntity != newTargetEntity) || (targetTile != requestedTargetTile);

    weakTargetEntity = weakRequestedTargetEntity;
    targetTile = requestedTargetTile;

    if (hasChangedTarget && hasValidCurrentTarget())
    {
        // Reset movement restrictions when switching to a new target
        moveToTargetCooldown = 0;
        numMovementAttempts = 0;
    }
}

void AttackComponent::updateCooldown(int delta)
{
    cooldownTimeElapsed += delta;
    if (cooldownTimeElapsed >= cooldownDuration)
    {
        cooldownTimeElapsed = 0;
        attackState = AttackState::None;
        switchToNewTarget();
    }
}

bool AttackComponent::isTargetInRange() const
{
    if (std::shared_ptr<Entity> targetEntity = weakTargetEntity.lock())
    {
        return isEntityInRange(targetEntity);
    }

    return isTargetTileInRange();
}

bool AttackComponent::isEntityInRange(const std::shared_ptr<const Entity> target) const
{
    const AttackDef* attackToUse = getAttackToUse();
    if (!attackToUse)
    {
        // No attacks; should never happen
        return false;
    }

    if (attackToUse->isMelee())
    {
        // Melee attacks cannot target flying units
        if (const auto movementComp = target->getComponent<MovementComponent>())
        {
            if (movementComp->getMovementMode() == MovementMode::Flying)
            {
                return false;
            }
        }
    }

    return isInRange(target->getPos());
}

bool AttackComponent::isTargetTileInRange() const
{
    return isInRange(targetTile);
}

bool AttackComponent::isInRange(const MapNode& node) const
{
    const AttackDef* attackToUse = getAttackToUse();
    if (!attackToUse)
    {
        return false;
    }

    if (attackToUse->isMelee())
    {
        return MapUtils::isNeighbor(entity->getPos(), node);
    }

    // Ranged attacks use logical distance (unlike melee attacks)
    const int distToTarget = MapUtils::getLogicalDistance(entity->getPos(), node);
    const int range = attackToUse->range;
    return distToTarget <= range;
}

MapNode AttackComponent::getTargetPos() const
{
    if (std::shared_ptr<Entity> targetEntity = weakTargetEntity.lock())
    {
        return targetEntity->getPos();
    }

    return targetTile;
}

void AttackComponent::requestAttack()
{
    Unit* unit = entity->as<Unit>();
    if (unit->isBusy())
    {
        // Don't interrupt another action
        unit->abortAction();
        attackState = AttackState::WaitingForIdle;
    }
    else
    {
        startAttack();
    }
}

void AttackComponent::startAttack()
{
    MapNode targetPos = getTargetPos();

    // Face the target
    if (auto facingComponent = weakFacingComp.lock())
    {
        const Facing newFacing = MapUtils::getDir(entity->getPos(), targetPos);
        facingComponent->setFacing(newFacing);
    }

    attackState = AttackState::Attacking;
    CollectionUtils::forEachWeakPtr<AttackListener>(listeners, [&](auto listener) { listener->onAttackStarted(); });
}

void AttackComponent::tryMoveToTarget()
{
    MapNode targetPos = getTargetPos();

    if (targetPos != lastTargetPosition)
    {
        // If the target has moved, reset our pathfinding restrictions
        // so we can immediately try moving towards it
        lastTargetPosition = targetPos;
        numMovementAttempts = 0;
        moveToTargetCooldown = 0;
    }

    if (numMovementAttempts > maxMovementAttempts)
    {
        // Give up
        LOG_DEBUG_CATEGORY("movement", "Giving up reaching target at ({}, {})", targetPos.x, targetPos.y);
        if (std::shared_ptr<Entity> targetEntity = weakTargetEntity.lock())
        {
            CollectionUtils::forEachWeakPtr<AttackListener>(
                    listeners, [&](auto listener) { listener->onTargetUnreachable(*targetEntity); });
        }
        clearTarget();
        return;
    }

    if (moveToTargetCooldown > 0)
    {
        // We have to wait before we can repath
        --moveToTargetCooldown;
        return;
    }

    LOG_DEBUG_CATEGORY("movement", "Trying to reach target at ({}, {})", targetPos.x, targetPos.y);
    moveToTarget(targetPos);
    ++numMovementAttempts;

    // Avoid repathing every tick.
    // This can happen if we fail to find a path, or the route is abandoned due to the target being obstructed.
    moveToTargetCooldown = repathDelay;
}

void AttackComponent::moveToTarget(const MapNode& node)
{
    auto moveComponent = weakMovementComp.lock();
    if (!moveComponent)
    {
        // We are not capable of movement
        return;
    }

    if (!moveComponent->getRoute().isEmpty() && moveComponent->getRoute().getIntendedDestination() == node)
    {
        // We are already moving towards the target
        return;
    }

    Pathfinding::Context context;
    Pathfinding::Hints hints;
    // We want units to make every effort to reach the destination;
    // this forces them to pathfind reasonably far around obstructions.
    // TODO: This might not be enough, still.
    // TODO: This causes pathfinding to take a very long time if the target is surrounded by obstructions.
    hints.obstructedMovementCost = 8;
    moveComponent->moveTo(node, context, hints);
}

void AttackComponent::clearTarget()
{
    weakRequestedTargetEntity.reset();
    weakTargetEntity.reset();
    targetTile = MapNode::Invalid;
    requestedTargetTile = MapNode::Invalid;
}

void AttackComponent::setTargetEntity(std::weak_ptr<Entity> weakNewTarget)
{
    std::shared_ptr<Entity> newTarget = weakNewTarget.lock();
    if (!isValidTarget(newTarget))
    {
        return;
    }

    if (newTarget->getId() == entity->getId())
    {
        // Can't attack self!
        return;
    }

    requestedTargetTile = MapNode::Invalid;
    weakRequestedTargetEntity = weakNewTarget;

    if (attackState == AttackState::None)
    {
        switchToNewTarget();
    }
}

void AttackComponent::setTargetTile(const MapNode& newTargetTile)
{
    if (newTargetTile == entity->getPos())
    {
        // Can't attack our own tile
        return;
    }

    // TODO: Units with ranged special attacks (e.g. flail) should be able to target tiles,
    //   but the target tile should be cleared after a single attack.
    const AttackDef* attackToUse = getAttackToUse();
    if (!attackToUse || attackToUse->isMelee())
    {
        // Melee units cannot target tiles
        return;
    }

    weakRequestedTargetEntity.reset();
    requestedTargetTile = newTargetTile;

    if (attackState == AttackState::None)
    {
        switchToNewTarget();
    }
}

void AttackComponent::addListener(std::weak_ptr<AttackListener> listener)
{
    if (listener.expired())
    {
        return;
    }
    listeners.emplace(listener);
}

void AttackComponent::removeListener(std::weak_ptr<AttackListener> listener)
{
    if (listener.expired())
    {
        return;
    }
    listeners.erase(listener);
}

void AttackComponent::registerAttack(const AttackDef* attackDefinition)
{
    attackDefinitions.push_back(attackDefinition);
}

const AttackDef* AttackComponent::getAttackToUse() const
{
    // TMP: For now, always use the first attack.
    //   Later, attacks with longer range and no mana cost should be preferred, as long as they are not on cooldown.
    //   It is also possible to set a spell as the default attack, in which case this should be used instead.
    return attackDefinitions.empty() ? nullptr : attackDefinitions[0];
}

}  // namespace Rival
