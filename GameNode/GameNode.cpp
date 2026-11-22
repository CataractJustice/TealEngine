#include "GameNodeGUI.h"
#include "GameNode3D.h"
#include <unordered_set>
#include "Component.h"
#include "libs/imgui/imgui.h"
#include "ComponentFactory.h"
#include "libs/tinyfiledialogs.h"
#include <fstream>
#include "Core.h"
#include "Editor/Actions/NodeCreateAction.h"
#include "Editor/Actions/NodeDeleteAction.h"
#include "Core.h"
#include <algorithm>
#include <stdexcept>
namespace TealEngine {

	namespace
	{
		unsigned int gameNodeUpdateAllDepth = 0;

		class GameNodeUpdateAllScope
		{
		public:
			const bool isOutermost;

			GameNodeUpdateAllScope()
				: isOutermost(gameNodeUpdateAllDepth++ == 0)
			{
			}

			~GameNodeUpdateAllScope()
			{
				gameNodeUpdateAllDepth--;
			}
		};
	}

	std::unordered_set<GameNode*> GameNode::allNodes = std::unordered_set<GameNode*>(8192);
	std::map<std::string, std::set<GameNode*>> GameNode::tagged = std::map<std::string, std::set<GameNode*>>();

	//sets parent of a node, calls GameNode::onParentChange after setting new parent
	void GameNode::setParent(GameNode* parent)
	{
		//solving the case where we for example have the following node hierarchy:
		//A
		//|--B
		//|  |--C
		//|		|--D
		//|--X
		//and we try to move A into the C node (Moving node to one of the child or child of child nodes)
		//
		//There is two possible behaviors that could be expected by a user
		//outcome of the first one is when we move branch leading to C out of the A node and make C A's parent:
		//B
		//|--C
		//	 |--D
		//	 |
		//	 |--A
		//   	|--X
		//	 
		//the second behavior is when we simply make node C A's parent:
		//C
		//|--A
		//|  |--B
		//|  |--X
		//|
		//|--D
		//I will choose the first behaviour 
		GameNode* parentIter = parent;
		while(parentIter) 
		{
			if(parentIter->getParent() == this) 
			{
				this->removeChild(parentIter);
				if(this->getParent()) this->getParent()->addChild(parentIter);
				break;
			}
			parentIter = parentIter->getParent();
		}
		if (this->parent && parent)
			this->parent->removeChild(this);
		this->parent = parent;
		
		if(this->parent)
			this->hierarchyDepth = parent->getHierarchyDepth() + 1;
		else
			hierarchyDepth = 0;

		updateChildrenHierarchyDepths();

		onParentChange();
	}

	const std::string& GameNode::getName() { return name; }
	void GameNode::rename(const std::string& name) { this->name = name; }

	//tag system methods

	//checks if node has given tag added
	bool GameNode::hasTag(const std::string& tag)
	{
		return tags.find(tag) != tags.cend();
	}


	void GameNode::addTag(const std::string& tag)
	{
		if (!hasTag(tag))
		{
			this->tags.insert(tag);
			if (tagged.find(tag) == tagged.end())
				tagged[tag] = std::set<GameNode*>();
			tagged[tag].insert(this);
		}
	}

	void GameNode::removeTag(const std::string& tag)
	{
		if (hasTag(tag)) {
			this->tags.erase(tag);
			tagged[tag].erase(this);
		}
	}

	std::set<GameNode*> GameNode::findNodesByTag(const std::string& tag)
	{
		return tagged[tag];
	}
	//components:

	void GameNode::attachComponent(Component* component) 
	{
		this->components.push_back(component);
		component->attachTo(this);
		component->index = this->components.size() - 1;
		onComponentAdd(component, this);
	}
	void GameNode::attachComponents(const std::initializer_list<Component*>& components)
	{
		for (auto& component : components)
			attachComponent(component);
	}
	void GameNode::detachComponent(Component* component)
	{
		if (!component)
			throw std::invalid_argument("Cannot detach a null component.");
		if (component->getParent() != this)
			throw std::invalid_argument("Component does not belong to this node.");

		onComponentRemove(component, this);
		const auto componentIt = std::find(components.begin(), components.end(), component);
		if (componentIt == components.end())
			throw std::logic_error("Component parent and component list are inconsistent.");

		const int removedIndex = static_cast<int>(componentIt - components.begin());
		components.erase(componentIt);
		for (std::size_t i = static_cast<std::size_t>(removedIndex); i < components.size(); ++i)
			components[i]->index = static_cast<int>(i);
		component->parent = nullptr;
	}

