#include "Graphics/Light/PointLight.h"
#include "Graphics/Light/LightMaterials.h"
#include "Graphics/DeferredRenderer.h"
#include "GameNode/GameNode3D.h"
#include "GameNode/ComponentFactory.h"
#include "Graphics/Renderer/RenderUtil.h"
#include <glm/gtc/type_ptr.hpp>

namespace TealEngine
{
	PointLight::PointLight(glm::vec4 color, float)
	{
		this->color = color;
		this->CLQRatios = glm::vec3(0.0f, 1.0f, 1.0f);
		addProp(new ColorProp(glm::value_ptr(this->color)), "Color");
		addProp(new FloatVecProp(glm::value_ptr(this->CLQRatios), 3), "Constant/Linear/Quadratic attenuation ratio");
	}

	void PointLight::renderLight(const RenderTexturesCollection& renderTextures, Camera* camera, DeferredRenderer*)
	{
		position = this->getParentOfType<GameNode3D>()->getWorldTransform().getPosition();
		pLightMaterial->setTexture("PositionMap", &renderTextures.position, 1, 0);
		pLightMaterial->setTexture("NormalMap", &renderTextures.normal, 1, 0);
		pLightMaterial->setTexture("SpecularMap", &renderTextures.specular, 1, 0);
		pLightMaterial->setTexture("TransparentPositionMap", &renderTextures.transparentPositionAlpha, 1, 0);
		pLightMaterial->setTexture("TransparentNormalMap", &renderTextures.transparentNormal, 1, 0);
		glm::vec3 viewPos = camera->getParentOfType<GameNode3D>()->getWorldTransform().getPosition();

		pLightMaterial->setUniform("lightPosition", &position, sizeof(position), nullptr);
		pLightMaterial->setUniform("cameraPosition", &viewPos, sizeof(viewPos), nullptr);
		pLightMaterial->setUniform("lightColor", &color, sizeof(color), nullptr);
		pLightMaterial->setUniform("attenuationConstant", &CLQRatios.x, sizeof(float), nullptr);
		pLightMaterial->setUniform("attenuationLinear", &CLQRatios.y, sizeof(float), nullptr);
		pLightMaterial->setUniform("attenuationQuadratic", &CLQRatios.z, sizeof(float), nullptr);
		Render::renderShader(pLightMaterial);
	}

	EXPORT_COMPONENT(PointLight);
}
