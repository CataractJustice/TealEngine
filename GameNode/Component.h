
#pragma once

#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>

#include <glm/glm.hpp>

#include "GameNode/GameNode.h"
#include "ComponentProp.h"
#include "Network/Connection.h"
#include "Kirino/StateColletion.h"

namespace TealEngine
{
	// Forward declarations
	class FrameBuffer;
	class Component;
	class GameNode;

	struct FrustumPlanes
	{
		glm::vec3 nearNormal{};
		float nearD = 0.0f;

		glm::vec3 farNormal{};
		float farD = 0.0f;

		glm::vec3 leftNormal{};
		float leftD = 0.0f;

		glm::vec3 rightNormal{};
		float rightD = 0.0f;

		glm::vec3 upNormal{};
		float upD = 0.0f;

		glm::vec3 bottomNormal{};
		float bottomD = 0.0f;
	};

	struct RenderTexturesCollection
	{
		unsigned int color = 0;
		unsigned int position = 0;
		unsigned int normal = 0;
		unsigned int specular = 0;
		unsigned int unlit = 0;
		unsigned int depth = 0;
		unsigned int transparentPositionAlpha = 0;
		unsigned int transparentNormal = 0;
	};

	class Component
	{
	private:
		friend void GameNode::attachComponent(Component* component);
		friend void GameNode::detachComponent(Component* component);
		friend void GameNode::dettachComponent(Component* component);
		friend class GameNode;
		friend class SceneNode;

		// ----------------------------------------------------
		// Identity and ownership
		// ----------------------------------------------------

		GameNode* parent = nullptr;

		static std::map<int, Component*> idMap;
		static std::set<Component*> allComponents;
		static int lastId;

		int id = 0;
		int index = -1;
		
		std::string name;

		// ----------------------------------------------------
		// Lifecycle state
		// ----------------------------------------------------

		bool active = true;
		bool wasActiveLastUpdate = false;
		bool onAttachCallbackHasBeenCalled = false;
		bool postConstructorDone = false;

		void attachTo(GameNode* node);
		void awakeIfActive();
		void sleepIfInactive();

	protected:

		// ----------------------------------------------------
		// Serializable properties
		// Component owns all registered properties.
		// ----------------------------------------------------

		std::unordered_map<std::string, std::unique_ptr<IProp>> props;

	public:

		// ----------------------------------------------------
		// Construction and destruction
		// ----------------------------------------------------

		Component();
		virtual ~Component();

		// ----------------------------------------------------
		// Identity
		// ----------------------------------------------------

		int getId() const noexcept;
		void setId(int id);

		int getIndex() const noexcept
		{
			return index;
		}

		static Component* getComponentById(int id);

		static bool isValidComponent(Component* component);

		// ----------------------------------------------------
		// Parent
		// ----------------------------------------------------

		GameNode* getParent() noexcept;

		const GameNode* getParentConst() const noexcept;

		template<typename T>
		T* getParentOfType()
		{
			return dynamic_cast<T*>(parent);
		}

		template<typename T>
		const T* getParentOfTypeConst() const
		{
			return dynamic_cast<const T*>(parent);
		}

		// ----------------------------------------------------
		// Name
		// ----------------------------------------------------

		void rename(const std::string& name);

		const std::string& getName() const noexcept
		{
			return name;
		}

		// ----------------------------------------------------
		// Active state
		// ----------------------------------------------------

		bool isActive() const;

		bool getActive() const noexcept
		{
			return active;
		}

		void setActive(bool value) noexcept
		{
			active = value;
		}

		// ----------------------------------------------------
		// Lifecycle callbacks
		// ----------------------------------------------------

		// Called every frame while in edit mode.
		virtual void editorUpdate();

		// Called every frame.
		virtual void update();

		// Called when the parent node changes its parent.
		virtual void onParentChange();

		// Called after the component has been attached.
		virtual void onAttach();

		// Called before the component is destroyed.
		virtual void onDestroy();

		// Called when the component becomes inactive.
		virtual void onSleep();

		// Called when the component becomes active.
		virtual void onAwake();

		// ----------------------------------------------------
		// Rendering callbacks
		// ----------------------------------------------------

		// Called after the 3D renderer.
		virtual void GUIRender();

		virtual void imGuiRender(const std::string& windowName);

