#pragma once

namespace Kirino
{
	class Material;
}

namespace TealEngine
{
	extern Kirino::Material* pLightMaterial;
	extern Kirino::Material* dLightMaterial;
	extern Kirino::Material* aLightShader;
	extern Kirino::Material* ssaoMaterial;
	extern Kirino::Material* combineLightShader;
	extern Kirino::Material* shadowMapMaterial;
	extern Kirino::Material* shadowMapMaterialInstanced;
	extern Kirino::Material* lightAddMaterial;
	extern Kirino::Material* depthPostMaterial;
}
