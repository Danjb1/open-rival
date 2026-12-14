#include "gfx/opengl/Shaders.h"

#include <stdexcept>

#include "gfx/opengl/ShaderUtils.h"
#include "utils/LogUtils.h"

namespace Rival { namespace Shaders {

///////////////////////////////////////////////////////////////////////////
// Shader
///////////////////////////////////////////////////////////////////////////

bool Shader::validateVertexAttribute(GLint attributeLoc, const std::string& attributeName) const
{
    if (attributeLoc == -1)
    {
        LOG_ERROR("Could not locate vertex attribute {} for shader {}", attributeName, getName());
        return false;
    }
    return true;
}

bool Shader::validateUniform(GLint uniformLoc, const std::string& uniformName) const
{
    if (uniformLoc == -1)
    {
        LOG_ERROR("Could not locate uniform {} for shader {}", uniformName, getName());
        return false;
    }
    return true;
}

///////////////////////////////////////////////////////////////////////////
// IndexedTextureShader
///////////////////////////////////////////////////////////////////////////

IndexedTextureShader indexedTextureShader;

void IndexedTextureShader::init()
{
    GLuint programId = createShader("res\\shaders\\indexed_texture.vert", "res\\shaders\\indexed_texture.frag");

    indexedTextureShader.programId = programId;
    indexedTextureShader.vertexAttribLoc = glGetAttribLocation(programId, "in_vertex");
    indexedTextureShader.texCoordAttribLoc = glGetAttribLocation(programId, "in_tex_coords");
    indexedTextureShader.viewProjMatrixUniformLoc = glGetUniformLocation(programId, "view_proj_matrix");
    indexedTextureShader.texUnitUniformLoc = glGetUniformLocation(programId, "tex");
    indexedTextureShader.paletteTexUnitUniformLoc = glGetUniformLocation(programId, "palette");
    indexedTextureShader.paletteTxYUnitUniformLoc = glGetUniformLocation(programId, "palette_txy");
    indexedTextureShader.transparentIndex = glGetUniformLocation(programId, "transparent_index");

    if (!indexedTextureShader.isValid())
    {
        throw std::runtime_error("Failed to create IndexedTextureShader");
    }
}

bool IndexedTextureShader::isValid() const
{
    // Validate program ID
    if (programId == 0)
    {
        LOG_ERROR("Could not generate program ID\n");
        return false;
    }

    // Validate vertex attributes / uniforms
    return validateVertexAttribute(vertexAttribLoc, "in_vertex")              //
            && validateVertexAttribute(texCoordAttribLoc, "in_tex_coords")    //
            && validateUniform(viewProjMatrixUniformLoc, "view_proj_matrix")  //
            && validateUniform(texUnitUniformLoc, "tex")                      //
            && validateUniform(paletteTexUnitUniformLoc, "palette")           //
            && validateUniform(paletteTexUnitUniformLoc, "palette_txy")       //
            && validateUniform(transparentIndex, "transparent_index");
}

///////////////////////////////////////////////////////////////////////////
// WorldShader
///////////////////////////////////////////////////////////////////////////

WorldShader worldShader;

void WorldShader::init()
{
    GLuint programId = createShader("res\\shaders\\world.vert", "res\\shaders\\world.frag");

    worldShader.programId = programId;
    worldShader.vertexAttribLoc = glGetAttribLocation(programId, "in_vertex");
    worldShader.texCoordAttribLoc = glGetAttribLocation(programId, "in_tex_coords");
    worldShader.viewProjMatrixUniformLoc = glGetUniformLocation(programId, "view_proj_matrix");
    worldShader.texUnitUniformLoc = glGetUniformLocation(programId, "tex");
    worldShader.paletteTexUnitUniformLoc = glGetUniformLocation(programId, "palette");
    worldShader.paletteTxYUnitUniformLoc = glGetUniformLocation(programId, "palette_txy");
    worldShader.transparentIndex = glGetUniformLocation(programId, "transparent_index");
    worldShader.waterShift1 = glGetUniformLocation(programId, "water_shift_1");
    worldShader.waterShift2 = glGetUniformLocation(programId, "water_shift_2");
    worldShader.teamColorMaskUnitUniformLoc = glGetUniformLocation(programId, "team_color_mask");
    worldShader.teamColorIndexUniformLoc = glGetUniformLocation(programId, "team_color_index");

    if (!worldShader.isValid())
    {
        throw std::runtime_error("Failed to create WorldShader");
    }
}

bool WorldShader::isValid() const
{
    // Validate program ID
    if (programId == 0)
    {
        LOG_ERROR("Could not generate program ID\n");
        return false;
    }

    // Validate vertex attributes / uniforms
    return validateVertexAttribute(vertexAttribLoc, "in_vertex")                //
            && validateVertexAttribute(texCoordAttribLoc, "in_tex_coords")      //
            && validateUniform(viewProjMatrixUniformLoc, "view_proj_matrix")    //
            && validateUniform(texUnitUniformLoc, "tex")                        //
            && validateUniform(paletteTexUnitUniformLoc, "palette")             //
            && validateUniform(paletteTexUnitUniformLoc, "palette_txy")         //
            && validateUniform(transparentIndex, "transparent_index")           //
            && validateUniform(waterShift1, "water_shift_1")                    //
            && validateUniform(waterShift2, "water_shift_2")                    //
            && validateUniform(teamColorMaskUnitUniformLoc, "team_color_mask")  //
            && validateUniform(teamColorIndexUniformLoc, "team_color_index");
}

///////////////////////////////////////////////////////////////////////////
// FontShader
///////////////////////////////////////////////////////////////////////////

FontShader fontShader;

void FontShader::init()
{
    GLuint programId = createShader("res\\shaders\\font.vert", "res\\shaders\\font.frag");

    fontShader.programId = programId;
    fontShader.vertexAttribLoc = glGetAttribLocation(programId, "in_vertex");
    fontShader.texCoordAttribLoc = glGetAttribLocation(programId, "in_tex_coords");
    fontShader.colorAttribLoc = glGetAttribLocation(programId, "in_color");
    fontShader.viewProjMatrixUniformLoc = glGetUniformLocation(programId, "view_proj_matrix");
    fontShader.texUnitUniformLoc = glGetUniformLocation(programId, "tex");

    if (!fontShader.isValid())
    {
        throw std::runtime_error("Failed to create FontShader");
    }
}

bool FontShader::isValid() const
{
    // Validate program ID
    if (programId == 0)
    {
        LOG_ERROR("Could not generate program ID\n");
        return false;
    }

    // Validate vertex attributes / uniforms
    return validateVertexAttribute(vertexAttribLoc, "in_vertex")              //
            && validateVertexAttribute(texCoordAttribLoc, "in_tex_coords")    //
            && validateVertexAttribute(colorAttribLoc, "in_color")            //
            && validateUniform(viewProjMatrixUniformLoc, "view_proj_matrix")  //
            && validateUniform(texUnitUniformLoc, "tex");
}

///////////////////////////////////////////////////////////////////////////
// GlowShader
///////////////////////////////////////////////////////////////////////////

GlowShader glowShader;

void GlowShader::init()
{
    GLuint programId = createShader("res\\shaders\\font.vert", "res\\shaders\\glow.frag");

    glowShader.programId = programId;
    glowShader.vertexAttribLoc = glGetAttribLocation(programId, "in_vertex");
    glowShader.texCoordAttribLoc = glGetAttribLocation(programId, "in_tex_coords");
    glowShader.colorAttribLoc = glGetAttribLocation(programId, "in_color");
    glowShader.viewProjMatrixUniformLoc = glGetUniformLocation(programId, "view_proj_matrix");
    glowShader.texUnitUniformLoc = glGetUniformLocation(programId, "tex");
    glowShader.glowRadiusUniformLoc = glGetUniformLocation(programId, "glow_radius");

    if (!glowShader.isValid())
    {
        throw std::runtime_error("Failed to create GlowShader");
    }
}

bool GlowShader::isValid() const
{
    // Validate program ID
    if (programId == 0)
    {
        LOG_ERROR("Could not generate program ID\n");
        return false;
    }

    // Validate vertex attributes / uniforms
    return validateVertexAttribute(vertexAttribLoc, "in_vertex")              //
            && validateVertexAttribute(texCoordAttribLoc, "in_tex_coords")    //
            && validateVertexAttribute(colorAttribLoc, "in_color")            //
            && validateUniform(viewProjMatrixUniformLoc, "view_proj_matrix")  //
            && validateUniform(texUnitUniformLoc, "tex")                      //
            && validateUniform(glowRadiusUniformLoc, "glow_radius");
}

///////////////////////////////////////////////////////////////////////////
// TextureShader
///////////////////////////////////////////////////////////////////////////

TextureShader textureShader;

void TextureShader::init()
{
    GLuint programId = createShader("res\\shaders\\texture.vert", "res\\shaders\\texture.frag");

    textureShader.programId = programId;
    textureShader.vertexAttribLoc = glGetAttribLocation(programId, "in_vertex");
    textureShader.texCoordAttribLoc = glGetAttribLocation(programId, "in_tex_coords");
    textureShader.viewProjMatrixUniformLoc = glGetUniformLocation(programId, "view_proj_matrix");
    textureShader.texUnitUniformLoc = glGetUniformLocation(programId, "tex");

    if (!textureShader.isValid())
    {
        throw std::runtime_error("Failed to create TextureShader");
    }
}

bool TextureShader::isValid() const
{
    // Validate program ID
    if (programId == 0)
    {
        LOG_ERROR("Could not generate program ID\n");
        return false;
    }

    // Validate vertex attributes / uniforms
    return validateVertexAttribute(vertexAttribLoc, "in_vertex")              //
            && validateVertexAttribute(texCoordAttribLoc, "in_tex_coords")    //
            && validateUniform(viewProjMatrixUniformLoc, "view_proj_matrix")  //
            && validateUniform(texUnitUniformLoc, "tex");
}

///////////////////////////////////////////////////////////////////////////
// BoxShader
///////////////////////////////////////////////////////////////////////////

BoxShader boxShader;

void BoxShader::init()
{
    GLuint programId = createShader("res\\shaders\\box.vert", "res\\shaders\\box.frag");

    boxShader.programId = programId;
    boxShader.vertexAttribLoc = glGetAttribLocation(programId, "in_vertex");
    boxShader.colorAttribLoc = glGetAttribLocation(programId, "in_color");
    boxShader.viewProjMatrixUniformLoc = glGetUniformLocation(programId, "view_proj_matrix");

    if (!boxShader.isValid())
    {
        throw std::runtime_error("Failed to create BoxShader");
    }
}

bool BoxShader::isValid() const
{
    // Validate program ID
    if (programId == 0)
    {
        LOG_ERROR("Could not generate program ID\n");
        return false;
    }

    // Validate vertex attributes / uniforms
    return validateVertexAttribute(vertexAttribLoc, "in_vertex")    //
            && validateVertexAttribute(colorAttribLoc, "in_color")  //
            && validateUniform(viewProjMatrixUniformLoc, "view_proj_matrix");
}

///////////////////////////////////////////////////////////////////////////
// Generic methods
///////////////////////////////////////////////////////////////////////////

void initializeShaders()
{
    IndexedTextureShader::init();
    WorldShader::init();
    FontShader::init();
    GlowShader::init();
    TextureShader::init();
    BoxShader::init();
}

GLuint createShader(const char* vertShader, const char* fragShader)
{
    GLuint programId = glCreateProgram();

    // Create vertex shader
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);

