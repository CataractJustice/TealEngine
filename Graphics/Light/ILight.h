#pragma once

#include "GameNode/Component.h"
#include "Graphics/Renderer/RenderUtil.h"

namespace TealEngine
{
	class Camera;
	class DeferredRenderer;

	class ILight : public Component
	{
	public:
		virtual void renderLight(const RenderTexturesCollection& renderTextures, Camera* camera, DeferredRenderer* renderer) = 0;
	};
}
