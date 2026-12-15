#pragma once

#include <memory>
#include <string>

#include "entity/Entity.h"
#include "game/EffectDef.h"
#include "utils/CollectionUtils.h"

namespace Rival {

/** Interface used to listen to Effect. */
class EffectListener
{
public:
    virtual void onEffectFinished(class Effect* effect) = 0;
};

/** A visual effect that can be added to the world. */
class Effect : public Entity
{
public:
    static constexpr EntityType staticEntityType = EntityType::Effect;

public:
    Effect(const EffectDef& effectDef)
        : Entity(staticEntityType, /* isBig = */ false)
        , effectDef(effectDef)
    {
    }

    std::string getName() const override;
    std::string getDebugName() const override;

    void addListener(std::weak_ptr<EffectListener> listener);
    void removeListener(std::weak_ptr<EffectListener> listener);

    void onAnimationFinished();

    float getZOffset() const override;

    EffectDef::Layer getLayer() const
    {
        return effectDef.layer;
    }

private:
    const EffectDef& effectDef;

    WeakPtrSet<EffectListener> listeners;
};

}  // namespace Rival