    // Read / set vertex source
    std::string vertexShaderSource = ShaderUtils::readShaderSource(vertShader);
    const char* vertexShaderSource2 = vertexShaderSource.c_str();
    glShaderSource(vertexShader, 1, &vertexShaderSource2, nullptr);

    // Compile vertex source
    glCompileShader(vertexShader);

    // Check vertex shader for errors
    GLint vShaderCompiled = GL_FALSE;
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &vShaderCompiled);
    if (vShaderCompiled != GL_TRUE)
    {
        LOG_ERROR("Unable to compile vertex shader {}!\n", vertexShader);
        ShaderUtils::printShaderLog(vertexShader);
        return 0;
    }

    // Attach vertex shader to program
    glAttachShader(programId, vertexShader);

    // Create fragment shader
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

    // Read / set fragment source
    std::string fragmentShaderSource = ShaderUtils::readShaderSource(fragShader);
    const char* fragmentShaderSource2 = fragmentShaderSource.c_str();
    glShaderSource(fragmentShader, 1, &fragmentShaderSource2, nullptr);

    // Compile fragment source
    glCompileShader(fragmentShader);

    // Check fragment shader for errors
    GLint fShaderCompiled = GL_FALSE;
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &fShaderCompiled);
    if (fShaderCompiled != GL_TRUE)
    {
        LOG_ERROR("Unable to compile vertex shader {}!\n", fragmentShader);
        ShaderUtils::printShaderLog(fragmentShader);
        return 0;
    }

    // Attach fragment shader to program
    glAttachShader(programId, fragmentShader);

    // Link program
    glLinkProgram(programId);

    // Check for errors
    GLint programSuccess = GL_TRUE;
    glGetProgramiv(programId, GL_LINK_STATUS, &programSuccess);
    if (programSuccess != GL_TRUE)
    {
        LOG_ERROR("Error linking program {}!\n", programId);
        ShaderUtils::printProgramLog(programId);
        return 0;
    }

    // Individual shader objects are no longer needed
    glDetachShader(programId, vertexShader);
    glDetachShader(programId, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return programId;
}

}}  // namespace Rival::Shaders
