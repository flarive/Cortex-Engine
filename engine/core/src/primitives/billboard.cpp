#include "../../include/primitives/billboard.h"

#include "../../include/vertex.h"
#include "../../include/uvmapping.h"
#include "../../include/tools/helpers.h"
#include "../../include/managers/log_manager.h"

engine::Billboard::Billboard(const glm::vec3& _position) : Primitive(_position)
{
    logger.trace("Billboard constructor called");

    setCanCastShadows(false);
	setCanReceiveShadows(false);
}

void engine::Billboard::setup()
{
    geometrySetup(); // Geometry setup
}

void engine::Billboard::setup(const std::shared_ptr<Material>& material)
{
    Primitive::setMaterial(material);

    const UvMapping uv{};
    setup(material, uv);
}

void engine::Billboard::setup(const std::shared_ptr<Material>& material, const UvMapping& uv)
{
    Primitive::setMaterial(material);
    m_uvScale = uv.getUvScale();

    geometrySetup(); // Geometry setup

    if (material && material->hasTextureMap())
        material->loadTexturesAsync(TextureFlag_InvertY | TextureFlag_GenerateMipmaps);
}

void engine::Billboard::geometrySetup()
{
    if (!m_isEnabled)
		return;


    
    // === Step 1: Generate vertex data ===
    m_renderData.vertices.clear();
    m_renderData.indices.clear();

    m_renderData.vertices = generateVertices();
}

std::vector<engine::Vertex> engine::Billboard::generateVertices()
{
    return generateBillboardVertices(m_uvScale);
}

void engine::Billboard::clean()
{

}

engine::Billboard::~Billboard()
{
    logger.trace("Billboard destructor called");
}
