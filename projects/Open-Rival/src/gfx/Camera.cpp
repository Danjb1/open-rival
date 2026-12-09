#include "gfx/Camera.h"

#include <algorithm>  // std::max, std::min

#include "game/MapUtils.h"
#include "game/World.h"
#include "gfx/RenderUtils.h"
#include "utils/MathUtils.h"

namespace Rival {

Camera::Camera(float x, float y, float width, float height, World& world)
    : defaultWidth(width)
    , defaultHeight(height)
    , world(world)
{
    zoom = clampZoom(zoom);
    centreOnPoint(x, y);
}

void Camera::centreOnPoint(float newX, float newY)
{
    // Keep within the bounds of the map
    float cameraWidth = getWidth();
    float cameraHeight = getHeight();
    float minX = cameraWidth / 2;
    float minY = cameraHeight / 2;
    float maxX = getMapWidth() - (cameraWidth / 2);
    float maxY = getMapHeight() - (cameraHeight / 2);

    position.x = MathUtils::clampf(newX, minX, maxX);
    position.y = MathUtils::clampf(newY, minY, maxY);
}

void Camera::centreOnTile(int tileX, int tileY)
{
    float offsetY = 0;
    if (MapUtils::isLowerTile(tileX))
    {
        // Tile co-ordinates zigzag up and down within a row
        offsetY = (tileHeight / 2.0f);
    }

    centreOnPoint(tileX + (tileWidth / 2.0f), tileY + (tileHeight / 2.0f) + offsetY);
}

void Camera::translate(float dx, float dy)
{
    centreOnPoint(position.x + dx, position.y + dy);
}

float Camera::getWidth() const
{
    return defaultWidth / zoom;
}

float Camera::getHeight() const
{
    return defaultHeight / zoom;
}

float Camera::getLeft() const
{
    return position.x - getWidth() / 2;
}

float Camera::getTop() const
{
    return position.y - getHeight() / 2;
}

float Camera::getRight() const
{
    return position.x + getWidth() / 2;
}

float Camera::getBottom() const
{
    return position.y + getHeight() / 2;
}

void Camera::applyZoom(float zoomDelta)
{
    // We zoom in/out exponentially as this feels better than a linear zoom
    zoom = clampZoom(zoom * std::powf(zoomFactor, zoomDelta));

    // We call `centreOnPoint` here to perform a bounds check, since the
    // size of the visible region has now changed
    centreOnPoint(position.x, position.y);
}

void Camera::setDefaultSize(float width, float height)
{
    // Keep the top-left corner where it is, so the view only grows or shrinks at the bottom-right
    // (e.g. when resizing the window)
    const float left = getLeft();
    const float top = getTop();

    defaultWidth = width;
    defaultHeight = height;
    zoom = clampZoom(zoom);

    // This also performs a bounds check, since the size of the visible region has changed
    centreOnPoint(left + getWidth() / 2, top + getHeight() / 2);
}

float Camera::getMapWidth() const
{
    const int lastTileIndexX = world.getWidth() - 1;
    return static_cast<float>(lastTileIndexX + tileWidth);
}

float Camera::getMapHeight() const
{
    const int lastTileIndexY = world.getHeight() - 1;
    return lastTileIndexY + tileHeight + bottomEdgePadding;
}

float Camera::clampZoom(float desiredZoom) const
{
    // Never zoom out so far that we can see beyond the edge of the map,
    // or render more pixels than the framebuffer can hold.
    const float maxWidth = std::min(getMapWidth(), RenderUtils::pxToCamera_X(RenderUtils::framebufferWidthPx));
    const float maxHeight = std::min(getMapHeight(), RenderUtils::pxToCamera_Y(RenderUtils::framebufferHeightPx));

    // `minZoom` may be limited by either the width or the height
    const float minZoom = std::max({ zoomMin, defaultWidth / maxWidth, defaultHeight / maxHeight });

    // For small maps in large windows, we might have to zoom in beyond `zoomMax` so the map still fills the window
    const float maxPermittedZoom = std::max(minZoom, zoomMax);

    return MathUtils::clampf(desiredZoom, minZoom, maxPermittedZoom);
}

bool Camera::contains(float px, float py) const
{
    return px > getLeft() && px < getRight() && py > getTop() && py < getBottom();
}

}  // namespace Rival
