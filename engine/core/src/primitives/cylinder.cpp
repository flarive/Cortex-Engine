#include "../../include/primitives/cylinder.h"

#include "../../include/vertex.h"
#include "../../include/tools/helpers.h"
#include "../../include/managers/log_manager.h"

engine::Cylinder::Cylinder(float _radius, float _height, const glm::vec3& _position) : Primitive(_position), m_radius(_radius), m_height(_height)
{
    logger.trace("Cylinder constructor called");
}

void engine::Cylinder::setup()
{
    geometrySetup(); // Geometry setup
}

void engine::Cylinder::setup(const std::shared_ptr<Material>& material)
{
    Primitive::setMaterial(material);

    const UvMapping uv{};
    setup(material, uv);
}

void engine::Cylinder::setup(const std::shared_ptr<Material>& material, const UvMapping& uv)
{
    Primitive::setMaterial(material);
    m_uvScale = uv.getUvScale();

    geometrySetup();

    if (material && material->hasTextureMap())
        material->loadTexturesAsync(TextureFlag_InvertY | TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
}

void engine::Cylinder::geometrySetup()
{
    // === Step 1: Generate vertex data ===
    m_renderData.vertices.clear();
    m_renderData.indices.clear();

    m_renderData.vertices = generateVertices();

    // === Step 2: Generate index data ===
    const unsigned int sectorCount = 36;

    // Side indices (CCW)
    for (unsigned int i = 0; i < sectorCount; ++i)
    {
        unsigned int k1 = i * 2;
        unsigned int k2 = k1 + 1;
        unsigned int k3 = ((i + 1) % sectorCount) * 2;
        unsigned int k4 = k3 + 1;

        m_renderData.indices.push_back(k1);
        m_renderData.indices.push_back(k2);
        m_renderData.indices.push_back(k3);

        m_renderData.indices.push_back(k3);
        m_renderData.indices.push_back(k2);
        m_renderData.indices.push_back(k4);
    }

    // Top cap indices
    unsigned int topCenterIndex = static_cast<unsigned int>(m_renderData.vertices.size() - (sectorCount + 1) - (sectorCount + 2));

    for (unsigned int i = 0; i < sectorCount; ++i)
    {
        m_renderData.indices.push_back(topCenterIndex);
        m_renderData.indices.push_back(topCenterIndex + i + 2);
        m_renderData.indices.push_back(topCenterIndex + i + 1);
    }

    // Bottom cap indices
    unsigned int bottomCenterIndex =
        static_cast<unsigned int>(m_renderData.vertices.size() - (sectorCount + 1));

    for (unsigned int i = 0; i < sectorCount; ++i)
    {
        m_renderData.indices.push_back(bottomCenterIndex);
        m_renderData.indices.push_back(bottomCenterIndex + i + 1);
        m_renderData.indices.push_back(bottomCenterIndex + i + 2);
    }

    m_indexCount = static_cast<unsigned int>(m_renderData.indices.size());
}

std::vector<engine::Vertex> engine::Cylinder::generateVertices()
{
    return generateCylinderVertices(36, m_height, m_radius, m_uvScale);
}

void engine::Cylinder::clean()
{

}

engine::Cylinder::~Cylinder()
{
    logger.trace("Cylinder destructor called");
}