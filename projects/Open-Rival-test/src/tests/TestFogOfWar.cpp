#include <catch2/catch_test_macros.hpp>

#include "game/FogOfWar.h"
#include "game/MapUtils.h"

using namespace Rival;

namespace TestFogOfWar {

SCENARIO("FogOfWar tracks explored and visible tiles", "[fog-of-war]")
{
    GIVEN("A new FogOfWar")
    {
        FogOfWar fog(10, 10);

        THEN("no tiles are explored or visible")
        {
            REQUIRE(fog.isExplored({ 5, 5 }) == false);
            REQUIRE(fog.isVisible({ 5, 5 }) == false);
        }

        WHEN("sight is added")
        {
            fog.addSight({ 4, 4 }, 2);

            THEN("tiles within the radius are explored and visible")
            {
                REQUIRE(fog.isExplored({ 4, 4 }));
                REQUIRE(fog.isVisible({ 4, 4 }));
                REQUIRE(fog.isExplored({ 4, 3 }));
                REQUIRE(fog.isVisible({ 4, 3 }));
            }

            THEN("tiles outside the radius are not explored or visible")
            {
                REQUIRE(fog.isExplored({ 4, 2 }) == false);
                REQUIRE(fog.isVisible({ 4, 2 }) == false);
            }

            AND_WHEN("the same sight is removed")
            {
                fog.removeSight({ 4, 4 }, 2);

                THEN("tiles are no longer visible, but remain explored")
                {
                    REQUIRE(fog.isVisible({ 4, 4 }) == false);
                    REQUIRE(fog.isExplored({ 4, 4 }));
                }
            }
        }

        WHEN("two overlapping sources of sight are added, and one is removed")
        {
            fog.addSight({ 4, 4 }, 2);
            fog.addSight({ 6, 4 }, 2);
            fog.removeSight({ 4, 4 }, 2);

            THEN("tiles covered by the remaining source are still visible")
            {
                REQUIRE(fog.isVisible({ 5, 4 }));
                REQUIRE(fog.isVisible({ 6, 4 }));
            }

            THEN("tiles covered only by the removed source are no longer visible")
            {
                REQUIRE(fog.isVisible({ 2, 4 }) == false);
            }
        }

        WHEN("sight is added at the edge of the map")
        {
            fog.addSight({ 0, 0 }, 3);

            THEN("tiles within the map are visible")
            {
                REQUIRE(fog.isVisible({ 0, 0 }));
                REQUIRE(fog.isVisible({ 1, 0 }));
            }
        }
    }
}

}  // namespace TestFogOfWar
