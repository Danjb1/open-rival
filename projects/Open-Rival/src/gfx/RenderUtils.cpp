#include "gfx/RenderUtils.h"

#include <glm/vec3.hpp>

#include <cmath>  // std::lround, std::round
#pragma warning(push)
#pragma warning(disable : 4127)
#include <glm/gtc/matrix_transform.hpp>
#pragma warning(pop)

#include "game/MapUtils.h"
#include "gfx/Camera.h"
#include "gfx/Spritesheet.h"

namespace Rival { namespace RenderUtils {

int tileToPx_X(int x)
{
    // Tile co-ordinates are consistent in the x direction.
    // We divide by 2 because the tiles overlap; 10 tiles in a row
    // actually have the width of 5.
    return x * (tileWidthPx / 2);
}

int tileToPx_Y(int x, int y)
{
    // Rows are positioned directly below each other
    int renderPos = y * tileHeightPx;

    if (MapUtils::isLowerTile(x))
    {
        // Tile co-ordinates zigzag up and down within a row
        renderPos += (tileHeightPx / 2);
    }

    return renderPos;
}

float cameraToPx_X(float x)
{
    // Same as tileToPx_X, above, but using floats, since the camera can be
    // "between" tiles.
    return x * static_cast<float>(tileWidthPx / 2);
}

float cameraToPx_Y(float y)
{
    // Same as tileToPx_Y, above, but using floats, since the camera can be
    // "between" tiles. This also the omits the zigzagging aspect, since we
    // don't want the camera to move up and down when panning left and
    // right!
    return y * tileHeightPx;
}

float pxToCamera_X(float x)
{
    // This is the reverse of cameraToPx_X
    return 2 * (x / tileWidthPx);
}

float pxToCamera_Y(float y)
{
    // This is the reverse of cameraToPx_Y
    return y / tileHeightPx;
}

float getEntityZ(int x, int y)
{
    // Depth is controlled by the y-position, so entities further down the
    // map will be rendered on top
    float z = zEntityFurthest - static_cast<float>(y);

    // Tiles in a given row zigzag up and down.
    // Entities at the bottom of this zigzag should be rendered on top
    // of others in the same row.
    if (MapUtils::isLowerTile(x))
    {
        z -= 0.5f;
    }

    return z;
}

int getCanvasWidth(float cameraWidth)
{
    // At the default zoom level, this must match the viewport size *exactly*; otherwise, the canvas would be stretched
    // when it is drawn to the screen, causing rows / columns of pixels to be duplicated or lost.
    return static_cast<int>(std::lround(cameraToPx_X(cameraWidth)));
}

int getCanvasHeight(float cameraHeight)
{
    // See comments in `getCanvasWidth`.
    return static_cast<int>(std::lround(cameraToPx_Y(cameraHeight)));
}

glm::ivec2 getUISize(double aspectRatio)
{
    const int uiWidth = static_cast<int>(uiHeight * aspectRatio);
    return { uiWidth, uiHeight };
}

glm::mat4 createViewMatrix(float cameraX, float cameraY)
{
    // This assumes our vertices are positioned using this co-ordinate system:
    //  - +x points right
    //  - +y points down
    //  - +z points out of the screen
    return glm::lookAt(glm::vec3(cameraX, cameraY, cameraZ),  // camera position
            glm::vec3(cameraX, cameraY, 0.f),                 // look at
            upVector                                          // camera up
    );
}

glm::mat4 createProjectionMatrix(float width, float height)
{
    const float left = -width / 2.0f;
    const float top = height / 2.0f;
    const float right = width / 2.0f;
    const float bottom = -height / 2.0f;
    const float near = nearPlane;
    const float far = farPlane;
    return glm::ortho(left, right, bottom, top, near, far);
}

glm::mat4 createGameViewProjectionMatrix(const Camera& camera, int viewportWidth, int viewportHeight)
{
    // The camera co-ordinates are in camera units, but our vertices are
    // positioned using pixels. Therefore we need to convert the camera
    // co-ordinates to pixels, too.
    //
    // For pixel-perfect rendering, the edges of the view must lie exactly
    // on pixel boundaries, so we snap the top-left corner to a whole pixel
    // and centre the view based on that. (The centre itself may lie halfway
    // between 2 pixels if the viewport size is odd, but this is represented
    // exactly by a float.)
    const float left = std::round(cameraToPx_X(camera.getLeft()));
    const float top = std::round(cameraToPx_Y(camera.getTop()));
    const float cameraX = left + viewportWidth / 2.0f;
    const float cameraY = top + viewportHeight / 2.0f;
    const glm::mat4 view = createViewMatrix(cameraX, cameraY);

    // The projection size must match the viewport size *exactly* in order
    // to achieve pixel-perfect rendering. Any differences here could
    // result in seams between tiles.
    const glm::mat4 projection =
            createProjectionMatrix(static_cast<float>(viewportWidth), static_cast<float>(viewportHeight));

    // Combine matrices
    return projection * view;
}

glm::mat4 createMenuViewProjectionMatrix(double aspectRatio)
{
    return createUIViewProjectionMatrix(getUISize(aspectRatio));
}

glm::mat4 createUIViewProjectionMatrix(const glm::ivec2& uiSize)
{
    // We position our camera to look at the centre of the UI
    const float cameraX = uiSize.x / 2.0f;
    const float cameraY = uiSize.y / 2.0f;
    const glm::mat4 view = createViewMatrix(cameraX, cameraY);

    // Determine projection matrix
    const glm::mat4 projection = createProjectionMatrix(static_cast<float>(uiSize.x), static_cast<float>(uiSize.y));

    // Combine matrices
    return projection * view;
}

}}  // namespace Rival::RenderUtils
