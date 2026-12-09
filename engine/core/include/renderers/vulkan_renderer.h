#pragma once

#include "renderer.h"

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


		TextureUploadResult uploadTexture(unsigned char* data, int width, int height, int nrComponents, TextureFlags flags) override;

	protected:
		void loadShaders() override;

		bool bind(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit = Material::MATERIAL_BASE_UNIT, bool resetHasTextures = true) const override;
		void unbind(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit = Material::MATERIAL_BASE_UNIT) const override;

		GLuint loadMTexture() override;
		GLuint loadLUTTexture() override;


	private:
		void renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix) override;

		
	};
}