	void GameNode::dettachComponent(Component* component)
	{
		detachComponent(component);
	}

	unsigned short GameNode::getHierarchyDepth() const
	{
		return hierarchyDepth;
	}

	void GameNode::updateChildrenHierarchyDepths()
	{
		for(GameNode* child : this->childNodes) 
		{
			child->hierarchyDepth = this->hierarchyDepth + 1;
			child->updateChildrenHierarchyDepths();
		}
	}

	void GameNode::updateChildrenHierarcyDepths()
	{
		updateChildrenHierarchyDepths();
	}

	GameNode* GameNode::addChild(GameNode* node)
	{
		node->hierarchyIndex = this->childNodes.size();
		node->setParent(this);
		this->childNodes.push_back(node);
		node->refreshProps();
		onChildAdd(node, this);
		return childNodes.back();
	}

	void GameNode::addChilds(const std::initializer_list<GameNode*>& nodes)
	{
		addChildren(nodes);
	}

	void GameNode::addChildren(const std::initializer_list<GameNode*>& nodes)
	{
		for (GameNode* node : nodes)
			addChild(node);
	}

	void GameNode::removeChild(GameNode* node)
	{
		if (!node)
			throw std::invalid_argument("Cannot remove a null child.");
		if (node->getParent() != this)
			throw std::invalid_argument("Child does not belong to this node.");

		const auto childIt = std::find(childNodes.begin(), childNodes.end(), node);
		if (childIt == childNodes.end())
			throw std::logic_error("Parent and child lists are inconsistent.");

		const int removedIndex = static_cast<int>(childIt - childNodes.begin());
		childNodes.erase(childIt);
		for (std::size_t i = static_cast<std::size_t>(removedIndex); i < childNodes.size(); ++i)
			childNodes[i]->hierarchyIndex = static_cast<int>(i);
		onChildRemove(node, this);
		node->hierarchyIndex = -1;
		node->setParent(nullptr);
	}

	std::vector<GameNode*> GameNode::getChildren()
	{
		std::vector<GameNode*> n;
		for (GameNode* node : childNodes)
		{
			n.push_back(node);
		}
		return n;
	}

	std::vector<GameNode*> GameNode::getChilds()
	{
		return getChildren();
	}

	std::vector<GameNode*> GameNode::getAllChilds()
	{
		return getAllChildren();
	}

	std::vector<GameNode*> GameNode::getAllChildren()
	{
		std::vector<GameNode*> n;
		for (GameNode* node : childNodes)
		{
			n.push_back(node);
			std::vector<GameNode*> childChildNodes = node->getAllChildren();
			n.insert(n.end(), childChildNodes.begin(), childChildNodes.end());
		}
		return n;
	}

	std::vector<GameNode*> GameNode::findChildsByName(std::string name)
	{
		return findChildrenByName(name);
	}

	std::vector<GameNode*> GameNode::findChildrenByName(const std::string& name)
	{
		std::vector<GameNode*> res;
		for (GameNode* node : childNodes)
		{
			if (node->name == name)
			{
				res.push_back(node);
			}
		}
		return res;
	}

	GameNode* GameNode::getParent()
	{
		return parent;
	}
	bool GameNode::getActive() const { return active && (!parent || parent->getActive()); }
	//events:
	void GameNode::setActive(bool active) 
	{
		this->active = active;
	}
	void GameNode::onParentChange() 
	{
		for (Component* comp : components)
			comp->onParentChange();
	};
	void GameNode::update()
	{
		const std::vector<Component*> componentsToUpdate = components;
		for (Component* comp : componentsToUpdate)
		{
			if (!Component::isValidComponent(comp) || comp->getParent() != this)
				continue;

			if (comp->isActive())
			{
				if(!comp->isOnAttachCallbackHasBeenCalled()) 
				{
					comp->onAttach();
					comp->cancelOnAttachCallback();
				}

				comp->awakeIfActive();
				if (comp->isActive())
				{
					comp->update();
					if (comp->isActive())
						comp->editorUpdate();
				}
			}
		}

		if (gameNodeUpdateAllDepth == 0)
		{
			for (Component* comp : componentsToUpdate)
				if (Component::isValidComponent(comp) && comp->getParent() == this)
					comp->sleepIfInactive();
		}
	};

