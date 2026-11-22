#pragma once
#include "libs/glm/glm.hpp"
#include <cstdint>

namespace TealEngine
{
	class Collider;

	struct Collision 
	{
		Collider* collider;
		Collider* collidedWith;
		glm::vec3 pos;
		glm::vec3 relativePos;
		glm::vec3 normal;
		float depth;
		std::uint64_t contactId = 0;
	};
} // namespace TealEngine
