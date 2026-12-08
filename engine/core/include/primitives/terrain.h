#pragma once

#include <vector>
#include <map>
#include <unordered_map>
#include <variant>

#include "../common_defines.h"
#include "../vertex.h"
#include "../shaders/shader.h"
#include "../primitives/primitive.h"
#include "../uvmapping.h"
#include "../materials/material.h"
#include "../misc/noncopyable.h"
#include "../misc/ordered_map.h"


#include "../transform.h"

#include "../../include/debug/opengl_debug.h"
#include "../../include/debug/debug_draw_line.h"

namespace engine
{
    constexpr int TERRAIN_TESSELLATION_PATCH_COUNT = 4;

    // CPU geometry(API - independent geometry)
    struct TerrainRenderData final
    {
        std::vector<engine::Vertex> vertices{};
    };
    
    class Terrain final : public Primitive
	{
	public:
		Terrain(float heightFactor = 1.0f, unsigned int resolution = 20, const glm::vec3& _position = glm::vec3(0.0f));
		~Terrain() override;

        void setup() override;
        void setup(const std::shared_ptr<Material>& material) override;
        void setup(const std::shared_ptr<Material>& material, const UvMapping& uv) override;

        ordered_map<std::string, EditorProperty> getPublicProperties() override {
            return {
                {"resolution", EditorProperty { "Resolution", getResolution(), editable, 1.0f, 25.0f, 1.0f, "%.0f" }},
                {"heightfactor", EditorProperty { "Height", getHeightFactor(), editable, 0.0f, 100.0f, 0.1f, "%.1f" }},
                {"offset", EditorProperty { "Offset", getHeightOffset(), editable, 0.0f, 100.0f, 1.0f, "%.0f" }},
                {"uvscale", EditorProperty { "UV scale", getUvScale(), editable, 0.0f, 10.0f, 0.01f, "%.3f"}},
                {"canCastShadows", EditorProperty { "Cast shadows", canCastShadows(), editable, 0.0f, 10.0f, 0.01f, "%.3f" }},
                {"canReceiveShadows", EditorProperty { "Receive shadows", canReceiveShadows(), editable, 0.0f, 10.0f, 0.01f, "%.3f" }}
            };
        }

        std::unordered_map<std::string, std::function<void(EditorPropertyValue)>> getPropertySetters() override {
            return {
                { "resolution", [this](EditorPropertyValue value) { getResolution() = *(std::get_if<unsigned int>(&value)); } },
                { "heightfactor", [this](EditorPropertyValue value) { getHeightFactor() = *(std::get_if<float>(&value)); } },
                { "offset", [this](EditorPropertyValue value) { getHeightOffset() = *(std::get_if<glm::vec2>(&value)); } },
                { "uvscale", [this](EditorPropertyValue value) { getUvScale() = *(std::get_if<float>(&value)); } },
                { "canCastShadows", [this](EditorPropertyValue value) { canCastShadows() = *(std::get_if<bool>(&value)); } },
                { "canReceiveShadows", [this](EditorPropertyValue value) { canReceiveShadows() = *(std::get_if<bool>(&value)); } }
            };
        }

        void init();

        
        std::vector<engine::Vertex> generateVertices() override;

        PrimitiveType getTypeID() const override
        {
            return PrimitiveType::terrain;
        }

        unsigned int& getResolution() { return m_resolution; }
        void setResolution(unsigned int resolution) { m_resolution = resolution; }

        float& getHeightFactor() { return m_heightFactor; }
        void setHeightFactor(float factor) { m_heightFactor = factor; }

        glm::vec2& getHeightOffset() { return m_heightOffset; }
        void setHeightOffset(glm::vec2 offset) { m_heightOffset = offset; }

        int& getTextureWidth() { return m_textureWidth; }
        int& getTextureHeight() { return m_textureHeight; }


        unsigned int getVerticeCount() const { return m_verticeCount; }

        void reSetup() { init(); };

        void clean() override;


        const TerrainRenderData& getRenderData() const { return m_renderData; }

    private:

        unsigned int m_resolution{};

        //std::vector<engine::Vertex> m_vertices{};

        // CPU resources
        TerrainRenderData m_renderData;

        // NO GPU resources here

       
        int m_textureWidth{};
        int m_textureHeight{};

        unsigned int m_verticeCount{};

		float m_heightFactor{ 1.0f };
        glm::vec2 m_heightOffset{};

        void geometrySetup();
	};
}