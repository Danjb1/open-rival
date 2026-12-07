#pragma once

#include "gfx/opengl/GLWrapper.h"

#include <vector>

#include "gfx/Color.h"
#include "gfx/Text.h"

namespace Rival {

/**
 * Class that allows colored text to be rendered as textured quads.
 *
 * This creates the VAO and all necessary buffers.
 */
class TextRenderable
{
public:
    /** Constructs a TextRenderable with no text. */
    TextRenderable();

    /** Deletes a TextRenderable. */
    ~TextRenderable();

    // Allow moving but prevent copying and move-assignment
    TextRenderable(const TextRenderable& other) = delete;
    TextRenderable(TextRenderable&& other) noexcept;
    TextRenderable& operator=(const TextRenderable& other) = delete;
    TextRenderable& operator=(TextRenderable&& other) = delete;

    /** Uploads the given text to the GPU, replacing any previous text.
     * (x, y) is the start of the text's baseline. Any unsupported characters are skipped. */
    void setText(const std::vector<TextSpan>& spans, const TextProperties& newProps, float x, float y);

    /** Binds the font texture and draws the glow (if any) for the text most recently passed to setText.
     * This should be drawn using the GlowShader, before calling draw(). */
    void drawGlow() const;

    /** Binds the font texture and draws the text most recently passed to setText. */
    void draw() const;

public:
    /** Default color of in-game messages. */
    static const Color defaultColor;

    /** Default color of highlighted text in in-game messages. */
    static const Color highlightColor;

    /** Color of button labels. */
    static const Color buttonLabelColor;

    /** Color of button labels, while the button is glowing. */
    static const Color buttonLabelColorGlowing;

    /** Color of the glow applied to pressed button labels. */
    static const Color buttonGlowColor;

    /** How far the glow extends from the text, in font texels. */
    static constexpr int glowRadius = 8;

private:
    enum class Layer
    {
        Glow,
        Shadow,
        Main
    };

    std::vector<Layer> getLayers() const;
    Color getTextColor(const TextSpan& span, Layer layer) const;
    void bindTexture() const;

private:
    static constexpr int numVertexDimensions = 3;    // x, y, z
    static constexpr int numTexCoordDimensions = 2;  // u, v
    static constexpr int numColorDimensions = 3;     // r, g, b
    static constexpr int numVerticesPerChar = 4;

    /*
     * 6 indices are required to render a quad using GL_TRIANGLES:
     *  - First triangle: 0-1-2
     *  - Second triangle: 2-3-0
     */
    static constexpr int numIndicesPerChar = 6;

    static constexpr float shadowOffsetX = 0.f;
    static constexpr float shadowOffsetY = 1.f;

    GLuint vao = 0;
    GLuint positionVbo = 0;
    GLuint texCoordVbo = 0;
    GLuint colorVbo = 0;
    GLuint ibo = 0;

    /** Properties passed to the last call to setText. */
    TextProperties props;

    /** Number of indices uploaded by the last call to setText. */
    int numIndices = 0;

    /** Number of indices (at the start of the index buffer) that belong to the glow layer. */
    int numGlowIndices = 0;
};

}  // namespace Rival
