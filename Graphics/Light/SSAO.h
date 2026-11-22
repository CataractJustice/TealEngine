#pragma once

#include "Graphics/Light/ILight.h"
#include "Graphics/Texture.h"
#include "Graphics/FrameBuffer/FrameBuffer.h"

namespace TealEngine
{
	class SSAO : public ILight
	{
	private:
		float strength;
		float radius;
		glm::vec4 ambient;
		Texture ssaoBufferTexture;
		FrameBuffer fbo;

	public:
		SSAO();
		void renderLight(const RenderTexturesCollection& renderTextures, Camera* camera, DeferredRenderer* renderer) override;
	};
}
