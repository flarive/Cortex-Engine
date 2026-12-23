#pragma once

#include "../app/scene_settings.h"

#include "../singleton.h"

#include "../shaders/shader.h"
#include "../lights/light.h"
#include "../lights/point_light.h"
#include "../lights/spot_light.h"
#include "../lights/directional_light.h"
#include "../cameras/camera.h"

#include "../models/model.h"
#include "../particles/particle_system.h"
#include "../primitives/terrain.h"
#include "../misc/skybox.h"

#include "../textures/cubemap_texture_payload.h"
#include "../ui/font_data.h"
#include "../ui/rect_data.h"
#include "../ui/sprite_data.h"

#include "../backends/opengl/opengl_skybox_gpu_resource.h"
#include "../backends/opengl/opengl_font_gpu_resource.h"


#include "../debug/debug_plane_grid.h"

#include "../misc/ltc_matrix.h"

#include "../misc/noncopyable.h"
#include "../managers/log_manager.h"
#include "../managers/texture_manager.h"


namespace engine
{
	struct FrameData
	{
		glm::mat4 projection;
		glm::mat4 view;
		glm::vec3 viewPos;
	};

	/// <summary>
	/// Abstract class for renderers
	/// In the learnopengl.com tutorials and in most OpenGL contexts by convention:

	// + Y points up(toward the top of the screen).
	// - Y points down(toward the bottom of the screen).

	// This is the standard coordinate system used in OpenGL and many 3D graphics applications :

	// + X : Right
	// - X : Left
	// + Y : Up
	// - Y : Down
	// + Z : Out of the screen(toward the viewer)
	// - Z : Into the screen(away from the viewer)
	/// </summary>
	class Renderer : private NonCopyable
	{
	public:
		// public shaders (accessible from outside)
		
		// Shader that renders the color framebuffer to the screen
		std::unique_ptr<Shader> screenShader{};

		// Shader that renders a depth framebuffer for shadow maps
		std::unique_ptr<Shader> directionalDepthMapShader{};
		std::unique_ptr<Shader> directionalDepthMapTessellationShader{};

		std::unique_ptr<Shader> pointDepthMapShader{};
		std::unique_ptr<Shader> pointDepthMapTessellationShader{};
		
		std::unique_ptr<Shader> depthMapToQuadShader{}; // for depth map texture debugging purposes
		std::unique_ptr<Shader> cubeFaceDebugShader{}; // for depth map cube map textures debugging purposes


		std::unique_ptr<Shader> uiTextShader{};
		std::unique_ptr<Shader> uiRectShader{};
		std::unique_ptr<Shader> uiSpriteShader{};

		
		Renderer(GLFWwindow* window, RenderMethod method);
		virtual ~Renderer();

		virtual void setup(int width, int height, const std::shared_ptr<Camera>& camera, const std::vector<std::shared_ptr<Light>>& lights) = 0;
		virtual void loop(int width, int height, std::shared_ptr<Camera>& camera, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::function<void()> updateUI, const std::string& hash) = 0;

		void initFramebuffer(RenderMethod method, int width, int height, ubyte msaaSamples);

		virtual void initColorFramebuffer(int width, int height) = 0;
		

		virtual void setLightsCount(unsigned short pointLightCount, unsigned short dirLightCount, unsigned short spotLightCount, unsigned int areaLightCount) = 0;

		void setShouldSupportTessellation(bool supportTessellation);

		virtual std::unique_ptr<Shader>& getShader() = 0;

		virtual void uploadPrimitive(Primitive& primitive) = 0;
		virtual void uploadMesh(Mesh& mesh) = 0;

		

		virtual void renderModel(Model& model, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, SharedModel* sharedModel) = 0;
		virtual void renderPrimitive(Primitive& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform) = 0;

		// 2 special cases to get rid of
		virtual void uploadParticleSystem(ParticleSystem& primitive) = 0;
		virtual void uploadTerrain(Terrain& primitive) = 0;

		virtual void renderParticleSystem(ParticleSystem& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform, const glm::mat4& projection, const glm::mat4& view) = 0;
		virtual void renderTerrain(Terrain& primitive, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix, const Transform& localTransform) = 0;
		
		
		virtual void renderUIText(const FontData& fontData, const std::shared_ptr<FontGPUResource>& gpuResource, const std::string& text,	float x, float y, float scale, const Color& color, int viewportWidth, int viewportHeight) = 0;
		virtual void renderUIRectangle(const std::shared_ptr<RectGPUResource>& resource, const glm::vec2& position, const glm::vec2& size, float rotation,	const Color& fillColor,	const Color& borderColor, float borderThickness, float borderRadius, const glm::vec2& viewportSize) = 0;
		virtual void renderUISprite(const SpriteData& spriteData) = 0;

