#include "gfx/opengl/renderer/CursorRenderer.h"

#include "gfx/opengl/GLWrapper.h"

#include <cmath>  // fmod

#include "application/Resources.h"
#include "gfx/Palette.h"
#include "gfx/PaletteUtils.h"
#include "gfx/RenderUtils.h"
#include "gfx/opengl/Shaders.h"

namespace Rival {

CursorRenderer::CursorRenderer(
        const TextureStore& textureStore, const Window* window, const Input& input, float uiScale)
    : textureStore(textureStore)
    , window(window)
    , input(input)
    , uiScale(uiScale)
    , cursorRenderable(textureStore.getCursorSpritesheet(), 1)
{
}

void CursorRenderer::render(const CursorDef& cursorDef, float timeSinceLastRender)
{
    // Disable depth testing since the cursor is always on top
    glDisable(GL_DEPTH_TEST);

    // Use indexed texture shader
    glUseProgram(Shaders::indexedTextureShader.programId);

    // Determine our view-projection matrix.
    // The cursor is drawn in window pixels, so its size is independent of the window size.
    const glm::ivec2 windowSize { window->getWidth(), window->getHeight() };
    glm::mat4 viewProjMatrix = RenderUtils::createUIViewProjectionMatrix(windowSize);

    // Set uniform values
    glUniformMatrix4fv(Shaders::indexedTextureShader.viewProjMatrixUniformLoc, 1, GL_FALSE, &viewProjMatrix[0][0]);
    glUniform1i(Shaders::indexedTextureShader.texUnitUniformLoc, 0);
    glUniform1i(Shaders::indexedTextureShader.paletteTexUnitUniformLoc, 1);
    glUniform1f(Shaders::indexedTextureShader.transparentIndex, Palette::cursorTransparentColor);

    // Cursor images use the game palette
    float paletteTxY = PaletteUtils::getPaletteTxY(PaletteUtils::paletteIndexGame);
    glUniform1f(Shaders::indexedTextureShader.paletteTxYUnitUniformLoc, paletteTxY);

    // Render the cursor to the whole screen
    glViewport(0, 0, window->getWidth(), window->getHeight());

    // Determine the cursor image position, offset based on the cursor hotspot
    const glm::vec2 mousePos = input.getMousePosition();
    const glm::vec2 cursorSize = glm::vec2 { RenderUtils::cursorWidthPx, RenderUtils::cursorHeightPx } * uiScale;
    const glm::vec2 hotspot { cursorDef.hotspotX, cursorDef.hotspotY };
    const glm::vec2 position = mousePos - hotspot * cursorSize;

    // Animate
    const int spriteIndex = animateCursor(cursorDef, timeSinceLastRender);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, textureStore.getPalette()->getId());

    cursorRenderable.setSprites({ { position, cursorSize, spriteIndex } });
    cursorRenderable.draw();
}

int CursorRenderer::animateCursor(const CursorDef& cursorDef, float timeSinceLastRender)
{
    if (cursorDef == prevCursor)
    {
        // Cursor has not changed since the last frame
        if (cursorDef.startIndex == cursorDef.endIndex)
        {
            // Static cursor
            return cursorDef.startIndex;
        }
        else
        {
            // Animated cursor
            cursorAnimTime += timeSinceLastRender;

            // endIndex is inclusive
            int numFrames = cursorDef.endIndex - cursorDef.startIndex + 1;
            float totalAnimTime = timePerCursorFrame * numFrames;
            float relativeAnimTime = std::fmod(cursorAnimTime, totalAnimTime);
            int relativeIndex = static_cast<int>(relativeAnimTime / timePerCursorFrame);

            return cursorDef.startIndex + relativeIndex;
        }
    }

    // Cursor has changed
    prevCursor = cursorDef;
    cursorAnimTime = 0;
    return cursorDef.startIndex;
}

}  // namespace Rival
