#include "GameNode/GameNode3D.h"
#include "GameNodeTreeTests.h"
#include "Tests/TestComponents/DeleteOnUpdate.h"
#include "Core.h"
#include "GameNode/SceneNode.h"
#include "Physics/CollisionSolver.h"
#include "Physics/Colliders/BoxCollider.h"
#include "Physics/Bodies/RigidBody.h"
#include "ResourceManagment/ShaderSource.h"
#include <cmath>
#include <vector>
using namespace TealEngine;

namespace
{
	class LifecycleProbe : public Component
	{
	public:
		std::vector<char> events;
		bool deactivateDuringUpdate = false;
		GameNode* nodeToDeactivate = nullptr;

		void onAwake() override
		{
			events.push_back('A');
		}

		void update() override
		{
			events.push_back('U');
			if (deactivateDuringUpdate)
				setActive(false);
			if (nodeToDeactivate)
				nodeToDeactivate->setActive(false);
		}

		void onSleep() override
		{
			events.push_back('S');
		}
	};
}

int GameNodeTreeTests::independentBasicTest() 
{
	GameNode* root = new GameNode();
	GameNode* subNode = new GameNode();
	root->addChild(subNode);
	//Check parent pointers
	assert(subNode->getParent() == root);
	assert(root->getParent() == nullptr);
	//check hierarchy depth values
	assert(root->getHierarchyDepth() == 0);
	assert(subNode->getHierarchyDepth() == 1);
	//detatch sub node from root
	root->removeChild(subNode);
	//sub node now must be a root node with no parents
	assert(subNode->getHierarchyDepth() == 0);
	assert(subNode->getParent() == nullptr);
	//
	assert(GameNode::isValidNode(root) == true);
	assert(GameNode::isValidNode(subNode) == true);
	//re attach sub node
	root->addChild(subNode);
	//this should delete both nodes
	delete root;
	assert(GameNode::isValidNode(root) == false);
	assert(GameNode::isValidNode(subNode) == false);
	return 0;
}
int GameNodeTreeTests::independentSubTreeTest() 
{
//                  root
//                    |
//                 subNode
//  		   	   /	    \
//      subSubNode1         subSubNode2
//
	GameNode* root = new GameNode();
	GameNode* subNode = new GameNode();
	GameNode* subSubNode1 = new GameNode();
	GameNode* subSubNode2 = new GameNode();

	root->addChild(subNode);
	subNode->addChild(subSubNode1);
	subNode->addChild(subSubNode2);
	assert(root->getHierarchyDepth() == 0);
	assert(subNode->getHierarchyDepth() == 1);
	assert(subSubNode1->getHierarchyDepth() == 2);
	assert(subSubNode2->getHierarchyDepth() == 2);
	subNode->removeChild(subSubNode1);
	assert(subSubNode2->getHierarchyIndex() == 0);
	subNode->destroy();
	GameNode::cleanupDestroyed();
	assert(root->getChildren().size() == 0);
	assert(GameNode::isValidNode(subNode) == false);
	assert(GameNode::isValidNode(subSubNode1) == true);
	assert(GameNode::isValidNode(subSubNode2) == false);
	delete root;
	delete subSubNode1;
	return 0;
}

int GameNodeTreeTests::coreTreeTest() 
{
	GameNode* testRoot = new GameNode();
	GameNode* subNode = new GameNode();
	GameNode* subSubNode1 = new GameNode();
	GameNode* subSubNode2 = new GameNode();

	testRoot->addChild(subNode);
	subNode->addChild(subSubNode1);
	subNode->addChild(subSubNode2);
	assert(testRoot->getHierarchyDepth() == 0);
	assert(subNode->getHierarchyDepth() == 1);
	assert(subSubNode1->getHierarchyDepth() == 2);
	assert(subSubNode2->getHierarchyDepth() == 2);
	Core::getRoot()->addChild(testRoot);
	subNode->attachComponent(new DeleteOnUpdate());
	//this should update DeleteOnUpdate component and mark subNode for deletion
	//then it should call GameNode::cleanupDestroyed();
	Core::update();

	assert(testRoot->getChildren().size() == 0);
	assert(GameNode::isValidNode(subNode) == false);
	assert(GameNode::isValidNode(subSubNode1) == false);
	assert(GameNode::isValidNode(subSubNode2) == false);

	testRoot->destroy();
	Core::update();
	assert(GameNode::isValidNode(testRoot) == false);

	return 0;
}