	void GameNode::sleepInactiveComponentsRecursive()
	{
		const std::vector<Component*> componentsToCheck = components;
		for (Component* comp : componentsToCheck)
			if (Component::isValidComponent(comp) && comp->getParent() == this)
				comp->sleepIfInactive();

		const std::vector<GameNode*> childNodesToCheck = childNodes;
		for (GameNode* node : childNodesToCheck)
			if (GameNode::isValidNode(node) && node->getParent() == this)
				node->sleepInactiveComponentsRecursive();
	}

	void GameNode::updateAll()
	{
		GameNodeUpdateAllScope updateScope;
		//recursive update all the child nodes
		const std::vector<GameNode*> childNodesToUpdate = childNodes;
		for (GameNode* node : childNodesToUpdate)
		{
			if (GameNode::isValidNode(node) && node->getParent() == this)
				node->updateAll();
		}
		//update this node
		if (getActive())
			this->update();

		if (updateScope.isOutermost)
			sleepInactiveComponentsRecursive();
	}

	void GameNode::editorUpdate() 
	{
		if (!getActive()) return;
		for(Component* component : components) 
		{
			if (component->isActive())
				component->editorUpdate();
		}
	}

	GameNode::GameNode()
	{
		willBeDestroyed = false;
		childNodes = std::vector<GameNode*>();
		components = std::vector<Component*>();
		parent = NULL;
		hierarchyDepth = 0;
		hierarchyIndex = -1;
		allNodes.insert(this);
		active = true;
		id = 0;
		showProperties = false;
		activeMButtonsMask = 0;
	}

	GameNode::~GameNode()
	{
		if(GameNode::selectedNode == this) GameNode::selectedNode = nullptr;
		//removing node from parent child nodes
		if (parent) parent->removeChild(this);
		if(!onDestroyHasBeenCalled)
			if(components.size())
				for (Component* comp : components)
					if (comp->getActive())
						comp->onDestroy();
		onDestroyHasBeenCalled = true;
		//recursive delete all the child nodes
		//using temporal list of nodes cuz node destructor will modify childNodes list
		std::vector<GameNode*> nodes = childNodes;
		if(childNodes.size())
			for (GameNode* node : nodes)
			{
				delete node;
			}
		std::vector<Component*> comps = components;

		if (components.size())
			for (Component* comp : comps)
				delete comp;
				
		allNodes.erase(this);
		idMap.erase(this->getId());
	}

	bool GameNode::isValidNode(GameNode* node)
	{
		return allNodes.find(node) != allNodes.end();
	}

	bool GameNode::isVisibleForPeer() 
	{
		return true;
	}

	void GameNode::onCollision(const Collision& collision, bool eventDown, bool eventUp) 
	{
		if (!getActive()) return;
		for (Component* comp : components) 
		{
			if (comp->isActive())
				comp->onCollision(collision);
		}

		if(eventUp && this->parent)
			this->parent->onCollision(collision, false);

		if(eventDown) 
		{
			for(GameNode* node : childNodes) 
			{
				node->onCollision(collision, true, false);
			}
		}
	}

	void GameNode::GUIRender()
	{
		if (!getActive()) return;
		for (Component* comp : components)
		{
			if (comp->isActive())
				comp->GUIRender();
		}

		for (GameNode* node : childNodes)
		{
			node->GUIRender();
		}
	}

	void GameNode::onClick(unsigned short button)
	{
		if (!getActive()) return;
		for (Component* comp : components)
		{
			if (comp->isActive())
				comp->onClick(button);
		}
	}

	void GameNode::onMouseRelease(unsigned short button)
	{
		if (!getActive()) return;
		for (Component* comp : components)
		{
			if (comp->isActive())
				comp->onMouseRelease(button);
		}
		if(this->activeMButtonsMask & (1 << button)) 
		{
			onClick(button);
		}
	}

	void GameNode::onMousePress(unsigned short button)
	{
		if (!getActive()) return;
		for (Component* comp : components)
		{
			if (comp->isActive())
				comp->onMousePress(button);
		}
		this->activeMButtonsMask |= 1 << button;
	}

	void GameNode::onWindowMouseRelease(unsigned short button)
	{
		if (!getActive()) return;
		for (Component* comp : components)
		{
			if (comp->isActive())
				comp->onWindowMouseRelease(button);
		}

		for (GameNode* node : childNodes)
		{
			node->onWindowMouseRelease(button);
		}
		this->activeMButtonsMask &= ~(1 << button);
	}

