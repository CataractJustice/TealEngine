#pragma once

#include "Graphics/Light/ILight.h"
#include <glm/glm.hpp>

namespace TealEngine
{
	class PointLight : public ILight
	{
	public:
		glm::vec4 color;
		glm::vec3 position;
		glm::vec3 CLQRatios;

		PointLight(glm::vec4 color = glm::vec4(1.0f), float radius = 10.0f);
		void renderLight(const RenderTexturesCollection& renderTextures, Camera* camera, DeferredRenderer* renderer) override;
	};
}
