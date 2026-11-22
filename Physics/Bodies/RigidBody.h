#pragma once
#include "GameNode/Component.h"
#include "Physics/PhysicMaterial.h"
#include "Core.h"
#include <glm/glm.hpp>
#include <set>
#include <tuple>
namespace TealEngine 
{
	class RigidBody : public Component
	{
	private:
		glm::vec3 velocity;
		glm::vec3 angularVelocity;
		float radius;
		bool fixRotation;
		
		PhysicMaterial material;
		using CollisionContactKey = std::tuple<std::uint64_t, std::uintptr_t, std::uintptr_t, std::uint32_t, std::uint32_t, std::uint32_t>;
		static std::set<CollisionContactKey> handledCollisionContacts;

		float getInverseMass() const;
		glm::mat3 getInverseInertiaWorld();
		glm::vec3 getWorldCenterOfMass();
		float getEffectiveInverseMass(glm::vec3 pos, glm::vec3 direction);
		static bool claimCollisionContact(const Collision& collision);

	public:

		void setRadius(float r);

		void setFixedRotation(bool fixed);

		void update();

		glm::vec3 getVelocity();

		void addVelocity(glm::vec3 vel);

		enum class ForceMode 
		{
			IMPULSE,
			ACCELERATION
		};

		void addForce(glm::vec3 force, ForceMode mode);

		void addVelocityAtPos(glm::vec3 pos, glm::vec3 vel);
		void applyImpulseAtPos(glm::vec3 pos, glm::vec3 impulse);

		inline void setVelocity(glm::vec3 vel) { this->velocity = vel; };

		glm::vec3 getVelocityAtPos(glm::vec3 pos);

		void setTorque(glm::vec3 torque);

		glm::vec3 getTorque();
		void setAngularVelocity(glm::vec3 angularVelocity);
		glm::vec3 getAngularVelocity() const;

		PhysicMaterial& Material();

		RigidBody();

		void onCollision(const Collision& collision) override;
		static void beginCollisionStep();

		static glm::vec3 globalGravityAcceleration;
		glm::vec3 objectLocalGravity;
		bool useObjectLocalGravity;
	};
}