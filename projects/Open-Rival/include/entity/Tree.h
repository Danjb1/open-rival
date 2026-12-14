#pragma once

#include <string>

#include "entity/Entity.h"

namespace Rival {

/** A Tree that can be harvested for wood. */
class Tree : public Entity
{
public:
    static constexpr EntityType staticEntityType = EntityType::Tree;

public:
    Tree()
        : Entity(staticEntityType, /* isBig = */ false)
    {
    }

    std::string getName() const override;
    std::string getDebugName() const override;

protected:
    void onReady() override;
    void onRemovedFromWorld() override;
};

}  // namespace Rival
