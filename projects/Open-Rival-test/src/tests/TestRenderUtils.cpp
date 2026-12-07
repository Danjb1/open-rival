#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <glm/vec4.hpp>

#include <cmath>  // std::round

#include "game/World.h"
#include "gfx/Camera.h"
#include "gfx/RenderUtils.h"

using namespace Rival;

namespace TestRenderUtils {

TEST_CASE("tileToPx_X calculates the correct tile position", "[render-utils]")
{
    REQUIRE(RenderUtils::tileToPx_X(0) == 0);
    REQUIRE(RenderUtils::tileToPx_X(1) == 32);
    REQUIRE(RenderUtils::tileToPx_X(2) == 64);
}

TEST_CASE("tileToPx_Y calculates the correct tile position", "[render-utils]")
{
    // First row
    REQUIRE(RenderUtils::tileToPx_Y(0, 0) == 0);
    REQUIRE(RenderUtils::tileToPx_Y(1, 0) == 16);
    REQUIRE(RenderUtils::tileToPx_Y(2, 0) == 0);
    REQUIRE(RenderUtils::tileToPx_Y(3, 0) == 16);

    // Second row
    REQUIRE(RenderUtils::tileToPx_Y(0, 1) == 32);
    REQUIRE(RenderUtils::tileToPx_Y(1, 1) == 48);
    REQUIRE(RenderUtils::tileToPx_Y(2, 1) == 32);
    REQUIRE(RenderUtils::tileToPx_Y(3, 1) == 48);
}

TEST_CASE("cameraToPx_X calculates the correct distance", "[render-utils]")
{
    REQUIRE(RenderUtils::cameraToPx_X(0.5f) == 16);
    REQUIRE(RenderUtils::cameraToPx_X(1.0f) == 32);
    REQUIRE(RenderUtils::cameraToPx_X(1.5f) == 48);
}

TEST_CASE("cameraToPx_Y calculates the correct distance", "[render-utils]")
{
    REQUIRE(RenderUtils::cameraToPx_Y(0.5f) == 16);
    REQUIRE(RenderUtils::cameraToPx_Y(1.0f) == 32);
    REQUIRE(RenderUtils::cameraToPx_Y(1.5f) == 48);
}

TEST_CASE("pxToCamera_X calculates the correct distance", "[render-utils]")
{
    REQUIRE(RenderUtils::pxToCamera_X(16.0f) == 0.5f);
    REQUIRE(RenderUtils::pxToCamera_X(32.0f) == 1.0f);
    REQUIRE(RenderUtils::pxToCamera_X(48.0f) == 1.5f);
}

TEST_CASE("pxToCamera_Y calculates the correct distance", "[render-utils]")
{
    REQUIRE(RenderUtils::pxToCamera_Y(16.0f) == 0.5f);
    REQUIRE(RenderUtils::pxToCamera_Y(32.0f) == 1.0f);
    REQUIRE(RenderUtils::pxToCamera_Y(48.0f) == 1.5f);
}

TEST_CASE("getEntityZ calculates the correct z-positions", "[render-utils]")
{
    float zStart = RenderUtils::zEntityFurthest;

    // First row
    REQUIRE(RenderUtils::getEntityZ(0, 0) == zStart - 0.0f);
    REQUIRE(RenderUtils::getEntityZ(1, 0) == zStart - 0.5f);
    REQUIRE(RenderUtils::getEntityZ(2, 0) == zStart - 0.0f);
    REQUIRE(RenderUtils::getEntityZ(3, 0) == zStart - 0.5f);

    // Second row
    REQUIRE(RenderUtils::getEntityZ(0, 1) == zStart - 1.0f);
    REQUIRE(RenderUtils::getEntityZ(1, 1) == zStart - 1.5f);
    REQUIRE(RenderUtils::getEntityZ(2, 1) == zStart - 1.0f);
    REQUIRE(RenderUtils::getEntityZ(3, 1) == zStart - 1.5f);
}

TEST_CASE("getCanvasWidth matches the viewport width exactly", "[render-utils]")
{
    // Odd sizes must not be rounded, otherwise the canvas gets stretched when drawn to the screen
    REQUIRE(RenderUtils::getCanvasWidth(RenderUtils::pxToCamera_X(800.f)) == 800);
    REQUIRE(RenderUtils::getCanvasWidth(RenderUtils::pxToCamera_X(801.f)) == 801);
    REQUIRE(RenderUtils::getCanvasWidth(RenderUtils::pxToCamera_X(1917.f)) == 1917);
}

TEST_CASE("getCanvasHeight matches the viewport height exactly", "[render-utils]")
{
    REQUIRE(RenderUtils::getCanvasHeight(RenderUtils::pxToCamera_Y(456.f)) == 456);
    REQUIRE(RenderUtils::getCanvasHeight(RenderUtils::pxToCamera_Y(457.f)) == 457);
    REQUIRE(RenderUtils::getCanvasHeight(RenderUtils::pxToCamera_Y(1033.f)) == 1033);
}

TEST_CASE("The game view's edges lie on pixel boundaries", "[render-utils]")
{
    // Map a point just inside the top-left pixel and one just inside the bottom-right pixel of an odd-sized viewport,
    // with the camera at an arbitrary (sub-pixel) position. Both should land just inside the clip-space edges.
    World world(100, 100, false);
    Camera camera(0.f, 0.f, RenderUtils::pxToCamera_X(801.f), RenderUtils::pxToCamera_Y(457.f), world);
    camera.centreOnPoint(20.0123f, 15.0456f);

    const glm::mat4 viewProj = RenderUtils::createGameViewProjectionMatrix(camera, 801, 457);
    const float left = std::round(RenderUtils::cameraToPx_X(camera.getLeft()));
    const float top = std::round(RenderUtils::cameraToPx_Y(camera.getTop()));

    const glm::vec4 topLeft = viewProj * glm::vec4(left, top, 0.f, 1.f);
    const glm::vec4 bottomRight = viewProj * glm::vec4(left + 801.f, top + 457.f, 0.f, 1.f);

    REQUIRE(topLeft.x == Catch::Approx(-1.f).margin(1e-5));
    REQUIRE(topLeft.y == Catch::Approx(1.f).margin(1e-5));
    REQUIRE(bottomRight.x == Catch::Approx(1.f).margin(1e-5));
    REQUIRE(bottomRight.y == Catch::Approx(-1.f).margin(1e-5));
}

}  // namespace TestRenderUtils
