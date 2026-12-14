#include "game/Tile.h"

namespace Rival {

Tile::Tile(const TileType type, const std::uint8_t txIndex)
    : type(type)
    , txIndex(txIndex)
{
}

}  // namespace Rival
