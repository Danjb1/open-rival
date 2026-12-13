#pragma once

#include <memory>
#include <string>

#include "entity/components/AttackListener.h"
#include "entity/components/EntityComponent.h"
#include "game/MapUtils.h"
#include "game/ProximityListener.h"

namespace Rival {

class AttackComponent;
class MovementComponent;

/**
 * Component that makes an idle Unit attack enemies that come within its range, or that attack it.
 *
 * Note that the range stat shown when a unit is selected is the range of the current attack, which is distinct from
 * the unit's own range. A unit with a reduced range can still use the full range of their attack, but they will not
 * auto-target enemies outside of their own personal range.
 *
 * TODO: Melee units seem to be the exception to this rule as they will seek out nearby enemies.
 */
class AutoTargetComponent
    : public EntityComponent
    , public ProximityListener
    , public AttackListener
{
public:
    AutoTargetComponent(int range);

    // Begin EntityComponent override
    void onEntityFirstAddedToWorld(World* world) override;
    void onEntityRemovedFromWorld(World* world) override;
    void destroy() override;
    void update(int delta) override;
    // End EntityComponent override

    // Begin ProximityListener override
    void onProximityEvent(int entityId) override;
    // End ProximityListener override

    // Begin AttackListener override
    void onAttackStarted() override {}
    void onAttackFinished() override {}
    void onTargetUnreachable(const Entity& target) override;
    // End AttackListener override

    /** Called when our Entity is damaged by an attack. */
    void onAttacked(int attackerId);

public:
    static const std::string key;

private:
    /** Determines if the Unit is free to pick a new target. */
    bool shouldLookForTarget() const;

    void startListening();
    void stopListening();

    /** Determines if the given Entity is an enemy that we can attack. */
    bool isValidTarget(std::shared_ptr<const Entity> candidate) const;

    /** Targets the given attacker, if valid. Unlike other targets, this can be outside of our range. */
    bool tryCounterattack(int attackerId);

    /** Targets the nearest valid enemy within range, if any. */
    void tryAcquireTarget();

private:
    int range;

    std::weak_ptr<AttackComponent> weakAttackComp;
    std::weak_ptr<MovementComponent> weakMovementComp;

    /** Whether we are currently listening for nearby Entities. */
    bool isListening = false;

    /** Position at which we are listening for nearby Entities. */
    MapNode listeningPos = MapNode::Invalid;

    /** Whether an enemy may have come within range since we last looked. */
    bool isScanRequested = false;

    /** The nearest Entity that has attacked us since our last update. */
    int pendingAttackerId = -1;

    /** An enemy we failed to reach. This is ignored until it moves, otherwise we would keep trying to reach it. */
    int ignoredEntityId = -1;
    MapNode ignoredEntityPos = MapNode::Invalid;
};

}  // namespace Rival
