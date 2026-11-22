#include "RigidBody.h"
#include "GameNode/ComponentProp.h"
#include "GameNode/GameNode3D.h"
#include "Physics/Colliders/BoxCollider.h"
#include "Physics/Colliders/SphereCollider.h"
#include "libs/glm/gtc/type_ptr.hpp"

#include <cmath>
#include <bit>
#include <cstdint>
#include <functional>
#include <vector>

namespace TealEngine 
{
	namespace
	{
		struct BoxMassData
		{
			glm::vec3 center;
			glm::vec3 size;
			glm::mat3 rotation;
			float volume;
		};

		glm::mat3 diagonalMatrix(const glm::vec3& diagonal)
		{
			glm::mat3 matrix(0.0f);
			matrix[0][0] = diagonal.x;
			matrix[1][1] = diagonal.y;
			matrix[2][2] = diagonal.z;
			return matrix;
		}

		glm::mat3 crossProductMatrix(const glm::vec3& vector)
		{
			glm::mat3 matrix(0.0f);
			matrix[0] = glm::vec3(0.0f, vector.z, -vector.y);
			matrix[1] = glm::vec3(-vector.z, 0.0f, vector.x);
			matrix[2] = glm::vec3(vector.y, -vector.x, 0.0f);
			return matrix;
		}

		glm::mat3 parallelAxisTensor(float mass, const glm::vec3& offset)
		{
			return mass * (glm::dot(offset, offset) * glm::mat3(1.0f)
				- glm::outerProduct(offset, offset));
		}

		std::vector<BoxMassData> getBoxMassData(GameNode3D* node, float& totalVolume)
		{
			std::vector<BoxMassData> boxes;
			totalVolume = 0.0f;
			const Transform& transform = node->getWorldTransform();
			const glm::vec3 origin = transform.getPosition();
			const glm::vec3 scale = glm::abs(transform.getScale());
			for (Component* component : node->getComponents())
			{
				auto* box = dynamic_cast<BoxCollider*>(component);
				if (!box)
					continue;

				const glm::vec3 localMin = glm::min(box->from, box->to);
				const glm::vec3 localMax = glm::max(box->from, box->to);
				const glm::vec3 size = (localMax - localMin) * scale;
				const float volume = size.x * size.y * size.z;
				if (!(volume > 0.0f) || !std::isfinite(volume))
					continue;

				BoxMassData data;
				data.center = transform.pointFromLocalToGlobal((localMin + localMax) * 0.5f) - origin;
				data.size = size;
				data.rotation = glm::mat3(transform.getRotationMatrix());
				data.volume = volume;
				boxes.push_back(data);
				totalVolume += volume;
			}
			return boxes;
		}
	}

	std::set<RigidBody::CollisionContactKey> RigidBody::handledCollisionContacts;

	void RigidBody::beginCollisionStep()
	{
		handledCollisionContacts.clear();
	}

	bool RigidBody::claimCollisionContact(const Collision& collision)
	{
		if (collision.contactId != 0)
			return handledCollisionContacts.emplace(collision.contactId, 0, 0, 0, 0, 0).second;

		Collider* a = collision.collider;
		Collider* b = collision.collidedWith;
		if (std::less<Collider*>{}(b, a))
			std::swap(a, b);

		return handledCollisionContacts.emplace(
			0,
			reinterpret_cast<std::uintptr_t>(a),
			reinterpret_cast<std::uintptr_t>(b),
			std::bit_cast<std::uint32_t>(collision.pos.x),
			std::bit_cast<std::uint32_t>(collision.pos.y),
			std::bit_cast<std::uint32_t>(collision.pos.z)
		).second;
	}

	void RigidBody::setRadius(float r)
	{
		radius = glm::abs(r);
	}

	void RigidBody::setFixedRotation(bool fixed)
	{
		fixRotation = fixed;
	}

	void RigidBody::update()
	{
		auto* node = getParentOfType<GameNode3D>();
		if (!node)
			return;

		node->getRelativeTransform().translate(velocity);
		if (!fixRotation && glm::dot(angularVelocity, angularVelocity) > 0.0f)
			node->getRelativeTransform().globalRotate(glm::length(angularVelocity), glm::normalize(angularVelocity));
		if(!useObjectLocalGravity) 
			addVelocity(globalGravityAcceleration);
		else
			addVelocity(objectLocalGravity);
	}

	glm::vec3 RigidBody::getVelocity()
	{
		return velocity;
	}

	void RigidBody::addVelocity(glm::vec3 vel)
	{
		velocity += vel;
	}

	void RigidBody::addForce(glm::vec3 force, ForceMode mode)
	{
		switch (mode)
		{
		case ForceMode::IMPULSE:
			addVelocity(force * getInverseMass());
			break;
		case ForceMode::ACCELERATION:
			addVelocity(force);
			break;
		default:
			break;
		}
	}

