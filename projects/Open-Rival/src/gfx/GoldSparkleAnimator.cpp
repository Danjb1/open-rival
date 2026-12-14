#include "gfx/GoldSparkleAnimator.h"

namespace Rival {

GoldSparkleAnimator::GoldSparkleAnimator(std::uint32_t seed, float startRate)
    : rng(seed)
    , startRate(startRate)
{
}

void GoldSparkleAnimator::update(float timeSinceLastRender)
{
    lastDelta = timeSinceLastRender;

    for (auto it = animations.begin(); it != animations.end();)
    {
        it->second += timeSinceLastRender;
        if (it->second >= animationDuration)
        {
            it = animations.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

int GoldSparkleAnimator::getFrame(int tileIndex)
{
    const auto it = animations.find(tileIndex);
    if (it == animations.end())
    {
        // Randomly start the sparkle animation for tiles that are not currently animating.
        // If `startRate` is the chance to animate per second, `startRate * delta` is the chance to animate this frame.
        std::uniform_real_distribution<float> distribution(0.f, 1.f);
        if (distribution(rng) < startRate * lastDelta)
        {
            animations[tileIndex] = 0.f;
        }
        return 0;
    }

    // Ping-pong: count up to the last frame, then back down
    const int step = static_cast<int>(it->second / timePerFrame);
    return step < Tile::numGoldFrames ? step : sequenceLength - 1 - step;
}

}  // namespace Rival
