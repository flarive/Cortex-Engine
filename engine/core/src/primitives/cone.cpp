#include "../../include/primitives/cone.h"

#include "../../include/vertex.h"
#include "../../include/tools/helpers.h"
#include "../../include/managers/log_manager.h"

#include "../../include/shaders/shader_ubo.h"

engine::Cone::Cone(float _radius, float _height, const glm::vec3& _position) : Primitive(_position), m_radius(_radius), m_height(_height)
{
    logger.trace("Cone constructor called");
}

void engine::Cone::setup()
{
    geometrySetup(); // Geometry setup
}

void engine::Cone::setup(const std::shared_ptr<Material>& material)
{
    Primitive::setMaterial(material);

    const UvMapping uv{};
    setup(material, uv);
}

void engine::Cone::setup(const std::shared_ptr<Material>& material, const UvMapping& uv)
{
    Primitive::setMaterial(material);
    m_uvScale = uv.getUvScale();

    geometrySetup();

    if (material && material->hasTextureMap())
        material->loadTexturesAsync(TextureFlag_InvertY | TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
}

void engine::Cone::geometrySetup()
{
    // === Step 1: Generate vertex data ===
    m_renderData.vertices.clear();
    m_renderData.indices.clear();

    m_renderData.vertices = generateVertices();

    // === Step 2: Generate index data ===
    constexpr unsigned int sectorCount = 36;

    // Side indices
    for (unsigned int i = 0; i < sectorCount; ++i)
    {
        const unsigned int baseIndex = i + 1;
        const unsigned int nextIndex = (i + 1) % sectorCount + 1;

        m_renderData.indices.push_back(0);          // tip
        m_renderData.indices.push_back(nextIndex);  // next base
        m_renderData.indices.push_back(baseIndex);  // current base
    }

    // Base indices
    const unsigned int baseCenterIndex =
        static_cast<unsigned int>(m_renderData.vertices.size() - (sectorCount + 1));

    for (unsigned int i = 0; i < sectorCount; ++i)
    {
        m_renderData.indices.push_back(baseCenterIndex);         // center
        m_renderData.indices.push_back(baseCenterIndex + i + 1);
        m_renderData.indices.push_back(baseCenterIndex + i + 2);
    }

    m_indexCount = static_cast<unsigned int>(m_renderData.indices.size());
}

std::vector<engine::Vertex> engine::Cone::generateVertices()
{
    return generateConeVertices(36, m_height, m_radius, m_uvScale);
}

void engine::Cone::clean()
{

}

engine::Cone::~Cone()
{
    logger.trace("Cone destructor called");
}