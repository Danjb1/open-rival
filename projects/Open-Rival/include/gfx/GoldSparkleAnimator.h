#pragma once

#include <cstdint>  // std::uint32_t
#include <random>
#include <unordered_map>

#include "game/Tile.h"

namespace Rival {

/**
 * Randomly plays the "sparkle" animation of visible gold tiles.
 *
 * Each animation steps through the gold frames and back again (ping-pong). This is purely visual, so it uses its own
 * random number generator rather than the game's (which must stay in sync across players).
 */
class GoldSparkleAnimator
{
public:
    static constexpr float timePerFrame = 0.2f;
    static constexpr int sequenceLength = 2 * Tile::numGoldFrames - 1;  // ping-pong, visiting the last frame only once
    static constexpr float animationDuration = sequenceLength * timePerFrame;

    /** Fraction of visible gold tiles that should be animating at any time.
     * Roughly 20 tiles are animating on an 800x600 screen full of gold (~470 tiles). */
    static constexpr float targetAnimatingFraction = 20.f / 470.f;

    /** Chance per second that an idle gold tile starts animating, chosen to achieve `targetAnimatingFraction`.
     * Only idle tiles can start, hence the correction for the fraction already animating. */
    static constexpr float defaultStartRate =
            targetAnimatingFraction / ((1.f - targetAnimatingFraction) * animationDuration);

    explicit GoldSparkleAnimator(std::uint32_t seed = std::random_device {}(), float startRate = defaultStartRate);

    /** Advances all animations. Should be called once per frame, before `getFrame`. */
    void update(float timeSinceLastRender);

    /** Gets the current animation frame of a visible gold tile, randomly starting its animation if it is idle. */
    int getFrame(int tileIndex);

    int getNumAnimating() const
    {
        return static_cast<int>(animations.size());
    }

private:
    std::mt19937 rng;
    float startRate;
    float lastDelta = 0.f;

    /** Elapsed animation time, keyed by tile index. */
    std::unordered_map<int, float> animations;
};

}  // namespace Rival
