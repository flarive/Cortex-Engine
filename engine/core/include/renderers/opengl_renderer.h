#pragma once

#include "renderer.h"

#include "../backends/opengl/opengl_helper.h"

#include "../shaders/opengl_shader.h"

#include "../backends/opengl/opengl_mesh_gpu_resource.h"
#include "../backends/opengl/opengl_particle_gpu_resource.h"
#include "../backends/opengl/opengl_terrain_gpu_resource.h"
#include "../backends/opengl/opengl_texture_gpu_resource.h"
#include "../backends/opengl/opengl_skybox_gpu_resource.h"
#include "../backends/opengl/opengl_font_gpu_resource.h"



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
		
		void renderUIText(const FontData& fontData, const std::shared_ptr<FontGPUResource>& gpuResource, const std::string& text, float x, float y, float scale, const Color& color, int viewportWidth, int viewportHeight) override;
		void renderUIRectangle(const std::shared_ptr<RectGPUResource>& resource, const glm::vec2& position, const glm::vec2& size, float rotation,	const Color& fillColor,	const Color& borderColor, float borderThickness, float borderRadius, const glm::vec2& viewportSize) override;
		void renderUISprite(const SpriteData& spriteData) override;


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

		// renderbuffer object to render the main framebuffer
		GLuint m_rbo{};

		// main framebuffer
		GLuint m_colorFramebuffer{};

		// depth map framebuffer for shadow maps
		GLuint m_depthMapFramebuffer{};

		// texture ID that holds main framebuffer rendering
		GLuint m_textureColorBuffer{};

		// texture ID that holds depth map framebuffer
		GLuint m_textureDepthMapBuffer{};

		GLuint m_dummyCubeMapTexture = 0;

		GLint m_prevPolyModes[2]{};

		// HDR
		GLuint m_resolveFBO{};




		// bloom
		GLuint m_bloomBrightTexture = 0;

		GLuint m_pingPongFBO[2]{};
		GLuint m_pingPongColorBuffer[2]{};

		GLuint m_bloomFBO = 0;
		GLuint m_finalBloomTexture = 0;


		GLuint m_irradianceMap{};
		GLuint m_prefilterMap{};
		GLuint m_brdfLUTTexture{};
		GLuint m_envCubemap{};

		// for area lights
		std::shared_ptr<OpenGLTextureGPUResource> m_LTC1Map{};
		std::shared_ptr<OpenGLTextureGPUResource> m_LTC2Map{};



		// base
		GLuint U_BG_ENV = 5;
		GLuint U_SHADOW_MAP = 1; // spot lights & dir lights
		GLuint U_SHADOW_MAP_CUBE = 2; // point lights
		GLuint U_LTC1 = 3; // area lights
		GLuint U_LTC2 = 4; // area lights


		// BlinnPhong
		// Renderer-reserved units (example, but validate against GL_MAX_TEXTURE_IMAGE_UNITS):



		// PBR
		// Renderer-reserved units (example, but validate against GL_MAX_TEXTURE_IMAGE_UNITS):

		GLuint U_IRR = 7;
		GLuint U_PREF = 8;
		GLuint U_BRDF = 9;




		std::shared_ptr<SpriteGPUResource> m_spriteGPUResource{};
		
		
		void enableDepthTest(bool enable) override;
		void enableStencilTest(bool enable) override;
		void enableFaceCulling(bool enable) override;
		void enableWireframeMode(bool enable) override;

		void updateEditorPropertySettings(int width, int height) override;


		void initDepthMapFramebuffer(GLsizei shadowSize) override;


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

		
		std::shared_ptr<TextureGPUResource> createMTexture() override;
		std::shared_ptr<TextureGPUResource> createLUTTexture() override;


		// renderCube() renders a 1x1 3D cube in NDC.
		// -------------------------------------------------
		unsigned int m_cubeVAO{};
		unsigned int m_cubeVBO{};
		void renderCube();


		// renderQuad() renders a 1x1 XY quad in NDC
		// -----------------------------------------
		unsigned int m_quadVAO{};
		unsigned int m_quadVBO{};
		void renderQuad();

		// renders (and builds at first invocation) a sphere
		// -------------------------------------------------
		unsigned int m_sphereVAO{};
		GLsizei m_indexCount{};
		void renderSphere();



	private:
		
		

		void initColorFramebufferMSAA(int width, int height, const ubyte samples = 4) override;
		void initHDRColorFramebufferMSAA(int width, int height, const ubyte samples = 4) override;

		void initDummyCubeMap() override;
		void initSpotLightDepthMapFramebuffer(GLsizei shadowSize) override;
		void initPointLightDepthMapFramebuffer(GLsizei shadowSize) override;

		void computeSpotLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<Light> light) override;
		void computePointLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<engine::Light> light) override;
		
		void renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix) override;
		void updateParticleSystemBuffers(ParticleSystem& particleSystem, const ParticleRenderData& renderData);
	};
}