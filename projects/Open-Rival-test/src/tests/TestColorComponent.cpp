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
constexpr int defaultTeamColorsIndex = PaletteUtils::getTeamColorsIndex(playerId);

void updateFor(Unit& unit, int ms)
{
    for (int elapsed = 0; elapsed < ms; elapsed += TimeUtils::timeStepMs)
    {
        unit.update(TimeUtils::timeStepMs);
    }
}

SCENARIO("ColorComponent determines the team colors to use for an Entity", "[components][color-component]")
{
    GIVEN("A unit with a ColorComponent and a RestComponent")
    {
        World world(20, 20, false);
        std::shared_ptr<Unit> unit = EntityTestUtils::makeUnit(playerId);
        unit->attach(std::make_shared<RestComponent>());
        unit->attach(std::make_shared<ColorComponent>(defaultTeamColorsIndex));
        world.addEntity(unit, { 5, 5 });

        ColorComponent* colorComp = unit->requireComponent<ColorComponent>(ColorComponent::key);

        WHEN("the unit is not resting or selected")
        {
            THEN("it uses its team colors")
            {
                REQUIRE(colorComp->getTeamColorsIndex(false) == defaultTeamColorsIndex);
            }
        }

        WHEN("the unit is resting")
        {
            unit->requireComponent<HealthComponent>(HealthComponent::key)->addHealth(-50);

            THEN("it flashes the resting colors")
            {
                REQUIRE(colorComp->getTeamColorsIndex(false) == PaletteUtils::teamColorsIndexResting);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getTeamColorsIndex(false) == defaultTeamColorsIndex);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getTeamColorsIndex(false) == PaletteUtils::teamColorsIndexResting);
            }

            AND_WHEN("the unit is selected")
            {
                THEN("it flashes the selected colors instead")
                {
                    REQUIRE(colorComp->getTeamColorsIndex(true) == PaletteUtils::teamColorsIndexSelected);
                    updateFor(*unit, ColorComponent::flashIntervalMs);
                    REQUIRE(colorComp->getTeamColorsIndex(true) == defaultTeamColorsIndex);
                }
            }
        }

        WHEN("the unit is selected")
        {
            THEN("it flashes the selected colors")
            {
                REQUIRE(colorComp->getTeamColorsIndex(true) == PaletteUtils::teamColorsIndexSelected);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getTeamColorsIndex(true) == defaultTeamColorsIndex);
                updateFor(*unit, ColorComponent::flashIntervalMs);
                REQUIRE(colorComp->getTeamColorsIndex(true) == PaletteUtils::teamColorsIndexSelected);
            }
        }
    }
}

}  // namespace TestColorComponent
