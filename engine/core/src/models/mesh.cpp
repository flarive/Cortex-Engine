#include "../../include/models/mesh.h"

#include "../../include/backends/opengl/opengl_helper.h"
#include "../../include/debug/opengl_debug.h"

#include "../../include/managers/log_manager.h"
#include "../../include/singleton.h"

#include <memory>

engine::Mesh::Mesh(const std::string& _name, std::vector<Vertex> _vertices, std::vector<unsigned int> _indices, std::shared_ptr<Material> _material)
    : m_name(_name), m_vertices(std::move(_vertices)), m_indices(std::move(_indices)), m_material(std::move((_material)))
{
    logger.trace("Mesh constructor called");

    setupMesh();
}

void engine::Mesh::setupMesh()
{
    m_indexCount = static_cast<unsigned int>(m_indices.size());
}

void engine::Mesh::handleOpacity(std::unique_ptr<Shader>& shader)
{
    bool transparent = m_material->isTransparent();
    bool cutout = m_material->isAlphaCutout();

    if (cutout)
    {
        OpenGLHelper::setOpaque(); // openGL specific !!!!!!!!!!
    }
    else if (transparent)
    {
        OpenGLHelper::setTransparent();
    }
    else
    {
        OpenGLHelper::setOpaque(); // openGL specific !!!!!!!!!!
    }

    if (shader->getShaderType() == ShaderType::DepthBufferDirectionalLights || shader->getShaderType() == ShaderType::DepthBufferPointLights)
    {
        // DO NOT apply transparency logic here
        OpenGLHelper::setOpaque(); // openGL specific !!!!!!!!!!
    }
}

void engine::Mesh::drawDebugNormals(const glm::mat4& projection, const glm::mat4& view, const glm::mat4& transformMatrix)
{
    m_debugDrawLine.init();

    glm::mat4 finalTransform = transformMatrix;

    if (!m_isSkinned)
        finalTransform *= m_nodeTransform;

    glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(finalTransform)));

    // vertex normal
    for (const Vertex& vertex : m_vertices)
    {
        glm::vec3 start = glm::vec3(finalTransform * glm::vec4(vertex.position, 1.0f));
        glm::vec3 normal = glm::normalize(normalMatrix * vertex.normal);
        glm::vec3 end = start + normal * DEBUG_DRAW_NORMAL_LENGTH; // Scale for visibility
        m_debugDrawLine.addLine(start, end, DEBUG_DRAW_NORMAL_COLOR, DEBUG_DRAW_NORMAL_DRAW_ARROW, DEBUG_DRAW_NORMAL_ARROW_SIZE);
    }

    m_debugDrawLine.render(view, projection);
    m_debugDrawLine.clear();
}

void engine::Mesh::clean()
{
    // mesh Data
    m_vertices.clear();
    m_indices.clear();

    if (m_debugDrawLine.isInitialized())
        m_debugDrawLine.clean();
}

engine::Mesh::~Mesh()
{
    logger.trace("Mesh destructor called");
}