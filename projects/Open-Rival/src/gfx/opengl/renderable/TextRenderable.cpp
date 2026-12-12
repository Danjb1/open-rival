#include "gfx/opengl/renderable/TextRenderable.h"

#include <utility>  // std::exchange

#include "gfx/Font.h"
#include "gfx/opengl/Shaders.h"
#include "utils/LogUtils.h"

namespace Rival {

const Color TextRenderable::defaultColor = Color::makeRgb(255, 221, 65);
const Color TextRenderable::highlightColor = Color::makeRgb(255, 43, 40);
const Color TextRenderable::buttonLabelColor = Color::makeRgb(228, 179, 81);
const Color TextRenderable::buttonLabelColorGlowing = Color::makeRgb(252, 219, 84);
const Color TextRenderable::buttonGlowColor = Color::makeRgb(255, 186, 0);

static_assert(TextRenderable::glowRadius <= Font::charPadding, "Glow would bleed into neighbouring characters");

TextRenderable::TextRenderable()
{
    // Generate VAO
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    // Generate VBOs
    glGenBuffers(1, &positionVbo);
    glGenBuffers(1, &texCoordVbo);
    glGenBuffers(1, &colorVbo);
    glGenBuffers(1, &ibo);

    // Describe the vertex attributes (the buffers are sized in setText)
    glBindBuffer(GL_ARRAY_BUFFER, positionVbo);
    glVertexAttribPointer(Shaders::vertexAttribIndex,
            numVertexDimensions,
            GL_FLOAT,
            GL_FALSE,
            numVertexDimensions * sizeof(GLfloat),
            nullptr);

    glBindBuffer(GL_ARRAY_BUFFER, texCoordVbo);
    glVertexAttribPointer(Shaders::texCoordAttribIndex,
            numTexCoordDimensions,
            GL_FLOAT,
            GL_FALSE,
            numTexCoordDimensions * sizeof(GLfloat),
            nullptr);

    glBindBuffer(GL_ARRAY_BUFFER, colorVbo);
    glVertexAttribPointer(Shaders::colorAttribIndex,
            numColorDimensions,
            GL_FLOAT,
            GL_FALSE,
            numColorDimensions * sizeof(GLfloat),
            nullptr);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

    // Enable vertex attributes
    glEnableVertexAttribArray(Shaders::vertexAttribIndex);
    glEnableVertexAttribArray(Shaders::texCoordAttribIndex);
    glEnableVertexAttribArray(Shaders::colorAttribIndex);
}

TextRenderable::TextRenderable(TextRenderable&& other) noexcept
    // Reset the source object so its destructor is harmless
    : vao(std::exchange(other.vao, 0))
    , positionVbo(std::exchange(other.positionVbo, 0))
    , texCoordVbo(std::exchange(other.texCoordVbo, 0))
    , colorVbo(std::exchange(other.colorVbo, 0))
    , ibo(std::exchange(other.ibo, 0))
    , props(std::move(other.props))
    , numIndices(other.numIndices)
    , numGlowIndices(other.numGlowIndices)
{
}

TextRenderable::~TextRenderable()
{
    if (!vao)
    {
        return;
    }

    // Clean up
    glBindVertexArray(vao);
    {
        glBindBuffer(GL_ARRAY_BUFFER, positionVbo);
        glDeleteBuffers(1, &positionVbo);
        glBindBuffer(GL_ARRAY_BUFFER, texCoordVbo);
        glDeleteBuffers(1, &texCoordVbo);
        glBindBuffer(GL_ARRAY_BUFFER, colorVbo);
        glDeleteBuffers(1, &colorVbo);
        glBindBuffer(GL_ARRAY_BUFFER, ibo);
        glDeleteBuffers(1, &ibo);
    }
    glDeleteVertexArrays(1, &vao);
    glBindVertexArray(0);
}

void TextRenderable::setText(const std::vector<TextSpan>& spans, const TextProperties& newProps, float x, float y)
{
    props = newProps;
    const Font& font = *props.font;
    const float glyphScale = font.getGlyphScale(props.scale);

    std::vector<GLfloat> vertexData;
    std::vector<GLfloat> texCoordData;
    std::vector<GLfloat> colorData;
    std::vector<GLuint> indexData;
    int numCharsAdded = 0;
    numGlowIndices = 0;

    // The glow quads are enlarged to leave room for the glow around each glyph
    const float texelWidth = 1.f / font.getTexture()->getWidth();
    const float texelHeight = 1.f / font.getTexture()->getHeight();

    // Each layer is a full copy of the text, drawn in order so that later layers appear on top
    for (const Layer layer : getLayers())
    {
        const bool isShadow = layer == Layer::Shadow;
        const bool isGlow = layer == Layer::Glow;
        const float layerX = isShadow ? x + shadowOffsetX : x;
        const float layerY = isShadow ? y + shadowOffsetY : y;
        const int expandTexels = isGlow ? glowRadius : 0;
        const float expand = expandTexels * glyphScale;
        float penX = layerX;

        for (const TextSpan& span : spans)
        {
            // TODO: make this const - extract all this to a function
            const Color color = getTextColor(span, layer);

            for (char c : span.text)
            {
                const CharData* charData = font.getCharData(c);
                if (!charData)
                {
                    LOG_WARN("Trying to render unsupported character: {}", c);
                    continue;
                }

                if (c == ' ')
                {
                    // Nothing to render for spaces
                    penX += charData->advance * glyphScale;
                    continue;
                }

                const float x1 = penX + charData->bearing.x * glyphScale - expand;
                const float y1 = layerY - charData->bearing.y * glyphScale - expand;
                const float x2 = penX + (charData->bearing.x + charData->size.x) * glyphScale + expand;
                const float y2 = layerY + (charData->size.y - charData->bearing.y) * glyphScale + expand;
                const float z = 0.f;

                /* clang-format off */
                vertexData.insert(vertexData.end(), {
                    x1, y1, z,
                    x2, y1, z,
                    x2, y2, z,
                    x1, y2, z
                });
                /* clang-format on */

                const float tx1 = charData->txCoords[0] - expandTexels * texelWidth;
                const float ty1 = charData->txCoords[1] - expandTexels * texelHeight;
                const float tx2 = charData->txCoords[2] + expandTexels * texelWidth;
                const float ty2 = charData->txCoords[3] + expandTexels * texelHeight;

                /* clang-format off */
                texCoordData.insert(texCoordData.end(), {
                    tx1, ty1,
                    tx2, ty1,
                    tx2, ty2,
                    tx1, ty2
                });
                /* clang-format on */

                for (int vertex = 0; vertex < numVerticesPerChar; ++vertex)
                {
                    colorData.insert(colorData.end(), { color.r, color.g, color.b });
                }

                const GLuint startIndex = numCharsAdded * numVerticesPerChar;
                indexData.insert(indexData.end(),
                        { startIndex, startIndex + 1, startIndex + 2, startIndex + 2, startIndex + 3, startIndex });

                penX += charData->advance * glyphScale;

                ++numCharsAdded;
            }
        }

        if (isGlow)
        {
            numGlowIndices = static_cast<int>(indexData.size());
        }
    }

    numIndices = static_cast<int>(indexData.size());

    // The amount of text may have changed, so we recreate each buffer at the new size
    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, positionVbo);
    glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(GLfloat), vertexData.data(), GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, texCoordVbo);
    glBufferData(GL_ARRAY_BUFFER, texCoordData.size() * sizeof(GLfloat), texCoordData.data(), GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ARRAY_BUFFER, colorVbo);
    glBufferData(GL_ARRAY_BUFFER, colorData.size() * sizeof(GLfloat), colorData.data(), GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexData.size() * sizeof(GLuint), indexData.data(), GL_DYNAMIC_DRAW);
}

