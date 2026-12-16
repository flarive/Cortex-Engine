#include "../../include/misc/skybox.h"

#include "../../include/managers/texture_manager.h"
#include "../../include/primitives/primitive.h"

#include "../../include/shaders/shader.h"

#include "../../include/debug/opengl_debug.h"

void engine::Skybox::setup(const std::vector<std::string>& faces)
{
    m_cpuResource = TextureManager::loadCubemap(faces);
}

// optional: de-allocate all resources once they've outlived their purpose
void engine::Skybox::clean()
{
    // release CPU data
    m_cpuResource.faces.clear();
    m_cpuResource.faces.shrink_to_fit();
}