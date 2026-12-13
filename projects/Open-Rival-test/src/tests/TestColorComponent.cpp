#include <catch2/catch_test_macros.hpp>

#include <memory>

#include "entity/Unit.h"
#include "entity/components/ColorComponent.h"
#include "entity/components/HealthComponent.h"
#include "entity/components/RestComponent.h"
#include "game/World.h"
#include "gfx/PaletteUtils.h"
#include "utils/EntityTestUtils.h"
#include "utils/TimeUtils.h"

using namespace Rival;

namespace TestColorComponent {

constexpr int playerId = 2;
constexpr int defaultPaletteIndex = PaletteUtils::paletteIndexGame + playerId;

void updateFor(Unit& unit, int ms)
{
    for (int elapsed = 0; elapsed < ms; elapsed += TimeUtils::timeStepMs)
    {
        unit.update(TimeUtils::timeStepMs);
    }
}

SCENARIO("ColorComponent determines the palette to use for an Entity", "[components][color-component]")
{
    GIVEN("A unit with a ColorComponent and a RestComponent")
    {
        World world(20, 20, false);
        std::shared_ptr<Unit> unit = EntityTestUtils::makeUnit(playerId);
        unit->attach(std::make_shared<RestComponent>());
        unit->attach(std::make_shared<ColorComponent>(defaultPaletteIndex));
        world.addEntity(unit, { 5, 5 });

        ColorComponent* colorComp = unit->requireComponent<ColorComponent>(ColorComponent::key);

        WHEN("the unit is not resting or selected")
        {
            THEN("it uses the default palette")
            {
                REQUIRE(colorComp->getPaletteIndex(false) == defaultPaletteIndex);
            }
        }

        WHEN("the unit is resting")
        {
            unit->requireComponent<HealthComponent>(HealthComponent::key)->addHealth(-50);

            THEN("it flashes the resting palette")
            {
                REQUIRE(colorComp->getPaletteIndex(false) == PaletteUtils::paletteIndexResting);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getPaletteIndex(false) == defaultPaletteIndex);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getPaletteIndex(false) == PaletteUtils::paletteIndexResting);
            }

            AND_WHEN("the unit is selected")
            {
                THEN("it flashes the selected palette instead")
                {
                    REQUIRE(colorComp->getPaletteIndex(true) == PaletteUtils::paletteIndexSelected);
                    updateFor(*unit, ColorComponent::flashIntervalMs);
                    REQUIRE(colorComp->getPaletteIndex(true) == defaultPaletteIndex);
                }
            }
        }

        WHEN("the unit is selected")
        {
            THEN("it flashes the selected palette")
            {
                REQUIRE(colorComp->getPaletteIndex(true) == PaletteUtils::paletteIndexSelected);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getPaletteIndex(true) == defaultPaletteIndex);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getPaletteIndex(true) == PaletteUtils::paletteIndexSelected);
            }
        }
    }
}

}  // namespace TestColorComponent