void TextRenderable::drawGlow() const
{
    if (numGlowIndices == 0)
    {
        return;
    }

    bindTexture();
    glDrawElements(GL_TRIANGLES, numGlowIndices, GL_UNSIGNED_INT, nullptr);
}

void TextRenderable::draw() const
{
    const int numTextIndices = numIndices - numGlowIndices;
    if (numTextIndices == 0)
    {
        // Nothing to draw (and we may not have a font yet)
        return;
    }

    // Skip over the glow layer, which uses a different shader
    bindTexture();
    glDrawElements(GL_TRIANGLES,
            numTextIndices,
            GL_UNSIGNED_INT,
            reinterpret_cast<const void*>(numGlowIndices * sizeof(GLuint)));
}

std::vector<TextRenderable::Layer> TextRenderable::getLayers() const
{
    std::vector<Layer> layers;
    if (props.hasGlow)
    {
        layers.push_back(Layer::Glow);
    }
    else if (props.hasShadow)
    {
        // The glow replaces the shadow
        layers.push_back(Layer::Shadow);
    }
    layers.push_back(Layer::Main);
    return layers;
}

Color TextRenderable::getTextColor(const TextSpan& span, Layer layer) const
{
    if (layer == Layer::Shadow)
    {
        return Color::makeRgb(0, 0, 0);
    }

    if (layer == Layer::Glow)
    {
        // It's fine to hardcode this for now since glowing text is only used by buttons.
        return buttonGlowColor;
    }

    if (props.hasGlow)
    {
        // This is not the glow layer, but the label changes color too when the text is glowing.
        // It's fine to hardcode this for now since glowing text is only used by buttons.
        return buttonLabelColorGlowing;
    }

    return span.color;
}

void TextRenderable::bindTexture() const
{
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, props.font->getTexture()->getId());
    glBindVertexArray(vao);
}

}  // namespace Rival
