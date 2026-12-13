#pragma once

#include <random>

namespace Rival {

class AttackDef;
class Entity;

namespace AttackUtils {

/** Damages the target and notifies it of the attacker (which may no longer exist). */
bool tryApplyAttack(const AttackDef& attackDef,
        Entity& target,
        int attackerId,
        std::mt19937& randomizer,
        float damageMultiplier = 1.f);

}
}  // namespace Rival
