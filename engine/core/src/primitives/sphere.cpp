#include "../../include/primitives/sphere.h"

#include "../../include/vertex.h"
#include "../../include/tools/helpers.h"
#include "../../include/managers/log_manager.h"

engine::Sphere::Sphere(bool _flipNormals, const glm::vec3& _position) : m_flipNormals(_flipNormals), Primitive(_position)
{
    logger.trace("Sphere constructor called");
}

void engine::Sphere::setup()
{
    geometrySetup(); // Geometry setup
}

void engine::Sphere::setup(const std::shared_ptr<Material>& material)
{
    Primitive::setMaterial(material);

    const UvMapping uv{};
    setup(material, uv);
}

void engine::Sphere::setup(const std::shared_ptr<Material>& material, const UvMapping& uv)
{
    Primitive::setMaterial(material);

    m_uvScale = uv.getUvScale();

    geometrySetup();

    if (material && material->hasTextureMap())
        material->loadTexturesAsync(TextureFlag_InvertY | TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
}

void engine::Sphere::geometrySetup()
{
    // === Step 1: Generate vertex data ===
    m_renderData.vertices.clear();
    m_renderData.indices.clear();

    m_renderData.vertices = generateVertices();

    // === Step 2: Generate index data ===
    constexpr unsigned int X_SEGMENTS = 64;
    constexpr unsigned int Y_SEGMENTS = 64;

    m_renderData.indices.reserve(Y_SEGMENTS * (X_SEGMENTS + 1) * 2);

    bool oddRow = false;

    for (unsigned int y = 0; y < Y_SEGMENTS; ++y)
    {
        if (!oddRow)
        {
            for (unsigned int x = 0; x <= X_SEGMENTS; ++x)
            {
                m_renderData.indices.push_back(y * (X_SEGMENTS + 1) + x);
                m_renderData.indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
            }
        }
        else
        {
            for (int x = static_cast<int>(X_SEGMENTS); x >= 0; --x)
            {
                m_renderData.indices.push_back((y + 1) * (X_SEGMENTS + 1) + x);
                m_renderData.indices.push_back(y * (X_SEGMENTS + 1) + x);
            }
        }

        oddRow = !oddRow;
    }

    m_indexCount = static_cast<unsigned int>(m_renderData.indices.size());
}

std::vector<engine::Vertex> engine::Sphere::generateVertices()
{
    return generateSphereVertices(m_radius, m_uvScale);
}

void engine::Sphere::clean()
{
    /*if(m_EBO) { glDeleteBuffers(1, &m_EBO); m_EBO = 0; }
    if (m_VBO) { glDeleteBuffers(1, &m_VBO); m_VBO = 0; }
    if (m_VAO) { glDeleteVertexArrays(1, &m_VAO); m_VAO = 0; }*/
}

engine::Sphere::~Sphere()
{
    logger.trace("Sphere destructor called");
}