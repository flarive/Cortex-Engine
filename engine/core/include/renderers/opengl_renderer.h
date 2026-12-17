#pragma once

#include "renderer.h"

#include "../backends/opengl/opengl_mesh_gpu_resource.h"
#include "../backends/opengl/opengl_particle_gpu_resource.h"
#include "../backends/opengl/opengl_terrain_gpu_resource.h"

#include "../backends/opengl/opengl_texture_gpu_resource.h"

#include "../backends/opengl/opengl_skybox_gpu_resource.h"

#include "../textures/cubemap_texture_payload.h"

namespace engine
{
	class OpenGLRenderer : public Renderer
	{
	public:
		OpenGLRenderer(GLFWwindow* window, RenderMethod method);
		virtual ~OpenGLRenderer();

		

		void uploadMesh(Mesh& mesh) override;
		void uploadPrimitive(Primitive& primitive) override;

		void renderModel(Model& model, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, SharedModel* sharedModel) override;
		void renderPrimitive(Primitive& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform) override;

		

		// 2 special cases to get rid of
		void uploadParticleSystem(ParticleSystem& primitive) override;
		void uploadTerrain(Terrain& primitive) override;

		void renderParticleSystem(ParticleSystem& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, const glm::mat4& projection, const glm::mat4& view) override;
		void renderTerrain(Terrain& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform) override;
		

		void uploadMeshTextures(Mesh& mesh) override;
		void uploadPrimitiveTextures(Primitive& primitive) override;
		

		void uploadEditorTexture(Texture& texture) override;
		std::shared_ptr<SkyboxGPUResource> uploadSkybox(const CubemapTexturePayload& payload) override;

		


	protected:
		void loadShaders() override;

		std::string_view getUniformSamplerName(TextureSlot slot) const;
		bool bindShaderTextures(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, const std::string& meshName, int baseUnit = Material::MATERIAL_BASE_UNIT, bool resetHasTextures = true) override;
		void unbindShaderTextures(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit = Material::MATERIAL_BASE_UNIT) const override;

		void setShaderCommonUniforms(std::unique_ptr<Shader>& shader, std::shared_ptr<Material>& material, ShaderType type);

		static void setupVertexLayout(bool withTangentsAndBitangents, bool withBonesAndWeights);

		static void setupParticleBasicLayout();
		static void setupParticleGeometryLayout();
		static void setupParticleInstancedLayout(GLuint instanceVBO); // TO REMOVE !!!!!!!!!!!!!!!!!!!!!!!!!!


		std::shared_ptr<TextureGPUResource> uploadTexture(const TextureData& textureData) override;
		std::shared_ptr<TextureGPUResource> uploadHDRTexture(const HDRTextureData& textureData) override;

		GLuint loadMTexture() override;
		GLuint loadLUTTexture() override;

	private:
		void renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix) override;
		void updateParticleSystemBuffers(ParticleSystem& particleSystem, const ParticleRenderData& renderData);
	};
}