	void GameNode::onWindowMousePress(unsigned short button)
	{
		if (!getActive()) return;
		auto componentsTemp = components;
		for (Component* comp : componentsTemp)
		{
			if (comp->isActive())
				comp->onWindowMousePress(button);
		}
		auto childNodesTemp = childNodes;
		for (GameNode* node : childNodesTemp)
		{
			node->onWindowMousePress(button);
		}
	}

	void GameNode::imGuiRender(const std::string& windowName)
	{
		if (!getActive()) return;
		for (Component* comp : components)
		{
			if (comp->isActive())
				comp->imGuiRender(windowName);
		}

		for (GameNode* node : childNodes)
		{
			node->imGuiRender(windowName);
		}
	}

	void GameNode::postProcess(unsigned int unlitColor, unsigned int litColor, unsigned int position, unsigned int normal, unsigned int specular, unsigned int light, FrameBuffer* frameBuffer)
	{
		if (!getActive()) return;
		for (Component* comp : components)
		{
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			if (comp->isActive())
				comp->postProcess(unlitColor, litColor, position, normal, specular, light, frameBuffer);
		}

		for (GameNode* node : childNodes)
		{
			node->postProcess(unlitColor, litColor, position, normal, specular, light, frameBuffer);
		}
	}

	void GameNode::cleanupDestroyed() 
	{
		while(destroyQueue.size()) 
		{
			delete destroyQueue.front();
			destroyQueue.pop();
		}
	}


