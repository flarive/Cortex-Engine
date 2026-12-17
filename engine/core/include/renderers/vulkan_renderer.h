#pragma once

#include "renderer.h"


#include "../backends/vulkan/vulkan_texture_gpu_resource.h"

namespace engine
{
	class VulkanRenderer : public Renderer
	{
	public:
		VulkanRenderer(GLFWwindow* window, RenderMethod method);
		virtual ~VulkanRenderer();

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

		bool bindShaderTextures(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, const std::string& meshName, int baseUnit = Material::MATERIAL_BASE_UNIT, bool resetHasTextures = true) override;
		void unbindShaderTextures(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit = Material::MATERIAL_BASE_UNIT) const override;

		std::shared_ptr<TextureGPUResource> uploadTexture(const TextureData& textureData) override;
		std::shared_ptr<TextureGPUResource> uploadHDRTexture(const HDRTextureData& textureData) override;

		GLuint loadMTexture() override;
		GLuint loadLUTTexture() override;


	private:
		void renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix) override;
	};
}