		// upload textures
		virtual void uploadMeshTextures(Mesh& mesh) = 0;
		virtual void uploadPrimitiveTextures(Primitive& primitive) = 0;
		virtual void uploadEditorTexture(Texture& texture) = 0;

		virtual std::shared_ptr<SkyboxGPUResource> uploadSkybox(const CubemapTexturePayload& payload) = 0;
		
		virtual std::shared_ptr<FontGPUResource> uploadUIText(const FontData& fontData) = 0;
		virtual std::shared_ptr<RectGPUResource> uploadUIRectangle(const RectData& rectData) = 0;
		virtual std::shared_ptr<SpriteGPUResource> uploadUISprite() = 0;

		
		

		virtual void clean() = 0;

	protected:
		GLFWwindow* m_window{};

		RenderMethod m_renderMethod{ RenderMethod::PBR };

		std::shared_ptr<Camera> m_camera{};

		std::vector<std::shared_ptr<Light>> m_lights{};

		

		// internal shaders (not accessible)
		// PBR
		std::unique_ptr<Shader> m_equirectangularToCubemapShader{};
		std::unique_ptr<Shader> m_irradianceShader{};
		std::unique_ptr<Shader> m_prefilterShader{};
		std::unique_ptr<Shader> m_brdfShader{};

		std::unique_ptr<Shader> m_outlineColorShader{};

		// bloom
		std::unique_ptr<Shader> m_bloomBrightExtractionShader{};
		std::unique_ptr<Shader> m_bloomBlurShader{};
		std::unique_ptr<Shader> m_bloomFinalShader{};

		


		unsigned short m_spotLightCount{};
		unsigned short m_dirLightCount{};
		unsigned short m_pointLightCount{};
		unsigned short m_areaLightCount{};

		DebugPlaneGrid m_debugPlaneGrid{};


		bool m_supportTessellation{ false };

		virtual void initRenderStates(const SceneSettings& settings) = 0;
		virtual void loadShaders() = 0;
		virtual void initFramebuffers(const SceneSettings& settings, int width, int height) = 0;
		virtual void setupShaderBindings(const SceneSettings& settings) = 0;
		virtual void setupScreenShaderBindings() = 0;
		virtual void setupBackgroundShaderBindings() = 0;


		virtual void enableDepthTest(bool enable) = 0;
		virtual void enableStencilTest(bool enable) = 0;
		virtual void enableFaceCulling(bool enable) = 0;
		virtual void enableWireframeMode(bool enable) = 0;


		virtual void initDepthMapFramebuffer(GLsizei shadowSize) = 0;
		virtual void computeDepthMapFramebuffer(GLsizei width, GLsizei height, bool enableShadows, GLsizei shadowMapsTextureSize, std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update) = 0;




		void initDebugPlaneGrid();
		void renderDebugPlaneGrid(const glm::mat4& projection, const glm::mat4& view);

		virtual void computeColorFramebuffer(const SceneSettings& settings) = 0; //aaaaa
		virtual void computeHDRColorFramebuffer(int width, int height, const SceneSettings& settings) = 0; //aaa

		virtual void updateEditorPropertySettings(int width, int height) = 0;

		bool supportTessellation() const { return m_supportTessellation; }


		FrameData buildFrameData(int width, int height);

		virtual void beginFrame(const SceneSettings& settings, int width, int height) = 0;
		virtual void endFrame() = 0;


		virtual bool bindShaderTextures(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, const std::string& meshName, int baseUnit = Material::MATERIAL_BASE_UNIT, bool resetHasTextures = true) = 0;
		virtual void unbindShaderTextures(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit = Material::MATERIAL_BASE_UNIT) const = 0;



		virtual std::shared_ptr<TextureGPUResource> uploadTexture(const TextureData& textureData) = 0;
		virtual std::shared_ptr<TextureGPUResource> uploadHDRTexture(const HDRTextureData& textureData) = 0;



		virtual std::shared_ptr<TextureGPUResource> createMTexture() = 0;
		virtual std::shared_ptr<TextureGPUResource> createLUTTexture() = 0;




	private:
		virtual void initDummyCubeMap() = 0;

		virtual void initColorFramebufferMSAA(int width, int height, const ubyte samples) = 0;
		virtual void initHDRColorFramebufferMSAA(int width, int height, const ubyte samples) = 0;

		virtual void initSpotLightDepthMapFramebuffer(GLsizei shadowSize) = 0; // for point light
		virtual void initPointLightDepthMapFramebuffer(GLsizei shadowSize) = 0; // for omni light

		virtual void computeSpotLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<Light> light) = 0;
		virtual void computePointLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, ushort width, ushort height, bool enableShadows, ushort shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<engine::Light> light) = 0;

		virtual void renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix) = 0;
	};
}