int GameNodeTreeTests::activeLifecycleTest()
{
	{
		GameNode root;
		auto* first = new LifecycleProbe();
		auto* second = new LifecycleProbe();
		root.attachComponents({first, second});
		root.detachComponent(first);
		assert(second->getIndex() == 0);
		root.detachComponent(second);
		delete first;
		delete second;
	}

	{
		GameNode root;
		auto* child = new GameNode();
		auto* component = new LifecycleProbe();
		child->attachComponent(component);
		root.addChild(child);

		root.setActive(false);
		root.updateAll();
		assert(component->events.empty());
		assert(!component->isActive());

		root.setActive(true);
		root.updateAll();
		assert((component->events == std::vector<char>{'A', 'U'}));

		component->deactivateDuringUpdate = true;
		root.updateAll();
		assert((component->events == std::vector<char>{'A', 'U', 'U', 'S'}));
		assert(!component->isActive());
	}

	{
		GameNode root;
		auto* child = new GameNode();
		auto* childComponent = new LifecycleProbe();
		auto* parentComponent = new LifecycleProbe();
		parentComponent->nodeToDeactivate = &root;
		child->attachComponent(childComponent);
		root.attachComponent(parentComponent);
		root.addChild(child);

		root.updateAll();
		assert((childComponent->events == std::vector<char>{'A', 'U', 'S'}));
		assert((parentComponent->events == std::vector<char>{'A', 'U', 'S'}));
		assert(!childComponent->isActive());
	}

	{
		SceneNode scene;
		auto* parent = new GameNode();
		auto* child = new GameNode();
		auto* component = new LifecycleProbe();
		child->attachComponent(component);
		parent->addChild(child);
		scene.addChild(parent);

		scene.update();
		assert((component->events == std::vector<char>{'A', 'U'}));

		parent->setActive(false);
		scene.update();
		assert((component->events == std::vector<char>{'A', 'U', 'S'}));
		assert(!component->isActive());
	}

	return 0;
}

int GameNodeTreeTests::shaderSourceIncludesTest()
{
	const std::string directionLightSource = loadShaderSource("Assets/Shaders/FragDirectionLight.glsl");
	assert(directionLightSource.find("#include") == std::string::npos);
	assert(directionLightSource.find("float calculateDiffuseLighting") != std::string::npos);
	assert(directionLightSource.find("float calculateSpecularLighting") != std::string::npos);

	const std::string deferredVertexSource = loadShaderSource("Assets/Shaders/VertDeferred.glsl");
	assert(deferredVertexSource.find("#include") == std::string::npos);
	assert(deferredVertexSource.find("vec3 decodePackedNormal") != std::string::npos);
	assert(deferredVertexSource.find("vec2 decodePackedUV") != std::string::npos);

	const std::string triplanarVertexSource = loadShaderSource("Assets/Shaders/VertDeferredTriplanar.glsl");
	assert(triplanarVertexSource.find("#include") == std::string::npos);
	assert(triplanarVertexSource.find("vec3 decodePackedPosition") != std::string::npos);
	return 0;
}

int GameNodeTreeTests::boxToBoxCollisionTest()
{
	GameNode3D nodeA;
	GameNode3D nodeB;
	auto* boxA = new BoxCollider();
	auto* boxB = new BoxCollider();
	nodeA.attachComponent(boxA);
	nodeB.attachComponent(boxB);
	nodeB.getRelativeTransform().setPosition(glm::vec3(1.5f, 0.0f, 0.0f));

	auto collisions = CollisionSolver::BoxToBox(boxA, boxB);
	assert(std::abs(collisions.first.depth - 0.5f) < 1e-4f);
	assert(glm::dot(collisions.first.normal, glm::vec3(-1.0f, 0.0f, 0.0f)) > 0.99f);
	assert(glm::dot(collisions.second.normal, -collisions.first.normal) > 0.99f);

	nodeB.getRelativeTransform().setPosition(glm::vec3(2.1f, 0.0f, 0.0f));
	collisions = CollisionSolver::BoxToBox(boxA, boxB);
	assert(collisions.first.depth < 0.0f);

	boxA->from = glm::vec3(-2.0f, -0.25f, -0.25f);
	boxA->to = glm::vec3(2.0f, 0.25f, 0.25f);
	boxB->from = boxA->from;
	boxB->to = boxA->to;
	nodeB.getRelativeTransform().setPosition(glm::vec3(2.0f, 1.5f, 0.0f));
	nodeB.getRelativeTransform().setRotation(-glm::quarter_pi<float>(), glm::vec3(0.0f, 0.0f, 1.0f));
	collisions = CollisionSolver::BoxToBox(boxA, boxB);
	assert(collisions.first.depth < 0.0f);
	return 0;
}

