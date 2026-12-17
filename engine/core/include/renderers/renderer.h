#pragma once

#include "../app/scene_settings.h"

#include "../shaders/shader.h"
#include "../shaders/opengl_shader.h"
#include "../shaders/vulkan_shader.h"
#include "../lights/light.h"
#include "../lights/point_light.h"
#include "../lights/spot_light.h"
#include "../lights/directional_light.h"
#include "../cameras/camera.h"

#include "../models/model.h"
#include "../particles/particle_system.h"
#include "../primitives/terrain.h"
#include "../misc/skybox.h"

#include "../backends/opengl/opengl_helper.h"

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

		
		Renderer(GLFWwindow* window, RenderMethod method);
		virtual ~Renderer();

		virtual void setup(int width, int height, const std::shared_ptr<Camera>& camera, const std::vector<std::shared_ptr<Light>>& lights) = 0;
		virtual void loop(int width, int height, std::shared_ptr<Camera>& camera, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::function<void()> updateUI, const std::string& hash) = 0;

		void initFramebuffer(RenderMethod method, int width, int height, ubyte msaaSamples);

		void initColorFramebuffer(int width, int height);
		void initColorFramebufferMSAA(int width, int height, const ubyte samples = 4);
		void initHDRColorFramebufferMSAA(int width, int height, const ubyte samples = 4);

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
		
		
		

		virtual void uploadMeshTextures(Mesh& mesh) = 0;
		virtual void uploadPrimitiveTextures(Primitive& primitive) = 0;

		virtual void uploadEditorTexture(Texture& texture) = 0;
		virtual std::shared_ptr<SkyboxGPUResource> uploadSkybox(const CubemapTexturePayload& payload) = 0;


		


		virtual void clean() = 0;

	protected:
		GLFWwindow* m_window{};

		RenderMethod m_renderMethod{ RenderMethod::PBR };

		std::shared_ptr<Camera> m_camera{};

		std::vector<std::shared_ptr<Light>> m_lights{};

		// renderbuffer object to render the main framebuffer
		GLuint rbo{};

		// main framebuffer
		GLuint colorFramebuffer{};

		// depth map framebuffer for shadow maps
		GLuint depthMapFramebuffer{};

		// texture ID that holds main framebuffer rendering
		GLuint textureColorBuffer{};

		// texture ID that holds depth map framebuffer
		GLuint textureDepthMapBuffer{};

		GLuint m_dummyCubeMapTexture = 0;
		
		GLint m_prevPolyModes[2]{};

		// internal shaders (not accessible)
		// PBR
		std::unique_ptr<Shader> equirectangularToCubemapShader{};
		std::unique_ptr<Shader> irradianceShader{};
		std::unique_ptr<Shader> prefilterShader{};
		std::unique_ptr<Shader> brdfShader{};

		std::unique_ptr<Shader> outlineColorShader{};

		// bloom
		std::unique_ptr<Shader> bloomBrightExtractionShader{};
		std::unique_ptr<Shader> bloomBlurShader{};
		std::unique_ptr<Shader> bloomFinalShader{};

		

		// HDR
		unsigned int resolveFBO{};



		// bloom
		GLuint m_bloomBrightTexture = 0;

		GLuint m_pingPongFBO[2]{};
		GLuint m_pingPongColorBuffer[2]{};

		GLuint m_bloomFBO = 0;
		GLuint m_finalBloomTexture = 0;


		unsigned int irradianceMap{};
		unsigned int prefilterMap{};
		unsigned int brdfLUTTexture{};
		unsigned int envCubemap{};

		// for area lights
		unsigned int LTC1Map{};
		unsigned int LTC2Map{};

		

		unsigned short m_spotLightCount{};
		unsigned short m_dirLightCount{};
		unsigned short m_pointLightCount{};
		unsigned short m_areaLightCount{};

		DebugPlaneGrid m_debugPlaneGrid{};

		virtual void initRenderStates(const SceneSettings& settings) = 0;
		virtual void loadShaders() = 0;
		virtual void initFramebuffers(const SceneSettings& settings, int width, int height) = 0;
		virtual void setupShaderBindings(const SceneSettings& settings) = 0;
		virtual void setupScreenShaderBindings() = 0;
		virtual void setupBackgroundShaderBindings() = 0;


		void enableDepthTest(bool enable);
		void enableStencilTest(bool enable);
		void enableFaceCulling(bool enable);
		

		void initDepthMapFramebuffer(GLsizei shadowSize);
		void computeDepthMapFramebuffer(GLsizei width, GLsizei height, bool enableShadows, GLsizei shadowMapsTextureSize, std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update);




		void initDebugPlaneGrid();
		void renderDebugPlaneGrid(const glm::mat4& projection, const glm::mat4& view);

		void computeColorFramebuffer(const SceneSettings& settings);
		void computeHDRColorFramebuffer(int width, int height, const SceneSettings& settings);

		void updateEditorPropertySettings(int width, int height);

		bool supportTessellation() const { return m_supportTessellation; }


		FrameData buildFrameData(int width, int height);

		virtual void beginFrame(const SceneSettings& settings, int width, int height) = 0;
		virtual void endFrame() = 0;


		virtual bool bindShaderTextures(std::unique_ptr<Shader>& shader, const std::vector<std::shared_ptr<Texture>>& textures, const std::string& meshName, int baseUnit = Material::MATERIAL_BASE_UNIT, bool resetHasTextures = true) = 0;
		virtual void unbindShaderTextures(const std::vector<std::shared_ptr<Texture>>& textures, int baseUnit = Material::MATERIAL_BASE_UNIT) const = 0;



		virtual std::shared_ptr<TextureGPUResource> uploadTexture(const TextureData& textureData) = 0;
		virtual std::shared_ptr<TextureGPUResource> uploadHDRTexture(const HDRTextureData& textureData) = 0;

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


		// base
		unsigned int U_BG_ENV = 5;
		unsigned int U_SHADOW_MAP = 1; // spot lights & dir lights
		unsigned int U_SHADOW_MAP_CUBE = 2; // point lights
		unsigned int U_LTC1 = 3; // area lights
		unsigned int U_LTC2 = 4; // area lights


		// BlinnPhong
		// Renderer-reserved units (example, but validate against GL_MAX_TEXTURE_IMAGE_UNITS):



		// PBR
		// Renderer-reserved units (example, but validate against GL_MAX_TEXTURE_IMAGE_UNITS):
		
		unsigned int U_IRR = 7;
		unsigned int U_PREF = 8;
		unsigned int U_BRDF = 9;



		virtual GLuint loadMTexture() = 0;
		virtual GLuint loadLUTTexture() = 0;



	private:
		bool m_supportTessellation{ false };

		void initDummyCubeMap();

		void initSpotLightDepthMapFramebuffer(GLsizei shadowSize); // for point light
		void initPointLightDepthMapFramebuffer(GLsizei shadowSize); // for omni light

		void computeSpotLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, GLsizei width, GLsizei height, bool enableShadows, GLsizei shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<Light> light);
		void computePointLightDepthMapFramebuffer(std::unique_ptr<Shader>& shader, std::unique_ptr<Shader>& shaderTessellation, GLsizei width, GLsizei height, bool enableShadows, GLsizei shadowSize, std::function<void(std::unique_ptr<Shader>&, std::unique_ptr<Shader>&)> update, std::shared_ptr<engine::Light> light);

		virtual void renderMesh(Mesh& mesh, std::unique_ptr<Shader>& shader, const glm::mat4& transformMatrix) = 0;

	};
}