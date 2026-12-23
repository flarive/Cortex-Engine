#pragma once

#include "renderer.h"

#include "../shaders/vulkan_shader.h"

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

		void renderUIText(const FontData& fontData, const std::shared_ptr<FontGPUResource>& gpuResource, const std::string& text, float x, float y, float scale, const Color& color, int viewportWidth, int viewportHeight) override;
		

		void uploadMeshTextures(Mesh& mesh) override;
		void uploadPrimitiveTextures(Primitive& primitive) override;
		void uploadEditorTexture(Texture& texture) override;

		std::shared_ptr<SkyboxGPUResource> uploadSkybox(const CubemapTexturePayload& payload) override;
		
		std::shared_ptr<FontGPUResource> uploadUIText(const FontData& fontData) override;
		std::shared_ptr<RectGPUResource> uploadUIRectangle(const RectData& rectData) override;
		std::shared_ptr<SpriteGPUResource> uploadUISprite() override;


		void initColorFramebuffer(int width, int height) override;


		void computeDepthMapFramebuffer(GLsizei width, GLsizei height, bool enableShadows, GLsizei shadowMapsTextureSize, std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update) override;
		void computeColorFramebuffer(const SceneSettings& settings) override;
		void computeHDRColorFramebuffer(int width, int height, const SceneSettings& settings);


		void clean() override;

	protected:

		void enableDepthTest(bool enable) override;
		void enableStencilTest(bool enable) override;
		void enableFaceCulling(bool enable) override;
		void enableWireframeMode(bool enable) override;
		
		void updateEditorPropertySettings(int width, int height) override;

		void initDepthMapFramebuffer(GLsizei shadowSize) override;
		
		void loadShaders() override;

		bool bindShaderTextures(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, const std::string& meshName, int baseUnit = Material::MATERIAL_BASE_UNIT, bool resetHasTextures = true) override;
		void unbindShaderTextures(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit = Material::MATERIAL_BASE_UNIT) const override;

		std::shared_ptr<TextureGPUResource> uploadTexture(const TextureData& textureData) override;
		std::shared_ptr<TextureGPUResource> uploadHDRTexture(const HDRTextureData& textureData) override;

		std::shared_ptr<TextureGPUResource> createMTexture() override;
		std::shared_ptr<TextureGPUResource> createLUTTexture() override;


	private:
		
		void initColorFramebufferMSAA(int width, int height, const ubyte samples = 4) override;
		void initHDRColorFramebufferMSAA(int width, int height, const ubyte samples = 4) override;

		void initDummyCubeMap() override;
		void initSpotLightDepthMapFramebuffer(GLsizei shadowSize) override;
		void initPointLightDepthMapFramebuffer(GLsizei shadowSize) override;

		void computeSpotLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<Light> light) override;
		void computePointLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<engine::Light> light) override;

		void renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix) override;
	};
}