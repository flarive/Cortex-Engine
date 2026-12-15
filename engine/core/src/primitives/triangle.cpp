#include "../../include/primitives/triangle.h"

#include "../../include/managers/log_manager.h"
#include "../../include/singleton.h"
#include "../../include/uvmapping.h"

#include "../../include/backends/vulkan/vulkan_helper.h"
#include "../../include/app/vulkan_globals.h"

engine::Triangle::Triangle(const glm::vec3& position)
    : Primitive(position)
{
    logger.trace("Triangle constructor called");
}

engine::Triangle::Triangle(float width, float height, const glm::vec3& position)
    : Primitive(position), m_width(width ), m_height(height)
{
    logger.trace("Triangle constructor called");
}

void engine::Triangle::setup()
{
    geometrySetup();
}

void engine::Triangle::setup(const std::shared_ptr<Material>& material)
{
    Primitive::setMaterial(material);

    const UvMapping uv{};
    setup(material, uv);
}

void engine::Triangle::setup(const std::shared_ptr<Material>& material,
    const UvMapping& uv)
{
    Primitive::setMaterial(material);
    m_uvScale = uv.getUvScale();

    geometrySetup();

    if (material && material->hasTextureMap())
        material->loadTexturesAsync(TextureFlag_InvertY | TextureFlag_GenerateMipmaps | TextureFlag_RepeatTexture);
}

void engine::Triangle::geometrySetup()
{
    // === Step 1: Generate vertex data ===
    m_renderData.vertices.clear();
    m_renderData.indices.clear();

    m_renderData.vertices = generateVertices();
}

std::vector<engine::Vertex> engine::Triangle::generateVertices()
{
    return Primitive::generateTriangleVertices(1.0f, 1.0f, m_uvScale);
}

void engine::Triangle::clean()
{
}

engine::Triangle::~Triangle()
{
    logger.trace("Triangle destructor called");
}
