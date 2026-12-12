#include "entity/Palisade.h"

namespace Rival {

std::string Palisade::getName() const
{
    // This is never displayed in-game
    return getDebugName();
}

std::string Palisade::getDebugName() const
{
    return "Palisade (" + std::to_string(id) + ")";
}

}  // namespace Rival
