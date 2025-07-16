#include "Scene.hpp"

void Scene::Init(RenderBackend& renderBackend)
{
	m_RootNode = std::make_unique<SceneNode>("ROOT");
	m_LightingManager = std::make_unique<LightingManager>();
	m_LightingManager->Init(renderBackend);
	m_isInitialized = true;
}

bool Scene::AddModel(RenderBackend& renderBackend, const char* modelPath)
{
	ENGINE_ASSERT(m_isInitialized);
	std::shared_ptr<Model> model = std::make_unique<Model>();
	if (model->LoadFromFile(renderBackend, *this, modelPath))
	{
		m_Models.push_back(model);
		
		m_RootNode->AddChild(model->GetRootNode());

		return true;
	}

	return false;
}


std::vector<std::shared_ptr<Model>>& Scene::GetModels()
{
	return m_Models;
}

LightingManager* Scene::GetLightingManager()
{
	return m_LightingManager.get();
}

SceneNode& Scene::GetRootNode()
{
	return *m_RootNode.get();
}
