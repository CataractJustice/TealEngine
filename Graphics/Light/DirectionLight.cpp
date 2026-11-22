#include "Graphics/Light/DirectionLight.h"
#include "Graphics/Light/LightMaterials.h"
#include "GameNode/GameNode3D.h"
#include "Graphics/DeferredRenderer.h"
#include "Graphics/Renderer/RenderUtil.h"
#include "Core.h"
#include "GameNode/ComponentFactory.h"
#include <cstring>
#include <glm/gtc/type_ptr.hpp>

namespace TealEngine
{
	void DirectionLight::updateCameraPos(int i, Camera* camera)
	{
		float ratioSum = 0.0f;
		float currZ = camera->getNear();
		float zSegment = currZ;
		for (unsigned int j = 0; j < cascades; j++) ratioSum += this->cascadesRatio[j];

		for (unsigned int j = 0; j <= i; j++) {
			currZ = zSegment;
			zSegment += shadowFar * (this->cascadesRatio[j] / ratioSum);
		}

		glm::vec3 pos = camera->getParentOfType<GameNode3D>()->getWorldTransform().getPosition();
		glm::vec4 p1 = glm::inverse(camera->getPV()) * glm::vec4(-1.0f, -1.0f, 1.0f, 1.0f);
		glm::vec4 p2 = glm::inverse(camera->getPV()) * glm::vec4(1.0f, -1.0f, 1.0f, 1.0f);
		glm::vec4 p3 = glm::inverse(camera->getPV()) * glm::vec4(-1.0f, 1.0f, 1.0f, 1.0f);
		glm::vec4 p4 = glm::inverse(camera->getPV()) * glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
		p1 /= p1.w;
		p2 /= p2.w;
		p3 /= p3.w;
		p4 /= p4.w;
		glm::vec3 d1 = glm::normalize(glm::vec3(p1) - pos);
		glm::vec3 d2 = glm::normalize(glm::vec3(p2) - pos);
		glm::vec3 d3 = glm::normalize(glm::vec3(p3) - pos);
		glm::vec3 d4 = glm::normalize(glm::vec3(p4) - pos);

		glm::vec3 c1 = pos + d1 * currZ;
		glm::vec3 c2 = pos + d2 * currZ;
		glm::vec3 c3 = pos + d3 * currZ;
		glm::vec3 c4 = pos + d4 * currZ;
		glm::vec3 c5 = pos + d1 * zSegment;
		glm::vec3 c6 = pos + d2 * zSegment;
		glm::vec3 c7 = pos + d3 * zSegment;
		glm::vec3 c8 = pos + d4 * zSegment;

		glm::vec3 segmentMin =
		glm::min(
			glm::min(
				glm::min(c1, c2),
				glm::min(c3, c4)
			),
			glm::min(
				glm::min(c5, c6),
				glm::min(c7, c8)
			)
		);

		glm::vec3 segmentMax =
		glm::max(
			glm::max(
				glm::max(c1, c2),
				glm::max(c3, c4)
			),
			glm::max(
				glm::max(c5, c6),
				glm::max(c7, c8)
			)
		);

		Transform& camTransform = ((GameNode3D*)shadowCamera[i])->getRelativeTransform();
		glm::vec3 center = (segmentMin + segmentMax) / 2.0f;

		glm::vec3 scale = segmentMax - segmentMin;
		float scalemax = glm::max(scale.x, glm::max(scale.y, scale.z));
		camTransform.setPosition(center);
		camTransform.setRotationMatrix(((GameNode3D*)this->getParent())->getWorldTransform().getRotationMatrix());

		shadowCamera[i]->findComponentsByType<Camera>()[0]->setOrthoProjection(scalemax, scalemax, -shadowFar, scalemax);
	}

	void DirectionLight::setCascadeRatio(unsigned int cascade, float ratio)
	{
		this->cascadesRatio[cascade] = ratio;
	}

	Camera* DirectionLight::getShadowCamera(int index)
	{
		return (Camera*)(this->shadowCamera[index]->findComponentsByType<Camera>()[0]);
	}

	void DirectionLight::setupUniforms(const RenderTexturesCollection& renderTextures, glm::vec3 viewPos)
	{
		dLightMaterial->setTexture("PositionMap", &renderTextures.position, 1, 0);
		dLightMaterial->setTexture("NormalMap", &renderTextures.normal, 1, 0);
		dLightMaterial->setTexture("SpecularMap", &renderTextures.specular, 1, 0);
		dLightMaterial->setTexture("TransparentPositionMap", &renderTextures.transparentPositionAlpha, 1, 0);
		dLightMaterial->setTexture("TransparentNormalMap", &renderTextures.transparentNormal, 1, 0);
		glm::mat4 PV[8];
		unsigned int shadowMapsArray[8];
		memset(shadowMapsArray, 0, sizeof(shadowMapsArray));
		for (unsigned int i = 0; i < shadowCascades(); i++)
		{
			shadowMapsArray[i] = shadowMaps[i].id();
			PV[i] = getShadowCamera(i)->getPV();
		}

		dLightMaterial->setTexture("ShadowMap[0]", shadowMapsArray, 8, 0);

		glm::vec3 direction = ((GameNode3D*)this->getParent())->getWorldTransform().forward();
		int cascades = shadowCascades();

		dLightMaterial->setUniform("lightViewProjection[0]", PV, sizeof(PV), 0);
		dLightMaterial->setUniform("lightDirection", &direction, sizeof(direction), 0);
		dLightMaterial->setUniform("cameraPosition", &viewPos, sizeof(viewPos), 0);
		dLightMaterial->setUniform("lightColor", &color, sizeof(color), 0);
		dLightMaterial->setUniform("indirectLightColor", &indirectColor, sizeof(indirectColor), 0);
		dLightMaterial->setUniform("cascadeCount", &cascades, sizeof(int), 0);
	}