	void GameNode::displayNodeTree() 
	{
		ImGuiTreeNodeFlags nodeFlags = 
		ImGuiTreeNodeFlags_AllowItemOverlap | 
		ImGuiTreeNodeFlags_OpenOnArrow | 
		ImGuiTreeNodeFlags_OpenOnDoubleClick |
		ImGuiTreeNodeFlags_SpanAvailWidth;
		if(GameNode::getSelectedNode() == this) { nodeFlags |= ImGuiTreeNodeFlags_Selected; }

		std::string nodeLabel = (this->name.length() ? this->name : std::string("unnamed"));
		std::string nodeId = std::to_string((long long)this);

		bool treeOpen = ImGui::TreeNodeEx((nodeLabel + "###" + nodeId).c_str(), nodeFlags);

		if(ImGui::BeginDragDropSource()) 
		{
			ImGui::Text("%s", this->name.c_str());
			GameNode* lvalueThis = this;
			ImGui::SetDragDropPayload("GameNode", &lvalueThis, sizeof(GameNode*));
			ImGui::EndDragDropSource();
		}

		if(ImGui::BeginDragDropTarget()) 
		{
			if(const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GameNode")) 
			{
				GameNode* childNode = *((GameNode**)payload->Data);
				if(childNode != this && childNode->parent != this) 
				{
					this->addChild(childNode);
				}
			}

			if(const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("NodeFilePath")) 
			{
				GameNode* loadedNode = GameNode3D::loadNodeFromJsonFile((char*)payload->Data);
				this->addChild(loadedNode);
			}
			ImGui::EndDragDropTarget();
		}

		if(ImGui::IsItemHovered() && ImGui::IsMouseReleased(0)) 
		{
			GameNode::setSelectedNode(this);
		}
		
		if(ImGui::BeginPopupContextItem()) 
		{
			if(ImGui::MenuItem("Add empty 3D node")) 
			{
				GameNode* newNode = new GameNode3D();
				this->addChild(newNode);
				Core::actionList.pushAction(new NodeCreateAction(newNode));
			}
			if(ImGui::MenuItem("Add empty GUI node")) 
			{
				GameNode* newNode = new GameNodeGUI();
				this->addChild(newNode);
				Core::actionList.pushAction(new NodeCreateAction(newNode));
			}
			if(ImGui::MenuItem("Add empty node")) 
			{
				GameNode* newNode = new GameNode();
				this->addChild(newNode);
				Core::actionList.pushAction(new NodeCreateAction(newNode));
			}
			if(this->getParent()) 
			{
				if(ImGui::MenuItem("Delete this node and its children")) 
				{
					Core::actionList.pushAction(new NodeDeleteAction(this)); 
					this->destroy();
				};
			}
			if(ImGui::MenuItem("Delete all children")) 
			{
				//Core::actionList.pushAction(new NodeDeleteAction(this)); 
				for(auto child : childNodes) 
				{
					child->destroy();
				}
			};
			if(ImGui::MenuItem("Show properties", nullptr, &showProperties)) 
			{
			}
			ImGui::EndPopup();
		}

		if(this->showProperties) 
		{
			ImGui::Begin((this->name + " properties").c_str(), &this->showProperties);
			this->displayProps();
			ImGui::End();
		}
		
		//if (ImGui::IsItemHovered()) ImGui::SetTooltip("Hi");
		
		if(treeOpen)
		{
			ImGui::InputText("name", &this->name);
			ImGui::Checkbox("Active", &active);
			auto childNodesTemp = this->childNodes;
			for(GameNode* node : childNodesTemp) 
			{
				if(node->getParent() == this)
					node->displayNodeTree();
			}
			ImGui::TreePop();
		}
	}

	Json GameNode::toJson() 
	{
		Json json;
		json["name"] = this->name;
		json["type"] = "base";
		std::vector<Json> componentsJson;
		for(Component* comp : components) 
		{
			componentsJson.push_back(comp->toJson());
		}
		json["components"] = componentsJson;

		std::vector<Json> nodesJson;
		for(GameNode* node : childNodes) 
		{
			nodesJson.push_back(node->toJson());
		}
		json["nodes"] = nodesJson;
		return json;
	}

	int GameNode::getId() 
	{
		if(!id) 
		{
			while(idMap.find(++lastId) != idMap.cend());
			idMap[lastId] = this;
			id = lastId;
		}
		return this->id;
	}
	
	void GameNode::setId(int id) 
	{
		GameNode::idMap.erase(this->id);
		auto newIdIt = idMap.find(id);
		if(newIdIt != GameNode::idMap.cend()) 
		{
			return;
		}
		this->id = id;
		GameNode::idMap[id] = this;
	}

	void GameNode::displayProps() 
	{
		std::vector<Component*> deletedComponents;
		for(Component* comp : components) 
		{
			bool componentDeleted = false;
			comp->displayProps(componentDeleted);
			if(componentDeleted) 
			{
				deletedComponents.push_back(comp);
			}
		}
		for(Component* deletedComp : deletedComponents) 
		{
			this->detachComponent(deletedComp);
			delete deletedComp;
		}
	}

	void GameNode::refreshProps() 
	{
		for (Component* comp : components)
		{
				comp->refreshProps();
		}

		for (GameNode* node : childNodes)
		{
			node->refreshProps();
		}
	}

	GameNode* GameNode::getNodeById(int id) 
	{
		auto it = GameNode::idMap.find(id);
		return ((it == GameNode::idMap.cend()) ? nullptr : it->second);
	}

	void GameNode::saveAs(const std::filesystem::path& path) 
	{
		std::ofstream savefile(path);
		savefile << this->toJson();
		savefile.close();
	}

	GameNode* GameNode::nodeFromJson(const Json& json) 
	{
		auto typeIt = json.find("type");
		GameNode* node = nullptr;

		// Check if "type" is found in json, if not assume value of "3d"
		if (typeIt == json.cend() || typeIt->get<std::string>() == "3d") 
		{
			node = new GameNode3D();
		} else if (typeIt->get<std::string>() == "base") 
		{
			node = new GameNode();
		} else if (typeIt->get<std::string>() == "gui") 
		{
			node = new GameNodeGUI();
		} else 
		{
			//if unrecognized assume 3d
			node = new GameNode3D();
		}

		auto componentsIt = json.find("components");
		if (componentsIt != json.cend()) 
		{
			for (const Json& componentJson : *componentsIt) 
			{
				Component* comp = Component::fromJson(componentJson);
				if (comp) {
					node->attachComponent(comp);
				}
			}
		}

		if (json.find("nodes") != json.cend()) 
		{
			const Json& subNodes = json["nodes"];
			for (const Json& subNodeJson : subNodes) {
				GameNode* subNode = nodeFromJson(subNodeJson);
				node->addChild(subNode);
			}
		}

		if (json.find("name") != json.cend()) 
		{
			node->rename(json["name"]);
		}

		if (typeIt == json.cend() || typeIt->get<std::string>() == "3d") 
		{
			GameNode3D* node3D = (GameNode3D*)node;
			node3D->transformProp->set(json["transform"]);
		} 
		else if (typeIt->get<std::string>() == "base") 
		{
		} 
		else if (typeIt->get<std::string>() == "gui") 
		{
			GameNodeGUI* nodeGui = (GameNodeGUI*)node;
			nodeGui->transformProp->set(json["transform"]);
		}
		return node;
	}
	
	GameNode* GameNode::loadNodeFromJsonFile(const std::filesystem::path& path) 
	{
		std::ifstream file(path);
		GameNode* node = GameNode::nodeFromJson(Json::parse(file));
		return node;
	}

	GameNode* GameNode::getChildByIndex(int index) 
	{
		if(index < 0 || index >= static_cast<int>(this->childNodes.size())) return nullptr;
		return this->childNodes[index];
	}
	Component* GameNode::getComponentByIndex(int index) 
	{
		if(index < 0 || index >= static_cast<int>(this->components.size())) return nullptr;
		return this->components[index];
	}
	
	std::vector<int> GameNode::getRelativeIndexPathTo(GameNode* node) 
	{
		if(node == nullptr) return std::vector<int>();
		int depthA = this->getHierarchyDepth();
		int depthB = node->getHierarchyDepth();
		GameNode* itA = this;
		GameNode* itB = node;

		std::vector<int> pathA;
		std::vector<int> pathB;

		if(depthA < depthB) 
		{
			for(int i = depthB - depthA; i; i--) 
			{
				pathB.push_back(itB->getHierarchyIndex());
				itB = itB->getParent();
			}
		}
		else 
		{
			for(int i = depthA - depthB; i; i--) 
			{
				pathA.push_back(-1);
				itA = itA->getParent();
			}
		}

		while(itA && itB && itA != itB) 
		{
			pathA.push_back(-1);
			pathB.push_back(itB->getHierarchyIndex());
			itA = itA->getParent();
			itB = itB->getParent();
		}

		if(itA && itB && itA == itB) 
		{
			for(int i = pathB.size() - 1; i >= 0; i--) 
			{
				pathA.push_back(pathB[i]);
			}
			return pathA;
		}
		return std::vector<int>();
	}
	
	int GameNode::getHierarchyIndex() 
	{
		return this->hierarchyIndex;
	}

	void GameNode::onChildAdd(GameNode* child, GameNode* parent) 
	{
		if(this->parent == nullptr) return;
		this->parent->onChildAdd(child, parent);
		for(Component *c : components) 
		{
			c->onChildAdd(child, parent);
		}
	}

	void GameNode::onChildRemove(GameNode* child, GameNode* parent) 
	{
		if(this->parent == nullptr) return;
		this->parent->onChildRemove(child, parent);
		for(Component *c : components) 
		{
			c->onChildRemove(child, parent);
		}
	}

	void GameNode::onComponentAdd(Component* component, GameNode* parent) 
	{
		if(this->parent == nullptr) return;
		this->parent->onComponentAdd(component, parent);
		for(Component *c : components)
		{
			c->onComponentAdd(component, parent);
		}
	}

	void GameNode::onComponentRemove(Component* component, GameNode* parent) 
	{
		if(this->parent == nullptr) return;
		for(Component *c : components) 
		{
			c->onComponentRemove(component, parent);
		}
		this->parent->onComponentRemove(component, parent);
	}

	void GameNode::setSceneNode(GameNode* node) 
	{
		if(sceneNode == node) return;
		sceneNode = node;
		for(GameNode* child : childNodes) 
		{
			if(child->getSceneNode() == node) continue;
			child->setSceneNode(node);
		}
	}

	void GameNode::refreshGUI() 
	{
		for(GameNode* c : childNodes) 
		{
			c->refreshGUI();
		}
		GameNodeGUI* guin = dynamic_cast<GameNodeGUI*>(this);
		if(guin) 
		{
			guin->guiUpdate();
		}
	}

	void GameNode::destroyMark() 
	{
		willBeDestroyed = true;
		for(GameNode* child : childNodes) child->destroyMark();
	}

	void GameNode::destroy() 
	{
		for(GameNode* child : childNodes) 
		{
			child->destroyMark();
		}
		if(!willBeDestroyed) destroyQueue.emplace(this);
		willBeDestroyed = true;
	}

	std::map<unsigned int, GameNode*> GameNode::idMap = std::map<unsigned int, GameNode*>();
	std::queue<GameNode*> GameNode::destroyQueue = std::queue<GameNode*>();
	unsigned int GameNode::lastId = 1;
	GameNode* GameNode::selectedNode = nullptr;
	GameNode* GameNode::getSelectedNode() { return GameNode::selectedNode;  }
	void GameNode::setSelectedNode(GameNode* node) { GameNode::selectedNode = node; }
}
