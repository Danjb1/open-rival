#pragma once

#include <memory>
#include <string>

#include "entity/components/EntityComponent.h"

namespace Rival {

class AttackComponent;
class HealthComponent;

/**
 * Component that gradually restores a Unit's health while it is idle and not attacking.
 */
class RestComponent : public EntityComponent
{
public:
    RestComponent();

    // Begin EntityComponent override
    void onEntityFirstAddedToWorld(World* world) override;
    void update(int delta) override;
    // End EntityComponent override

    /** Determines if the Unit is currently restoring health. */
    bool isResting() const;

public:
    static const std::string key;

    /** Time taken to restore 1 health point, in milliseconds (equivalent to 200 health every 30 seconds). */
    static constexpr int msPerHealthPoint = 150;

private:
    std::weak_ptr<HealthComponent> weakHealthComp;
    std::weak_ptr<AttackComponent> weakAttackComp;

    /** Time spent resting that has not yet been converted into health. */
    int restTimeElapsed = 0;
};

}  // namespace Rival
