#include "gfx/opengl/renderer/GameRenderer.h"

#include "gfx/opengl/GLWrapper.h"
#include <glm/vec3.hpp>
#pragma warning(push)
#pragma warning(disable : 4127)
#include <glm/gtc/matrix_transform.hpp>
#pragma warning(pop)

#include "application/Resources.h"
#include "game/GameState.h"
#include "game/PlayerContext.h"
#include "game/PlayerState.h"
#include "game/World.h"
#include "gfx/Camera.h"
#include "gfx/Palette.h"
#include "gfx/RenderUtils.h"
#include "gfx/opengl/Shaders.h"
#include "utils/Rect.h"
#include "window/Window.h"

namespace Rival {

GameRenderer::GameRenderer(const GameState& game,
        const Window* window,
        const World& world,
        const PlayerStore& playerStore,
        const Camera& camera,
        const Rect& viewport,
        const Resources& res,
        const PlayerContext& playerContext)
    : game(game)
    , window(window)
    , world(world)
    , camera(camera)
    , viewport(viewport)
    , res(res)
    , playerContext(playerContext)
    , gameFbo(RenderUtils::framebufferWidthPx, RenderUtils::framebufferHeightPx, true)
    , gameFboRenderer(gameFbo)
    , tileRenderer(res.getTileSpritesheet(world.isWilderness()), res.getPalette())
    , mapBorderRenderer(playerStore.getLocalPlayerState().getRace(),
              world.getWidth(),
              world.getHeight(),
              res.getMapBorderSpritesheet(),
              res.getPalette())
    , fogRenderer(res.getFogSpritesheet(), res.getPalette(), playerStore)
    , entityRenderer(res, playerContext, playerStore)
    , entityOverlayRenderer(res, playerContext)
    , dragSelectRenderer(playerContext)
    , buildingPlacementRenderer(res, playerContext, playerStore)
{
}

void GameRenderer::render(const FrameTiming& frameTiming)
{
    renderGameViaFramebuffer(frameTiming);
    renderDragSelect();
}

CursorDef GameRenderer::getCurrentCursor() const
{
    return Cursor::getCurrentCursor(game, playerContext);
}

void GameRenderer::renderGameViaFramebuffer(const FrameTiming& frameTiming)
{
    // Render to our framebuffer.
    // Here the viewport specifies the region of the framebuffer texture
    // that we render onto, in pixels. We use the camera size here; if the
    // camera is wider, more pixels are visible, and thus we need a larger
    // render target.
    glBindFramebuffer(GL_FRAMEBUFFER, gameFbo.getId());
    int canvasWidth = RenderUtils::getCanvasWidth(camera.getWidth());
    int canvasHeight = RenderUtils::getCanvasHeight(camera.getHeight());
    glViewport(0, 0, canvasWidth, canvasHeight);
    renderGame(canvasWidth, canvasHeight, frameTiming);

    // Render the framebuffer to the screen.
    // Here the viewport specifies the region of the game window that we
    // render onto, in pixels.
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(static_cast<int>(viewport.x),
            // Adjust for OpenGL origin
            static_cast<int>(window->getHeight() - (viewport.y + viewport.height)),
            static_cast<int>(viewport.width),
            static_cast<int>(viewport.height));
    renderFramebuffer(canvasWidth, canvasHeight);
}

void GameRenderer::renderGame(int viewportWidth, int viewportHeight, const FrameTiming& frameTiming)
{
    // Clear framebuffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Enable depth testing so we can rely on z co-ordinates for sprite
    // ordering
    glEnable(GL_DEPTH_TEST);

    // Use indexed texture shader
    glUseProgram(Shaders::worldShader.programId);

    // Determine our view-projection matrix
    glm::mat4 viewProjMatrix = RenderUtils::createGameViewProjectionMatrix(camera, viewportWidth, viewportHeight);

    // Set uniform values
    glUniformMatrix4fv(Shaders::worldShader.viewProjMatrixUniformLoc, 1, GL_FALSE, &viewProjMatrix[0][0]);
    glUniform1i(Shaders::worldShader.texUnitUniformLoc, 0);
    glUniform1i(Shaders::worldShader.paletteTexUnitUniformLoc, 1);
    glUniform1i(Shaders::worldShader.teamColorMaskUnitUniformLoc, 2);
    glUniform1i(Shaders::worldShader.teamColorIndexUniformLoc, -1);
    glUniform1f(Shaders::worldShader.transparentIndex, Palette::globalTransparentColor);  // Enable transparency

    // Render Tiles
    tileRenderer.render(frameTiming.timeSinceLastRender, camera, world.getTiles(), world.getWidth(), world.getHeight());

    // Render Entities
    entityRenderer.render(camera, world, frameTiming.timeSinceLastUpdate);

    // Render Fog of War.
    // This covers everything rendered so far, so we can skip depth testing.
    glDisable(GL_DEPTH_TEST);
    fogRenderer.render(camera, world, game.isBlackLayerEnabled(), game.isFogLayerEnabled());

    // Render Entities that should not be covered by the fog
    entityRenderer.renderAboveFog(frameTiming.timeSinceLastUpdate);
    glEnable(GL_DEPTH_TEST);

    // Render Map Borders (after the fog, so they are not covered by it)
    mapBorderRenderer.render();

    // Render overlays
    renderGameOverlays(viewProjMatrix);
}

void GameRenderer::renderGameOverlays(const glm::mat4& viewProjMatrix)
{
    // Disable depth testing since the overlays are always on top
    glDisable(GL_DEPTH_TEST);

    entityOverlayRenderer.prepare(world);

    glUseProgram(Shaders::boxShader.programId);
    glUniformMatrix4fv(Shaders::boxShader.viewProjMatrixUniformLoc, 1, GL_FALSE, &viewProjMatrix[0][0]);
    entityOverlayRenderer.renderBoxes();

    glUseProgram(Shaders::indexedTextureShader.programId);
    glUniformMatrix4fv(Shaders::indexedTextureShader.viewProjMatrixUniformLoc, 1, GL_FALSE, &viewProjMatrix[0][0]);
    glUniform1f(Shaders::indexedTextureShader.transparentIndex, -1);  // Disable transparency
    entityOverlayRenderer.renderTextures();
    buildingPlacementRenderer.render(*world.getPassabilityMap());
}

void GameRenderer::renderFramebuffer(int srcWidth, int srcHeight) const
{
    // Clear screen
    glClear(GL_COLOR_BUFFER_BIT);

    // Disable depth testing since we are rendering a single texture
    // directly to the screen
    glDisable(GL_DEPTH_TEST);

    // Use texture shader
    glUseProgram(Shaders::textureShader.programId);

    // Set uniform values
    glUniformMatrix4fv(Shaders::textureShader.viewProjMatrixUniformLoc,
            1,
            GL_FALSE,
            &FramebufferRenderer::viewProjectionMatrix[0][0]);
    glUniform1i(Shaders::textureShader.texUnitUniformLoc, 0);

    // Render framebuffer to screen.
    // At a zoom level of 1, this will result in pixel-perfect rendering.
    // A higher zoom level will result in a smaller sample, which will
    // then be stretched to fill the viewport.
    gameFboRenderer.render(srcWidth, srcHeight);
}

void GameRenderer::renderDragSelect()
{
    if (playerContext.getCurrentAction() != PlayerAction::DragSelect)
    {
        return;
    }

    // Disable depth testing since the drag-select is always on top
    glDisable(GL_DEPTH_TEST);

    // Use box shader
    glUseProgram(Shaders::boxShader.programId);

    // Determine our view-projection matrix.
    // The drag-select area is stored in window pixels (mouse co-ordinates).
    const glm::ivec2 windowSize { window->getWidth(), window->getHeight() };
    glm::mat4 viewProjMatrix = RenderUtils::createUIViewProjectionMatrix(windowSize);

    // Set uniform values
    glUniformMatrix4fv(Shaders::boxShader.viewProjMatrixUniformLoc, 1, GL_FALSE, &viewProjMatrix[0][0]);

    // Render the drag-select to the screen
    glViewport(0, 0, window->getWidth(), window->getHeight());
    dragSelectRenderer.render();
}

}  // namespace Rival