	void RigidBody::addVelocityAtPos(glm::vec3 pos, glm::vec3 vel) 
	{
		if (fixRotation)
		{
			velocity += vel;
			return;
		}

		const float inverseMass = getInverseMass();
		if (inverseMass == 0.0f)
			return;

		const glm::vec3 offset = pos - getWorldCenterOfMass();
		const glm::mat3 skew = crossProductMatrix(offset);
		const glm::mat3 effectiveMass = inverseMass * glm::mat3(1.0f)
			- skew * getInverseInertiaWorld() * skew;
		const float determinant = glm::determinant(effectiveMass);
		if (!std::isfinite(determinant) || glm::abs(determinant) < 1e-9f)
			return;

		applyImpulseAtPos(pos, glm::inverse(effectiveMass) * vel);
	}

	void RigidBody::applyImpulseAtPos(glm::vec3 pos, glm::vec3 impulse)
	{
		const float inverseMass = getInverseMass();
		if (inverseMass == 0.0f)
			return;

		velocity += impulse * inverseMass;
		if (!fixRotation)
		{
			const glm::vec3 offset = pos - getWorldCenterOfMass();
			angularVelocity += getInverseInertiaWorld() * glm::cross(offset, impulse);
		}
	}

	glm::vec3 RigidBody::getVelocityAtPos(glm::vec3 pos)
	{
		if (fixRotation)
			return velocity;
		return velocity + glm::cross(angularVelocity, pos - getWorldCenterOfMass());
	}

	void RigidBody::setTorque(glm::vec3 torque)
	{
		angularVelocity = -torque;
	}

	glm::vec3 RigidBody::getTorque()
	{
		return -angularVelocity;
	}

	void RigidBody::setAngularVelocity(glm::vec3 value)
	{
		angularVelocity = value;
	}

	glm::vec3 RigidBody::getAngularVelocity() const
	{
		return angularVelocity;
	}

	float RigidBody::getInverseMass() const
	{
		return std::isfinite(material.mass) && material.mass > 0.0f
			? 1.0f / material.mass
			: 0.0f;
	}

	glm::vec3 RigidBody::getWorldCenterOfMass()
	{
		auto* node = getParentOfType<GameNode3D>();
		if (!node)
			return glm::vec3(0.0f);

		const Transform& transform = node->getWorldTransform();
		const glm::vec3 origin = transform.getPosition();
		float totalVolume = 0.0f;
		const std::vector<BoxMassData> boxes = getBoxMassData(node, totalVolume);

		if (totalVolume <= 0.0f)
			return origin;

		glm::vec3 center(0.0f);
		for (const BoxMassData& box : boxes)
			center += box.center * (box.volume / totalVolume);
		return origin + center;
	}

	glm::mat3 RigidBody::getInverseInertiaWorld()
	{
		if (fixRotation || getInverseMass() == 0.0f)
			return glm::mat3(0.0f);

		auto* node = getParentOfType<GameNode3D>();
		if (!node)
			return glm::mat3(0.0f);

		const Transform& transform = node->getWorldTransform();
		const glm::vec3 origin = transform.getPosition();
		const glm::vec3 worldCenter = getWorldCenterOfMass();
		float totalVolume = 0.0f;
		const std::vector<BoxMassData> boxes = getBoxMassData(node, totalVolume);

		glm::mat3 inertia(0.0f);
		if (totalVolume > 0.0f)
		{
			for (const BoxMassData& box : boxes)
			{
				const float boxMass = material.mass * box.volume / totalVolume;
				const glm::vec3 dimensions = glm::max(box.size, glm::vec3(1e-4f));
				const glm::vec3 principalInertia(
					boxMass * (dimensions.y * dimensions.y + dimensions.z * dimensions.z) / 12.0f,
					boxMass * (dimensions.x * dimensions.x + dimensions.z * dimensions.z) / 12.0f,
					boxMass * (dimensions.x * dimensions.x + dimensions.y * dimensions.y) / 12.0f
				);
				inertia += box.rotation * diagonalMatrix(principalInertia) * glm::transpose(box.rotation);
				inertia += parallelAxisTensor(boxMass, box.center - (worldCenter - origin));
			}
		}
		else
		{
			float sphereRadius = radius;
			for (Component* component : node->getComponents())
			{
				if (auto* sphere = dynamic_cast<SphereCollider*>(component))
				{
					sphereRadius = sphere->radius * glm::max(glm::abs(transform.getScale().x),
						glm::max(glm::abs(transform.getScale().y), glm::abs(transform.getScale().z)));
					break;
				}
			}
			const float sphereInertia = 0.4f * material.mass * glm::max(sphereRadius * sphereRadius, 1e-8f);
			inertia = diagonalMatrix(glm::vec3(sphereInertia));
		}

		const float determinant = glm::determinant(inertia);
		if (!std::isfinite(determinant) || determinant <= 1e-12f)
			return glm::mat3(0.0f);
		return glm::inverse(inertia);
	}

	float RigidBody::getEffectiveInverseMass(glm::vec3 pos, glm::vec3 direction)
	{
		const glm::vec3 offset = pos - getWorldCenterOfMass();
		const glm::vec3 angularDirection = glm::cross(offset, direction);
		return getInverseMass()
			+ glm::dot(angularDirection, getInverseInertiaWorld() * angularDirection);
	}

	PhysicMaterial& RigidBody::Material()
	{
		return material;
	}

