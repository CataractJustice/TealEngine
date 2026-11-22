#include "Graphics/Light/Light.h"
#include "Graphics/Light/LightMaterials.h"
#include "Core.h"
#include "Kirino/Material.h"

namespace TealEngine
{
	Kirino::Material* pLightMaterial = nullptr;
	Kirino::Material* dLightMaterial = nullptr;
	Kirino::Material* aLightShader = nullptr;
	Kirino::Material* ssaoMaterial = nullptr;
	Kirino::Material* combineLightShader = nullptr;
	Kirino::Material* shadowMapMaterial = nullptr;
	Kirino::Material* shadowMapMaterialInstanced = nullptr;
	Kirino::Material* lightAddMaterial = nullptr;
	Kirino::Material* depthPostMaterial = nullptr;

	void lightInit()
	{
		if (pLightMaterial) delete pLightMaterial;
		if (dLightMaterial) delete dLightMaterial;
		if (shadowMapMaterial) delete shadowMapMaterial;
		if (shadowMapMaterialInstanced) delete shadowMapMaterialInstanced;
		if (ssaoMaterial) delete ssaoMaterial;
		if (lightAddMaterial) delete lightAddMaterial;
		if (depthPostMaterial) delete depthPostMaterial;
		pLightMaterial = new Kirino::Material;
		dLightMaterial = new Kirino::Material;
		shadowMapMaterial = new Kirino::Material;
		shadowMapMaterialInstanced = new Kirino::Material;
		ssaoMaterial = new Kirino::Material;
		lightAddMaterial = new Kirino::Material;
		depthPostMaterial = new Kirino::Material;
		pLightMaterial->setProgram(&Core::shadersManager.get("PointLight"));
		dLightMaterial->setProgram(&Core::shadersManager.get("DirectionLight"));
		lightAddMaterial->setProgram(&Core::shadersManager.get("LightAdd"));
		depthPostMaterial->setProgram(&Core::shadersManager.get("LightDepthPost"));

		unsigned int ditherId = Core::textureManager.get("RGBANoise.png").id();
		ssaoMaterial->setProgram(&Core::shadersManager.get("SSAO"));
		ssaoMaterial->setTexture("Dither", &ditherId);
		ssaoMaterial->setUniformBlock("CameraBlock", Core::materialsManager.getDefaultUBOs().at("CameraBlock"));

		shadowMapMaterial->setProgram(&Core::shadersManager.get("ShadowMap"));
		shadowMapMaterialInstanced->setProgram(&Core::shadersManager.get("ShadowMapInstanced"));
		shadowMapMaterial->setUniformBlock("CameraBlock", Core::materialsManager.getDefaultUBOs().at("CameraBlock"));
		shadowMapMaterial->setUniformBlock("TransformBlock", Core::materialsManager.getDefaultUBOs().at("TransformBlock"));
		shadowMapMaterialInstanced->setUniformBlock("CameraBlock", Core::materialsManager.getDefaultUBOs().at("CameraBlock"));
	}
}
