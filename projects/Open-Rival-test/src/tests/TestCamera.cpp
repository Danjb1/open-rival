#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include "game/World.h"
#include "gfx/Camera.h"

using namespace Rival;

namespace TestCamera {

float aspectRatio = (16.0f / 9);

SCENARIO("Camera should stay in bounds", "[camera]")
{
    GIVEN("A camera looking at some point in a world")
    {
        World world(50, 50, false);
        Camera camera(25.0f, 25.0f, 20.0f, 20.0f / aspectRatio, world);

        WHEN("moving the camera left")
        {
            camera.translate(-100.0f, 0.0f);

            THEN("the camera stays in bounds")
            {
                REQUIRE(camera.getLeft() == 0.0f);
            }
        }

        WHEN("moving the camera right")
        {
            camera.translate(100.0f, 0.0f);

            THEN("the camera stays in bounds")
            {
                REQUIRE(camera.getRight() == 51.0f);
            }
        }

        WHEN("moving the camera up")
        {
            camera.translate(0.0f, -100.0f);

            THEN("the camera stays in bounds")
            {
                REQUIRE(camera.getTop() == 0.0f);
            }
        }

        WHEN("moving the camera down")
        {
            camera.translate(0.0f, 100.0f);

            THEN("the camera stays in bounds")
            {
                REQUIRE(camera.getBottom() == 50.5f);
            }
        }
    }
}

SCENARIO("Camera should point at the centre of a tile", "[camera]")
{
    GIVEN("A camera looking at some point in a world")
    {
        World world(50, 50, false);
        Camera camera(25.0f, 25.0f, 20.0f, 20.0f / aspectRatio, world);

        WHEN("centering the camera on a tile in an even-numbered column")
        {
            camera.centreOnTile(16, 25);

            THEN("the camera points at the tile's centre")
            {
                // tileX + halfTileWidth
                //  16   +     1
                REQUIRE(camera.getPosition().x == 17.0f);

                // tileY + halfTileHeight
                //  25   +     0.5
                REQUIRE(camera.getPosition().y == 25.5f);
            }
        }

        WHEN("centering the camera on a tile in an odd-numbered column")
        {
            camera.centreOnTile(17, 25);

            THEN("the camera points at the tile's centre")
            {
                // tileX + halfTileWidth
                //  17   +     1
                REQUIRE(camera.getPosition().x == 18.0f);

                // tileY + halfTileHeight + zigzagOffset
                //  25   +     0.5        +     0.5
                REQUIRE(camera.getPosition().y == 26.0f);
            }
        }
    }
}

SCENARIO("Camera should be the correct size", "[camera]")
{
    GIVEN("A camera looking at some point in a world")
    {
        World world(50, 50, false);
        Camera camera(25.0f, 25.0f, 20.0f, 20.0f / aspectRatio, world);

        WHEN("getting the camera size")
        {
            float cameraWidth = camera.getWidth();
            float cameraHeight = camera.getHeight();

            THEN("the correct dimensions are returned")
            {
                REQUIRE(cameraWidth == 20.0f);
                REQUIRE(cameraHeight == 11.25f);
            }
        }

        AND_GIVEN("The camera is fully zoomed out")
        {
            camera.applyZoom(-100.f);

            WHEN("getting the camera size")
            {
                float cameraWidth = camera.getWidth();
                float cameraHeight = camera.getHeight();

                THEN("the correct dimensions are returned")
                {
                    // At the min zoom level (0.5),
                    // twice as many tiles should be visible
                    REQUIRE(cameraWidth == 40.0f);
                    REQUIRE(cameraHeight == 22.5f);
                }
            }
        }

        AND_GIVEN("The camera is fully zoomed in")
        {
            camera.applyZoom(100.f);

            WHEN("getting the camera size")
            {
                float cameraWidth = camera.getWidth();
                float cameraHeight = camera.getHeight();

                THEN("the correct dimensions are returned")
                {
                    // At the max zoom level (2.0),
                    // half as many tiles should be visible
                    REQUIRE(cameraWidth == 10.f);
                    REQUIRE(cameraHeight == Catch::Approx(5.625f));
                }
            }
        }
    }
}

SCENARIO("Camera should not see beyond the edge of the map", "[camera]")
{
    GIVEN("A camera that is nearly as wide as the map")
    {
        World world(50, 50, false);
        Camera camera(25.0f, 25.0f, 40.0f, 40.0f / aspectRatio, world);

        WHEN("zooming out as far as possible")
        {
            camera.applyZoom(-100.f);

            THEN("the camera is no wider than the map")
            {
                REQUIRE(camera.getLeft() == Catch::Approx(0.0f));
                REQUIRE(camera.getRight() == Catch::Approx(51.0f));
            }
        }

        WHEN("the window becomes wider than the map")
        {
            camera.setDefaultSize(102.0f, 102.0f / aspectRatio);

            THEN("the camera zooms in to fill the window")
            {
                REQUIRE(camera.getZoom() == Catch::Approx(2.0f));
                REQUIRE(camera.getLeft() == Catch::Approx(0.0f));
                REQUIRE(camera.getRight() == Catch::Approx(51.0f));
            }
        }

        WHEN("the window becomes much wider than the map")
        {
            camera.setDefaultSize(204.0f, 204.0f / aspectRatio);

            THEN("the camera zooms in beyond the usual limit to fill the window")
            {
                REQUIRE(camera.getZoom() == Catch::Approx(4.0f));
                REQUIRE(camera.getLeft() == Catch::Approx(0.0f));
                REQUIRE(camera.getRight() == Catch::Approx(51.0f));
            }
        }
    }
}

}  // namespace TestCamera
