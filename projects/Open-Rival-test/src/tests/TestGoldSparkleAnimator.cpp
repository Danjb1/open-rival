#include <catch2/catch_test_macros.hpp>

#include <vector>

#include "gfx/GoldSparkleAnimator.h"

using namespace Rival;

namespace TestGoldSparkleAnimator {

constexpr std::uint32_t seed = 1234;

SCENARIO("Gold tiles never animate if their start rate is zero", "[gold-sparkle]")
{
    GoldSparkleAnimator animator(seed, 0.f);

    for (int i = 0; i < 100; ++i)
    {
        animator.update(1.f);
        REQUIRE(animator.getFrame(0) == 0);
    }
    REQUIRE(animator.getNumAnimating() == 0);
}

SCENARIO("Gold tile animations ping-pong through all frames", "[gold-sparkle]")
{
    GIVEN("A gold tile that has just started animating")
    {
        GoldSparkleAnimator animator(seed, 1e6f);
        animator.update(0.01f);
        animator.getFrame(0);
        REQUIRE(animator.getNumAnimating() == 1);

        THEN("it steps through each frame and back again, then stops")
        {
            // Sample half-way through each frame to avoid floating-point boundaries
            animator.update(GoldSparkleAnimator::timePerFrame / 2);

            std::vector<int> frames;
            for (int i = 0; i < GoldSparkleAnimator::sequenceLength; ++i)
            {
                frames.push_back(animator.getFrame(0));
                animator.update(GoldSparkleAnimator::timePerFrame);
            }

            REQUIRE(frames == std::vector<int> { 0, 1, 2, 3, 4, 3, 2, 1, 0 });
            REQUIRE(animator.getNumAnimating() == 0);
        }
    }
}

SCENARIO("Roughly the target fraction of gold tiles are animating at once", "[gold-sparkle]")
{
    GIVEN("A screen full of gold tiles")
    {
        constexpr int numTiles = 470;
        constexpr float frameTime = 1.f / 60.f;
        GoldSparkleAnimator animator(seed);

        WHEN("they are rendered for a while")
        {
            // Warm up until the number of animations stabilises
            for (int frame = 0; frame < 600; ++frame)
            {
                animator.update(frameTime);
                for (int i = 0; i < numTiles; ++i)
                {
                    animator.getFrame(i);
                }
            }

            long long totalAnimating = 0;
            constexpr int numFrames = 3600;
            for (int frame = 0; frame < numFrames; ++frame)
            {
                animator.update(frameTime);
                for (int i = 0; i < numTiles; ++i)
                {
                    animator.getFrame(i);
                }
                totalAnimating += animator.getNumAnimating();
            }

            THEN("about 20 are animating on average")
            {
                const float average = static_cast<float>(totalAnimating) / numFrames;
                REQUIRE(average > 17.f);
                REQUIRE(average < 23.f);
            }
        }
    }
}

}  // namespace TestGoldSparkleAnimator
