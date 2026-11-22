#include "Physics/CollisionSolver.h"
#include "GameNode/GameNode3D.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace TealEngine
{
	namespace
	{
		struct OrientedBox
		{
			glm::vec3 center;
			std::array<glm::vec3, 3> axes;
			glm::vec3 halfExtents;
		};

		OrientedBox makeOrientedBox(const BoxCollider& collider, const Transform& transform)
		{
			const glm::vec3 localMin = glm::min(collider.from, collider.to);
			const glm::vec3 localMax = glm::max(collider.from, collider.to);
			const glm::vec3 localCenter = (localMin + localMax) * 0.5f;
			const glm::vec3 localHalfExtents = (localMax - localMin) * 0.5f;
			const glm::vec3 scale = glm::abs(transform.getScale());
			const glm::mat4& rotation = transform.getRotationMatrix();

			OrientedBox box;
			box.center = transform.pointFromLocalToGlobal(localCenter);
			box.halfExtents = localHalfExtents * scale;
			for (int axis = 0; axis < 3; ++axis)
				box.axes[axis] = glm::normalize(glm::vec3(rotation[axis]));
			return box;
		}

		float projectRadius(const OrientedBox& box, const glm::vec3& axis)
		{
			return box.halfExtents.x * glm::abs(glm::dot(box.axes[0], axis))
				+ box.halfExtents.y * glm::abs(glm::dot(box.axes[1], axis))
				+ box.halfExtents.z * glm::abs(glm::dot(box.axes[2], axis));
		}

		glm::vec3 supportPoint(const OrientedBox& box, const glm::vec3& direction)
		{
			glm::vec3 point = box.center;
			for (int axis = 0; axis < 3; ++axis)
			{
				const float projection = glm::dot(box.axes[axis], direction);
				if (projection > 1e-6f)
					point += box.axes[axis] * box.halfExtents[axis];
				else if (projection < -1e-6f)
					point -= box.axes[axis] * box.halfExtents[axis];
			}
			return point;
		}
	}

	std::pair<Collision, Collision> CollisionSolver::BoxToBox(BoxCollider* bca, BoxCollider* bcb)
	{
		const Transform& transformA = bca->getParentOfType<GameNode3D>()->getWorldTransform();
		const Transform& transformB = bcb->getParentOfType<GameNode3D>()->getWorldTransform();
		const OrientedBox boxA = makeOrientedBox(*bca, transformA);
		const OrientedBox boxB = makeOrientedBox(*bcb, transformB);

		float minimumOverlap = std::numeric_limits<float>::max();
		glm::vec3 normal(1.0f, 0.0f, 0.0f);
		bool separated = false;

		auto testAxis = [&](const glm::vec3& candidate)
		{
			const float axisLengthSquared = glm::dot(candidate, candidate);
			if (axisLengthSquared < 1e-10f)
				return true;

			const glm::vec3 axis = candidate / std::sqrt(axisLengthSquared);
			const float overlap = projectRadius(boxA, axis)
				+ projectRadius(boxB, axis)
				- glm::abs(glm::dot(boxA.center - boxB.center, axis));
			if (overlap < minimumOverlap)
			{
				minimumOverlap = overlap;
				normal = glm::dot(boxA.center - boxB.center, axis) < 0.0f ? -axis : axis;
			}
			if (overlap < 0.0f)
			{
				separated = true;
				return false;
			}
			return true;
		};

		for (int i = 0; i < 3 && !separated; ++i)
			testAxis(boxA.axes[i]);
		for (int i = 0; i < 3 && !separated; ++i)
			testAxis(boxB.axes[i]);
		for (int i = 0; i < 3 && !separated; ++i)
		{
			for (int j = 0; j < 3 && !separated; ++j)
				testAxis(glm::cross(boxA.axes[i], boxB.axes[j]));
		}

		const glm::vec3 positionA = (supportPoint(boxA, -normal) + supportPoint(boxB, normal)) * 0.5f;
		const glm::vec3 originA = transformA.getPosition();
		const glm::vec3 originB = transformB.getPosition();

		Collision collisionA{};
		collisionA.collider = bca;
		collisionA.collidedWith = bcb;
		collisionA.pos = positionA;
		collisionA.relativePos = positionA - originA;
		collisionA.normal = normal;
		collisionA.depth = minimumOverlap;

		Collision collisionB{};
		collisionB.collider = bcb;
		collisionB.collidedWith = bca;
		collisionB.pos = positionA;
		collisionB.relativePos = positionA - originB;
		collisionB.normal = -normal;
		collisionB.depth = minimumOverlap;

		return { collisionA, collisionB };
	}
}
