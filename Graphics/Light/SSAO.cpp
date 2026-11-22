#include "Graphics/Light/SSAO.h"
#include "Graphics/Light/LightMaterials.h"
#include "Graphics/DeferredRenderer.h"
#include "GameNode/ComponentFactory.h"
#include "GameNode/GameNode3D.h"
#include "Graphics/Renderer/RenderUtil.h"
#include <glm/gtc/type_ptr.hpp>

namespace TealEngine
{
	SSAO::SSAO() : ssaoBufferTexture(GL_TEXTURE_2D, GL_RGB32F, GL_RGB, GL_FLOAT)
	{
		addProp(new FloatProp(&strength), "Strength");
		addProp(new FloatProp(&radius), "Radius");
		addProp(new ColorProp(glm::value_ptr(ambient)), "Ambient");
		strength = 0.5f;
		radius = 0.1f;

		ssaoBufferTexture.create(1, 1, 0);

		fbo.bind();
		fbo.attachTexture(ssaoBufferTexture.id(), 0);
		fbo.enable(1);
		fbo.apply();
		fbo.unbind();
	}

	void SSAO::renderLight(const RenderTexturesCollection& renderTextures, Camera* camera, DeferredRenderer*)
	{
		fbo.bind();
		fbo.apply();
		glClear(GL_COLOR_BUFFER_BIT);
		int w = camera->getWidth() / 4.0f;
		int h = camera->getHeight() / 4.0f;
		if (ssaoBufferTexture.getWidth() != w || ssaoBufferTexture.getHeight() != h)
		{
			fbo.viewport(w, h);
			ssaoBufferTexture.create(w, h);
		}
		ssaoMaterial->setTexture("PositionMap", &renderTextures.position, 1, 0);
		ssaoMaterial->setTexture("NormalMap", &renderTextures.normal, 1, 0);
		glm::vec3 dir = camera->getParentOfType<GameNode3D>()->getWorldTransform().forward();
		ssaoMaterial->setUniform("direction", &dir, sizeof(float) * 3, 0);
		ssaoMaterial->setUniform("strength", &strength, sizeof(float), 0);
		ssaoMaterial->setUniform("radius", &radius, sizeof(float), 0);
		ssaoMaterial->setUniform("ambient", &ambient, sizeof(float) * 4, 0);
		Render::renderShader(ssaoMaterial);
		fbo.unbind();
		unsigned int ssaoTexId = ssaoBufferTexture.id();
		lightAddMaterial->setTexture("textureImage", &ssaoTexId, 1, 0);
		Render::renderShader(lightAddMaterial);
	}

	EXPORT_COMPONENT(SSAO);
}