		virtual void postProcess(
			unsigned int unlitColor,
			unsigned int litColor,
			unsigned int position,
			unsigned int normal,
			unsigned int specular,
			unsigned int light,
			FrameBuffer* frameBuffer
		);

		virtual void render(
			Kirino::StateColletion& state,
			const FrustumPlanes& frustum,
			const RenderTexturesCollection& renderTextures
		);

		virtual void shadowRender(
			Kirino::StateColletion& state,
			const FrustumPlanes& frustum,
			const RenderTexturesCollection& renderTextures
		);

		virtual void postRender(
			Kirino::StateColletion& state,
			const FrustumPlanes& frustum,
			const RenderTexturesCollection& renderTextures
		);

		virtual void transparentRender(
			Kirino::StateColletion& state,
			const FrustumPlanes& frustum,
			const RenderTexturesCollection& renderTextures
		);

		// ----------------------------------------------------
		// Collision callbacks
		// ----------------------------------------------------

		virtual void onCollision(const Collision& collision);

		// ----------------------------------------------------
		// Mouse callbacks
		// ----------------------------------------------------

		virtual void onClick(unsigned short button);

		virtual void onWindowMousePress(unsigned short button);

		virtual void onWindowMouseRelease(unsigned short button);

		virtual void onMousePress(unsigned short button);

		virtual void onMouseRelease(unsigned short button);

		// ----------------------------------------------------
		// Keyboard callbacks
		// ----------------------------------------------------

		virtual void onKeyPress(unsigned int key);

		virtual void onKeyRepeat(unsigned int key);

		virtual void onKeyRelease(unsigned int key);

		virtual void onChar(unsigned int unicode);

		// ----------------------------------------------------
		// Hierarchy callbacks
		// ----------------------------------------------------

		virtual void onChildAdd(
			GameNode* node,
			GameNode* parent
		);

		virtual void onChildRemove(
			GameNode* node,
			GameNode* parent
		);

		virtual void onComponentAdd(
			Component* component,
			GameNode* parent
		);

		virtual void onComponentRemove(
			Component* component,
			GameNode* parent
		);

		// ----------------------------------------------------
		// Scene callbacks
		// ----------------------------------------------------

		virtual void onSceneChildAdd(
			GameNode* node,
			GameNode* parent
		);

		virtual void onSceneChildRemove(
			GameNode* node,
			GameNode* parent
		);

		virtual void onSceneComponentAdd(
			Component* component,
			GameNode* parent
		);

		virtual void onSceneComponentRemove(
			Component* component,
			GameNode* parent
		);

		// ----------------------------------------------------
		// Window callbacks
		// ----------------------------------------------------

		virtual void onWindowResize(int width, int height);

		// ----------------------------------------------------
		// Network callbacks
		// ----------------------------------------------------

		virtual void onHostPeerConnect(PeerInfo& peerInfo);

		virtual void onHostPeerDisconnect(PeerInfo& peerInfo);

		virtual void onHostPeerPacket(
			PeerInfo& peerInfo,
			const void* data,
			int size
		);

		virtual void onClientConnect();

		virtual void onClientDisconnect();

		virtual void onClientPacket(
			const void* data,
			int size
		);

		virtual void onClientConnectFail();

		// ----------------------------------------------------
		// Network identity
		// ----------------------------------------------------

		void setNetworkId(NetworkId netId);

		NetworkId getNetworkId() const
		{
			return netId;
		}

		// ----------------------------------------------------
		// Property management
		// ----------------------------------------------------

		virtual bool setProp(const Json& json);

		void storeProp(const Json& json);

		virtual void onPropSet(const std::string& propName);

		void removeProp(const std::string& name);

		void addProp(
			IProp* prop,
			const std::string& label
		);

		void refreshProps();

		virtual void onPropRefresh();

		// ----------------------------------------------------
		// Editor
		// ----------------------------------------------------

		void displayProps(bool& componentDeleted);

		// ----------------------------------------------------
		// Serialization
		// ----------------------------------------------------

		Json toJson();

		static Component* fromJson(const Json& json);

		// ----------------------------------------------------
		// Attach callback state
		// ----------------------------------------------------

		bool isOnAttachCallbackHasBeenCalled() const;

		void cancelOnAttachCallback();

		// ----------------------------------------------------
		// Static base component
		// ----------------------------------------------------

		static Component base;

	private:

		// ----------------------------------------------------
		// Network state
		// ----------------------------------------------------

		NetworkId netId{0, 0};
	};
}