int GameNodeTreeTests::boxMomentOfInertiaTest()
{
	GameNode3D node;
	auto* box = new BoxCollider();
	box->from = glm::vec3(-1.0f, -2.0f, -3.0f);
	box->to = glm::vec3(1.0f, 2.0f, 3.0f);
	auto* body = new RigidBody();
	body->Material().mass = 12.0f;
	node.attachComponents({box, body});

	body->applyImpulseAtPos(glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
	assert(std::abs(body->getVelocity().z + 1.0f / 12.0f) < 1e-5f);
	assert(std::abs(body->getAngularVelocity().y - 1.0f / 40.0f) < 1e-5f);

	node.getRelativeTransform().setRotation(glm::half_pi<float>(), glm::vec3(0.0f, 0.0f, 1.0f));
	body->setVelocity(glm::vec3(0.0f));
	body->setAngularVelocity(glm::vec3(0.0f));
	body->applyImpulseAtPos(glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
	assert(std::abs(body->getAngularVelocity().x + 1.0f / 40.0f) < 1e-5f);

	body->setFixedRotation(true);
	body->setAngularVelocity(glm::vec3(0.0f));
	body->applyImpulseAtPos(glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
	assert(glm::length(body->getAngularVelocity()) == 0.0f);
	return 0;
}

int GameNodeTreeTests::boxCollisionImpulseTest()
{
	GameNode3D nodeA;
	GameNode3D nodeB;
	auto* boxA = new BoxCollider();
	auto* boxB = new BoxCollider();
	auto* bodyA = new RigidBody();
	auto* bodyB = new RigidBody();
	bodyA->Material().bouncines = 0.0f;
	bodyB->Material().bouncines = 0.0f;
	bodyA->Material().friction = 0.0f;
	bodyB->Material().friction = 0.0f;
	bodyA->setVelocity(glm::vec3(1.0f, 0.0f, 0.0f));
	bodyB->setVelocity(glm::vec3(-1.0f, 0.0f, 0.0f));
	nodeA.attachComponents({boxA, bodyA});
	nodeB.attachComponents({boxB, bodyB});
	nodeB.getRelativeTransform().setPosition(glm::vec3(1.5f, 0.0f, 0.0f));

	const auto collisions = CollisionSolver::BoxToBox(boxA, boxB);
	RigidBody::beginCollisionStep();
	bodyA->onCollision(collisions.first);
	bodyB->onCollision(collisions.second);
	assert(std::abs(bodyA->getVelocity().x) < 1e-5f);
	assert(std::abs(bodyB->getVelocity().x) < 1e-5f);

	GameNode3D contactNodeA;
	GameNode3D contactNodeB;
	auto* contactBoxA = new BoxCollider();
	auto* contactBoxB = new BoxCollider();
	auto* contactBodyA = new RigidBody();
	auto* contactBodyB = new RigidBody();
	contactNodeA.attachComponents({contactBoxA, contactBodyA});
	contactNodeB.attachComponents({contactBoxB, contactBodyB});
	contactNodeB.getRelativeTransform().setPosition(glm::vec3(1.9f, 0.0f, 0.0f));

	Collision contactA{};
	contactA.collider = contactBoxA;
	contactA.collidedWith = contactBoxB;
	contactA.pos = glm::vec3(0.0f, 0.0f, 0.0f);
	contactA.normal = glm::vec3(-1.0f, 0.0f, 0.0f);
	contactA.depth = 0.1f;
	contactA.contactId = 1001;
	Collision contactAReverse = contactA;
	contactAReverse.collider = contactBoxB;
	contactAReverse.collidedWith = contactBoxA;
	contactAReverse.normal = -contactA.normal;
	Collision contactB = contactA;
	contactB.pos = glm::vec3(0.0f, 0.0f, 0.5f);
	contactB.contactId = 1002;
	Collision contactBReverse = contactB;
	contactBReverse.collider = contactBoxB;
	contactBReverse.collidedWith = contactBoxA;
	contactBReverse.normal = -contactB.normal;

	RigidBody::beginCollisionStep();
	contactBodyA->onCollision(contactA);
	contactBodyB->onCollision(contactAReverse);
	contactBodyA->onCollision(contactB);
	contactBodyB->onCollision(contactBReverse);
	assert(std::abs(contactNodeA.getRelativeTransform().getPosition().x + 0.0784f) < 1e-4f);
	return 0;
}

void GameNodeTreeTests::run() 
{
	independentBasicTest();
	independentSubTreeTest();
	activeLifecycleTest();
	shaderSourceIncludesTest();
	boxToBoxCollisionTest();
	boxMomentOfInertiaTest();
	boxCollisionImpulseTest();
	coreTreeTest();
}
