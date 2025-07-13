#pragma once

#include <vector>
#include <memory>
#include <span>

#include <Core/Graphics/Model.hpp>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/SceneGraph/SceneNode.hpp>

class Scene
{
public:
	void Init(RenderBackend& renderBackend);
	bool AddModel(RenderBackend& renderBackend, const char* modelPath);

	LightingManager* GetLightingManager();
	std::vector<std::shared_ptr<Model>>& GetModels();
	SceneNode& GetRootNode();
private:
	bool m_isInitialized = false;
	std::vector<std::shared_ptr<Model>> m_Models;
	std::unique_ptr<LightingManager> m_LightingManager;
	std::unique_ptr<SceneNode> m_RootNode;
};