	RigidBody::RigidBody() : velocity(0.0f), angularVelocity(0.0f), radius(1.0f), fixRotation(false)
	{
		this->addProp(new FloatVecProp(glm::value_ptr(velocity), 3), "Velocity");
		this->addProp(new FloatVecProp(glm::value_ptr(angularVelocity), 3), "Angular velocity");
		this->addProp(new BoolProp(&fixRotation), "Fix rotation");
		this->addProp(new FloatProp(&this->material.mass), "Mass");
		this->addProp(new FloatProp(&this->material.bouncines), "Bouncines");
		this->addProp(new FloatProp(&this->material.friction), "Friction");
		objectLocalGravity = glm::vec3(0.0f);
		useObjectLocalGravity = false;
	}

	void RigidBody::onCollision(const Collision& coll)
	{
		if (!coll.collider || !coll.collidedWith || coll.depth < 0.0f)
			return;

		GameNode* node = getParent();
		GameNode* colliderNode = coll.collider->getParent();
		GameNode* otherNode = coll.collidedWith->getParent();
		if (!node || node != colliderNode || !otherNode || node == otherNode)
			return;

		std::vector<RigidBody*> otherBodies = otherNode->findComponentsByType<RigidBody>();
		RigidBody* otherBody = otherBodies.empty() ? nullptr : otherBodies.front();
		if (!claimCollisionContact(coll))
			return;

		glm::vec3 normal = glm::normalize(coll.normal);
		if (!std::isfinite(normal.x) || !std::isfinite(normal.y) || !std::isfinite(normal.z)
			|| glm::dot(normal, normal) < 0.5f)
			return;

		glm::vec3 relativeVelocity = getVelocityAtPos(coll.pos)
			- (otherBody ? otherBody->getVelocityAtPos(coll.pos) : glm::vec3(0.0f));
		const float normalVelocity = glm::dot(relativeVelocity, normal);
		float normalImpulse = 0.0f;
		if (normalVelocity < 0.0f)
		{
			const float otherInverseMass = otherBody ? otherBody->getEffectiveInverseMass(coll.pos, normal) : 0.0f;
			const float denominator = getEffectiveInverseMass(coll.pos, normal) + otherInverseMass;
			if (denominator > 1e-8f)
			{
				const float restitution = otherBody
					? glm::max(0.0f, (material.bouncines + otherBody->material.bouncines) * 0.5f)
					: glm::max(0.0f, material.bouncines);
				normalImpulse = -(1.0f + restitution) * normalVelocity / denominator;
				const glm::vec3 impulse = normal * normalImpulse;
				applyImpulseAtPos(coll.pos, impulse);
				if (otherBody)
					otherBody->applyImpulseAtPos(coll.pos, -impulse);

				relativeVelocity = getVelocityAtPos(coll.pos)
					- (otherBody ? otherBody->getVelocityAtPos(coll.pos) : glm::vec3(0.0f));
				const glm::vec3 tangentVelocity = relativeVelocity - normal * glm::dot(relativeVelocity, normal);
				const float tangentSpeed = glm::length(tangentVelocity);
				if (tangentSpeed > 1e-6f)
				{
					const glm::vec3 tangent = tangentVelocity / tangentSpeed;
					const float tangentDenominator = getEffectiveInverseMass(coll.pos, tangent)
						+ (otherBody ? otherBody->getEffectiveInverseMass(coll.pos, tangent) : 0.0f);
					if (tangentDenominator > 1e-8f)
					{
						float frictionImpulse = -glm::dot(relativeVelocity, tangent) / tangentDenominator;
						const float frictionA = 1.0f - std::exp(-glm::max(0.0f, material.friction));
						const float frictionB = otherBody
							? 1.0f - std::exp(-glm::max(0.0f, otherBody->material.friction))
							: frictionA;
						const float friction = std::sqrt(frictionA * frictionB);
						frictionImpulse = glm::clamp(frictionImpulse, -friction * normalImpulse, friction * normalImpulse);
						const glm::vec3 impulse = tangent * frictionImpulse;
						applyImpulseAtPos(coll.pos, impulse);
						if (otherBody)
							otherBody->applyImpulseAtPos(coll.pos, -impulse);
					}
				}
			}
		}

		const float inverseMass = getInverseMass();
		const float otherInverseMass = otherBody ? otherBody->getInverseMass() : 0.0f;
		const float inverseMassSum = inverseMass + otherInverseMass;
		if (inverseMassSum > 0.0f)
		{
			const float correction = glm::max(coll.depth - 0.002f, 0.0f) * 0.8f / inverseMassSum;
			if (auto* bodyNode = getParentOfType<GameNode3D>())
				bodyNode->getRelativeTransform().translate(normal * correction * inverseMass);
			if (otherBody)
				if (auto* otherNode3D = otherBody->getParentOfType<GameNode3D>())
					otherNode3D->getRelativeTransform().translate(-normal * correction * otherInverseMass);
		}
	}
	glm::vec3 RigidBody::globalGravityAcceleration = -glm::vec3(0.0f, 0.005f, 0.0f);
}