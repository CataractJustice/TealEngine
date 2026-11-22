#include "GameNodeProp.h"
#include "GameNode/Component.h"

namespace TealEngine
{
	GameNodeProp::GameNodeProp(GameNode** nodePtr)
	{
		propptr = nodePtr;
	}

	Json GameNodeProp::get()
	{
		Json json;
		GameNode* node = valueref<GameNode*>();
		if (!node || !GameNode::isValidNode(node) || !ownerComp)
			return json;

		GameNode* ownerNode = ownerComp->getParent();
		if (!ownerNode)
			return json;

		json["path"] = ownerNode->getRelativeIndexPathTo(node);
		return json;
	}

	void GameNodeProp::set(const Json& json)
	{
		const auto pathIt = json.find("path");
		if (pathIt == json.cend() || !ownerComp)
		{
			valueref<GameNode*>() = nullptr;
			return;
		}

		GameNode* node = ownerComp->getParent();
		if (!node)
		{
			valueref<GameNode*>() = nullptr;
			return;
		}

		const std::vector<int> path = pathIt->get<std::vector<int>>();
		for (int index : path)
		{
			if (!node)
				break;

			if (index == -1)
				node = node->getParent();
			else
				node = node->getChildByIndex(index);
		}

		valueref<GameNode*>() = node;
	}

	bool GameNodeProp::display(const char* label)
	{
		GameNode* node = nullptr;
		if (propptr && GameNode::isValidNode(valueref<GameNode*>()))
			node = valueref<GameNode*>();

		if (node)
		{
			ImGui::Text("%s", node->getName().c_str());
			if (ImGui::IsMouseDoubleClicked(0) && ImGui::IsItemClicked(0))
				GameNode::setSelectedNode(node);
		}
		else
		{
			ImGui::Text("%s %s", "<Drop node here>", label);
		}

		if (ImGui::BeginDragDropTarget())
		{
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("GameNode"))
			{
				valueref<GameNode*>() = *static_cast<GameNode**>(payload->Data);
				return true;
			}
			ImGui::EndDragDropTarget();
		}

		return false;
	}
}
