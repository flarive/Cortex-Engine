#include "../../include/models/mesh.h"

#include "../../include/backends/opengl/render_state.h"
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
    // create buffers/arrays
    /*glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);
    glGenBuffers(1, &m_EBO);*/

    //// send to GPU
    //glBindVertexArray(m_VAO);
    //// load data into vertex buffers
    //glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    //// A great thing about structs is that their memory layout is sequential for all its items.
    //// The effect is that we can simply pass a pointer to the struct and it translates perfectly to a glm::vec3/2 array which
    //// again translates to 3/2 floats which translates to a byte array.
    //glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(Vertex), &m_vertices[0], GL_STATIC_DRAW);

    //glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_EBO);
    //glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_indices.size() * sizeof(unsigned int), &m_indices[0], GL_STATIC_DRAW);

    //// set the vertex attribute pointers
    //// 
    //// vertex Positions
    //glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    //glEnableVertexAttribArray(0);

    //// vertex normals
    //glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    //glEnableVertexAttribArray(1);
    //
    //// vertex texture coords
    //glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoords));
    //glEnableVertexAttribArray(2);
    //
    //// vertex tangent
    //glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, tangent));
    //glEnableVertexAttribArray(3);
    //
    //// vertex bitangent
    //glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, bitangent));
    //glEnableVertexAttribArray(4);
    //
    //// bones ids
    //glVertexAttribIPointer(5, 4, GL_INT, sizeof(Vertex), (void*)offsetof(Vertex, boneIDs));
    //glEnableVertexAttribArray(5);
    //
    //// bones weights
    //glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, weights));
    //glEnableVertexAttribArray(6);

    //glBindVertexArray(0);


    // During mesh setup
    m_indexCount = static_cast<unsigned int>(m_indices.size());
}

void engine::Mesh::handleOpacity(std::unique_ptr<Shader>& shader)
{
    bool transparent = m_material->isTransparent();
    bool cutout = m_material->isAlphaCutout();

    if (cutout)
    {
        RenderState::setOpaque();
    }
    else if (transparent)
    {
        RenderState::setTransparent();
    }
    else
    {
        RenderState::setOpaque();
    }

    if (shader->getShaderType() == ShaderType::DepthBufferDirectionalLights || shader->getShaderType() == ShaderType::DepthBufferPointLights)
    {
        // DO NOT apply transparency logic here
        RenderState::setOpaque();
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

    // triangle normal
    /*for (size_t i = 0; i + 2 < m_indices.size(); i += 3)
    {
        const Vertex& v0 = m_vertices[m_indices[i]];
        const Vertex& v1 = m_vertices[m_indices[i + 1]];
        const Vertex& v2 = m_vertices[m_indices[i + 2]];

        glm::vec3 center =
            (v0.position + v1.position + v2.position) / 3.0f;

        glm::vec3 faceNormal =
            glm::normalize(
                glm::cross(
                    v1.position - v0.position,
                    v2.position - v0.position));

        glm::vec3 start =
            glm::vec3(finalTransform * glm::vec4(center, 1.0f));

        glm::vec3 end =
            start +
            glm::normalize(normalMatrix * faceNormal) * 0.2f;

        m_debugDrawLine.addLine(
            start,
            end,
            glm::vec3(1, 0, 0),
            true,
            0.01f);
    }*/

    m_debugDrawLine.render(view, projection);
    m_debugDrawLine.clear();
}

void engine::Mesh::clean()
{
    // mesh Data
    m_vertices.clear();
    m_indices.clear();

    //glDeleteVertexArrays(1, &m_VAO);
    //glDeleteBuffers(1, &m_VBO);
    //glDeleteBuffers(1, &m_EBO);

    //m_VAO = 0;
    //m_VBO = 0;
    //m_EBO = 0;

    if (m_debugDrawLine.isInitialized())
        m_debugDrawLine.clean();
}

engine::Mesh::~Mesh()
{
    logger.trace("Mesh destructor called");
}