	GLuint DirectionLight::shadowResolution()
	{
		return this->resolution;
	}

	GLuint DirectionLight::shadowCascades()
	{
		return this->cascades;
	}

	DirectionLight::DirectionLight(GLuint shadow_resolution, GLuint cascades, GLfloat shadowFar)
	{
		addProp(new IntProp((int*)&this->resolution), "Shadow map resolution");
		addProp(new FloatProp((float*)&this->shadowFar), "Shadow distance");
		addProp(new IntProp((int*)&this->cascades), "Count of cascades");
		addProp(new ColorProp(glm::value_ptr(this->color)), "Light color");
		addProp(new ColorProp(glm::value_ptr(this->indirectColor)), "Light indirect color");
		resolution = shadow_resolution;
		this->shadowFar = shadowFar;
		this->cascades = cascades;

		for (unsigned int i = 0; i < 8; i++) {
			cascadesRatio[i] = (i*i+1.0f);
			GameNode* cameraNode = new GameNode3D();
			Camera* camera = new Camera();
			cameraNode->attachComponent(camera);
			shadowCamera.push_back(cameraNode);
			this->shadowMaps[i] = Texture(GL_TEXTURE_2D, GL_DEPTH_COMPONENT32, GL_DEPTH_COMPONENT, GL_FLOAT);
			this->shadowMaps[i].create(resolution, resolution, 0);
			this->frameBuffers[i].attachDepthTexture(shadowMaps[i].id());
			this->frameBuffers[i].viewport(resolution, resolution);
			this->depthPostFramebuffers[i].attachTexture(shadowMaps[i].id(), 0);
			this->depthPostFramebuffers[i].enable(0);
			this->depthPostFramebuffers[i].viewport(resolution, resolution);
		}
	}

	DirectionLight::~DirectionLight()
	{
		for (int i = 0; i < 8; i++)
		{
			delete shadowCamera[i];
		}
	}

	void DirectionLight::postProcess(unsigned int unlitColor, unsigned int litColor, unsigned int position, unsigned int normal, unsigned int specular, unsigned int light, FrameBuffer* frameBuffer)
	{
	}

	void DirectionLight::renderLight(const RenderTexturesCollection& renderTextures, Camera* camera, DeferredRenderer* renderer)
	{
		glDepthMask(true);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_CULL_FACE);
		glCullFace(GL_FRONT);
		glClearDepth(1.0);
		for (int c = 0; c < shadowCascades(); c++)
		{
			if ((frameCounter - c) % (1 << c)) continue;
			updateCameraPos(c, camera);

			Core::setCamera(shadowCamera[c]->findComponentsByType<Camera>()[0]);
			frameBuffers[c].bind();
			frameBuffers[c].apply();
			glClear(GL_DEPTH_BUFFER_BIT);
			renderer->renderModels(shadowMapMaterial);
			if (frameBuffers[c].getDepthTexture() != shadowMaps[c].id()) throw "frame buffer depth texture id does not match the shadow map texture id";

			float pixelsize = 1.0f / (float)resolution;
			depthPostMaterial->setUniform("pixelsize", &pixelsize, sizeof(float), 0);
			unsigned int shadowmapid = this->shadowMaps[c].id();
			depthPostMaterial->setTexture("shadowmap", &shadowmapid);
			Render::renderShader(depthPostMaterial);
			frameBuffers[c].unbind();
		}
		glDisable(GL_DEPTH_TEST);
		glDepthMask(false);
		glDisable(GL_CULL_FACE);
		setupUniforms(renderTextures, camera->getParentOfType<GameNode3D>()->getWorldTransform().getPosition());
		Render::renderShader(dLightMaterial);
		frameCounter++;
	}

	void DirectionLight::onPropSet(const std::string& name)
	{
		if (cascades > 8) cascades = 8;
		if (cascades < 1) cascades = 1;
		if (resolution < 1) resolution = 1;
		if (resolution > 8192) resolution = 8192;
		for (unsigned int i = 0; i < cascades; i++) {
			frameBuffers[i].viewport(resolution, resolution);
			shadowMaps[i].create(resolution, resolution, 0);
			frameBuffers[i].attachDepthTexture(shadowMaps[i].id());
		}
	}

	EXPORT_COMPONENT(DirectionLight);
}
