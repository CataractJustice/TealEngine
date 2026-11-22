
#include "Component.h"

#include "libs/imgui/imgui.h"

#include "ComponentFactory.h"
#include "Core.h"
#include "Editor/Actions/PropSetAction.h"
#include "System/VTable.h"
#include "GameNode/SceneNode.h"

#include <utility>
#include <vector>

namespace TealEngine
{

// ============================================================
// Static members
// ============================================================

std::map<int, Component*> Component::idMap;
std::set<Component*> Component::allComponents;
int Component::lastId = 1;

Component Component::base;


// ============================================================
// Construction and destruction
// ============================================================

Component::Component()
	: parent(nullptr),
	  active(true),
	  wasActiveLastUpdate(false),
	  onAttachCallbackHasBeenCalled(false),
	  postConstructorDone(false),
	  id(lastId++),
	  index(-1),
	  netId{0, 0}
{
	allComponents.insert(this);
	idMap.emplace(id, this);
}

Component::~Component()
{
	// Remove component from global registries.
	allComponents.erase(this);

	auto idIt = idMap.find(id);

	if (idIt != idMap.end() && idIt->second == this)
		idMap.erase(idIt);

	// Detach from parent.
	if (parent)
	{
		GameNode* oldParent = parent;

		oldParent->detachComponent(this);

		parent = nullptr;
	}

	// Properties are automatically destroyed by unique_ptr.

	// Release keyboard focus if necessary.
	if (Input::Keyboard::getFocusedCharInput() == this)
		Input::Keyboard::focusCharInput(nullptr);
}


// ============================================================
// Parent management
// ============================================================

void Component::attachTo(GameNode* node)
{
	if (parent != node)
	{
		if (parent)
			parent->detachComponent(this);

		parent = node;

		if (Core::getEngineState() != Core::EngineState::GAME_STOPPED)
			onAttachCallbackHasBeenCalled = false;
	}

	if (!postConstructorDone)
		postConstructorDone = true;
}

GameNode* Component::getParent() noexcept
{
	return parent;
}

const GameNode* Component::getParentConst() const noexcept
{
	return parent;
}

bool Component::isActive() const
{
	return active && parent && parent->getActive();
}

void Component::awakeIfActive()
{
	if (!wasActiveLastUpdate && isActive())
	{
		wasActiveLastUpdate = true;
		onAwake();
	}
}

void Component::sleepIfInactive()
{
	if (wasActiveLastUpdate && !isActive())
	{
		wasActiveLastUpdate = false;
		onSleep();
	}
}


// ============================================================
// Identity
// ============================================================

int Component::getId() const noexcept
{
	return id;
}

void Component::setId(int newId)
{
	if (id == newId)
		return;

	const int oldId = id;

	auto existingIt = idMap.find(newId);

	// If another component already owns this ID,
	// exchange their IDs.
	if (existingIt != idMap.end() && existingIt->second != this)
	{
		Component* existingComponent = existingIt->second;

		existingComponent->id = oldId;
		idMap[oldId] = existingComponent;
	}
	else
	{
		idMap.erase(oldId);
	}

	id = newId;
	idMap[newId] = this;
}

Component* Component::getComponentById(int componentId)
{
	auto it = idMap.find(componentId);

	if (it == idMap.end())
		return nullptr;

	return it->second;
}

bool Component::isValidComponent(Component* component)
{
	if (!component)
		return false;

	return allComponents.find(component) != allComponents.end();
}


// ============================================================
// Name
// ============================================================

void Component::rename(const std::string& newName)
{
	name = newName;
}

// ============================================================
// Network identity
// ============================================================

void Component::setNetworkId(NetworkId newNetId)
{
	if (netId[0] == newNetId[0] &&
		netId[1] == newNetId[1])
	{
		return;
	}

	if (parent && parent->getSceneNode())
	{
		auto* scene = static_cast<SceneNode*>(
			parent->getSceneNode()
		);

		scene->updateComponentNetworkId(
			netId,
			newNetId,
			this
		);
	}

	netId = newNetId;
}


// ============================================================
// Lifecycle callbacks
// ============================================================

void Component::editorUpdate() {}

void Component::update() {}

void Component::onParentChange() {}

void Component::onAttach() {}

void Component::onDestroy() {}

void Component::onSleep() {}

void Component::onAwake() {}


// ============================================================
// Rendering callbacks
// ============================================================

void Component::GUIRender() {}

void Component::imGuiRender(const std::string& windowName) {}

void Component::postProcess(
	unsigned int unlitColor,
	unsigned int litColor,
	unsigned int position,
	unsigned int normal,
	unsigned int specular,
	unsigned int light,
	FrameBuffer* frameBuffer)
{
}

void Component::render(
	Kirino::StateColletion& state,
	const FrustumPlanes& frustum,
	const RenderTexturesCollection& renderTextures)
{
}

void Component::shadowRender(
	Kirino::StateColletion& state,
	const FrustumPlanes& frustum,
	const RenderTexturesCollection& renderTextures)
{
}

void Component::postRender(
	Kirino::StateColletion& state,
	const FrustumPlanes& frustum,
	const RenderTexturesCollection& renderTextures)
{
}

void Component::transparentRender(
	Kirino::StateColletion& state,
	const FrustumPlanes& frustum,
	const RenderTexturesCollection& renderTextures)
{
}


// ============================================================
// Collision callbacks
// ============================================================

void Component::onCollision(const Collision& collision) {}


// ============================================================
// Mouse callbacks
// ============================================================

void Component::onClick(unsigned short button) {}

void Component::onWindowMousePress(unsigned short button) {}

void Component::onWindowMouseRelease(unsigned short button) {}

void Component::onMousePress(unsigned short button) {}

void Component::onMouseRelease(unsigned short button) {}


// ============================================================
// Keyboard callbacks
// ============================================================

void Component::onKeyPress(unsigned int key) {}

void Component::onKeyRepeat(unsigned int key) {}

void Component::onKeyRelease(unsigned int key) {}

void Component::onChar(unsigned int unicode) {}


// ============================================================
// Hierarchy callbacks
// ============================================================

void Component::onChildAdd(
	GameNode* node,
	GameNode* parent)
{
}

void Component::onChildRemove(
	GameNode* node,
	GameNode* parent)
{
}

void Component::onComponentAdd(
	Component* component,
	GameNode* parent)
{
}

void Component::onComponentRemove(
	Component* component,
	GameNode* parent)
{
}


// ============================================================
// Scene callbacks
// ============================================================

void Component::onSceneChildAdd(
	GameNode* node,
	GameNode* parent)
{
}

void Component::onSceneChildRemove(
	GameNode* node,
	GameNode* parent)
{
}

void Component::onSceneComponentAdd(
	Component* component,
	GameNode* parent)
{
}

void Component::onSceneComponentRemove(
	Component* component,
	GameNode* parent)
{
}


// ============================================================
// Window callbacks
// ============================================================

void Component::onWindowResize(int width, int height) {}


// ============================================================
// Networking callbacks
// ============================================================

void Component::onHostPeerConnect(PeerInfo& peerInfo) {}

void Component::onHostPeerDisconnect(PeerInfo& peerInfo) {}

void Component::onHostPeerPacket(
	PeerInfo& peerInfo,
	const void* data,
	int size)
{
}

void Component::onClientConnect() {}

void Component::onClientDisconnect() {}

void Component::onClientPacket(
	const void* data,
	int size)
{
}

void Component::onClientConnectFail() {}


// ============================================================
// Property management
// ============================================================

bool Component::setProp(const Json& json)
{
	if (!json.is_object())
		return false;

	auto nameIt = json.find("name");
	auto valueIt = json.find("value");

	if (nameIt == json.end() || valueIt == json.end())
		return false;

	if (!nameIt->is_string())
		return false;

	const std::string propName =
		nameIt->get<std::string>();

	auto propIt = props.find(propName);

	if (propIt == props.end() || !propIt->second)
		return false;

	propIt->second->set(*valueIt);

	onPropSet(propName);

	return true;
}

void Component::storeProp(const Json& json)
{
	if (!json.is_object())
		return;

	auto nameIt = json.find("name");
	auto valueIt = json.find("value");

	if (nameIt == json.end() || valueIt == json.end())
		return;

	if (!nameIt->is_string())
		return;

	const std::string propName =
		nameIt->get<std::string>();

	auto propIt = props.find(propName);

	if (propIt == props.end() || !propIt->second)
		return;

	propIt->second->storeJson(*valueIt);
}

void Component::addProp(
	IProp* prop,
	const std::string& label)
{
	if (!prop)
		return;

	prop->setparentComponent(this);

	props.insert_or_assign(
		label,
		std::unique_ptr<IProp>(prop)
	);
}

void Component::removeProp(const std::string& propName)
{
	props.erase(propName);
}

void Component::refreshProps()
{
	for (auto& [name, prop] : props)
	{
		if (prop)
			prop->refresh();
	}

	onPropRefresh();
}

void Component::onPropSet(const std::string& propName) {}

void Component::onPropRefresh() {}


// ============================================================
// Property editor
// ============================================================

void Component::displayProps(bool& componentDeleted)
{
	std::string displayName = name;

	if (displayName.empty())
		displayName = "Unnamed";

	const std::string componentId =
		std::to_string(static_cast<long long>(
			reinterpret_cast<uintptr_t>(this)
		));

	const std::string headerLabel =
		displayName + "###" + componentId;

	std::vector<std::string> modifiedProps;

	if (!ImGui::CollapsingHeader(headerLabel.c_str()))
		return;

	// --------------------------------------------------------
	// Drag and drop
	// --------------------------------------------------------

	if (ImGui::BeginDragDropSource())
	{
		ImGui::Text("%s", displayName.c_str());

		Component* component = this;

		ImGui::SetDragDropPayload(
			"ComponentInstance",
			&component,
			sizeof(Component*)
		);

		ImGui::EndDragDropSource();
	}

	// --------------------------------------------------------
	// Network ID editor
	// --------------------------------------------------------

	const bool handlesNetworking =
		isMethodOverriden(
			Component::base,
			this,
			&Component::onClientPacket
		) ||
		isMethodOverriden(
			Component::base,
			this,
			&Component::onHostPeerPacket
		);

	if (handlesNetworking)
	{
		const std::string comboLabel =
			"Network id label##" + std::to_string(id);

		const std::vector<std::string>& labels =
			Core::networkDictionary.getLabels();

		const bool validNetId =
			netId[0] >= 0 &&
			static_cast<size_t>(netId[0]) < labels.size() &&
			netId[1] == 0;

		const char* preview = validNetId
			? labels[static_cast<size_t>(netId[0])].c_str()
			: "[Code Generated]";

		if (ImGui::BeginCombo(comboLabel.c_str(), preview))
		{
			for (size_t i = 0; i < labels.size(); ++i)
			{
				const bool selected =
					validNetId &&
					static_cast<size_t>(netId[0]) == i;

				if (ImGui::Selectable(
					labels[i].c_str(),
					selected))
				{
					setNetworkId({
						static_cast<long long>(i),
						0
					});
				}
			}

			ImGui::EndCombo();
		}
	}

	// --------------------------------------------------------
	// Context menu
	// --------------------------------------------------------

	if (ImGui::BeginPopupContextItem())
	{
		if (ImGui::MenuItem("Delete component"))
			componentDeleted = true;

		ImGui::EndPopup();
	}

	// --------------------------------------------------------
	// Properties
	// --------------------------------------------------------

	for (auto& [propName, prop] : props)
	{
		if (!prop)
			continue;

		const std::string propertyLabel =
			propName + "##" + componentId;

		if (prop->display(propertyLabel.c_str()))
			modifiedProps.push_back(propName);
	}

	// --------------------------------------------------------
	// Property callbacks
	// --------------------------------------------------------

	for (const std::string& propName : modifiedProps)
		onPropSet(propName);
}


// ============================================================
// Serialization
// ============================================================

Json Component::toJson()
{
	Json json;

	// Preserve existing serialization behavior.
	json["class"] = name;

	const auto& labels =
		Core::networkDictionary.getLabels();

	const bool validNetId =
		netId[0] >= 0 &&
		static_cast<size_t>(netId[0]) < labels.size() &&
		netId[1] == 0;

	if (validNetId)
		json["netid"] = static_cast<int>(netId[0]);

	Json propsJson = Json::array();

	for (const auto& [propName, prop] : props)
	{
		if (!prop)
			continue;

		Json propJson;

		propJson["name"] = propName;
		propJson["value"] = prop->get();

		propsJson.push_back(std::move(propJson));
	}

	json["props"] = std::move(propsJson);

	return json;
}

Component* Component::fromJson(const Json& json)
{
	if (!json.is_object())
		return nullptr;

	auto classIt = json.find("class");

	if (classIt == json.end() || !classIt->is_string())
		return nullptr;

	const std::string componentClass =
		classIt->get<std::string>();

	Component* component =
		ComponentFactory::instanceComponent(componentClass);

	if (!component)
		return nullptr;

	try
	{
		// Network ID
		auto netIdIt = json.find("netid");

		if (netIdIt != json.end() &&
			netIdIt->is_number_integer())
		{
			component->setNetworkId({
				netIdIt->get<int>(),
				0
			});
		}

		// Properties
		auto propsIt = json.find("props");

		if (propsIt != json.end() && propsIt->is_array())
		{
			for (const Json& propJson : *propsIt)
				component->storeProp(propJson);
		}
	}
	catch (...)
	{
		delete component;
		return nullptr;
	}

	return component;
}


// ============================================================
// Attach callback state
// ============================================================

bool Component::isOnAttachCallbackHasBeenCalled() const
{
	return onAttachCallbackHasBeenCalled;
}

void Component::cancelOnAttachCallback()
{
	onAttachCallbackHasBeenCalled = true;
}

}
