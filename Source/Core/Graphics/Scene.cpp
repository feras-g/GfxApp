#include "Scene.hpp"

#include <Core/Graphics/Renderers/ForwardRenderer.hpp>
#include <Core/Util/Timer.h>

void Scene::Init(RenderBackend& renderBackend)
{
	m_RootNode = std::make_unique<SceneNode>("SceneRoot");
	m_LightingManager = std::make_unique<LightingManager>();
	m_LightingManager->Init(renderBackend);
	m_IsInitialized = true;
}

bool Scene::AddModel(RenderBackend& renderBackend, const char* modelPath)
{
	ENGINE_ASSERT(m_IsInitialized);

	if (modelPath == nullptr)
	{
		LOG_ERROR("Could not load model, path is NULL.");
		return false;
	}

	std::shared_ptr<Model> model = std::make_unique<Model>(modelPath);
	if (model->LoadFromFile(renderBackend, *this, modelPath))
	{
		m_Models.push_back(model);

		LOG_INFO("Scene \"{}\" : ", modelPath);
		LOG_INFO("{} nodes", m_Nodes.size());

		return true;
	}

	return false;
}

void Scene::Update(float deltaTimeMs)
{
	CPUTimer::Start("Scene::Update()");

	CPUTimer::Start("Scene::Update::Animate()");
	for (std::shared_ptr<Model>& model : m_Models)
	{
		model->Animate(0, Timer::GetTime());
	}
	CPUTimer::Stop("Scene::Update::Animate()");

	CPUTimer::Start("Scene::Update m_RootNode->Update");
	m_RootNode->Update(deltaTimeMs);
	CPUTimer::Stop("Scene::Update m_RootNode->Update");

	m_LightingManager->Update();
	CPUTimer::Stop("Scene::Update()");
}

void Scene::Draw(RenderBackend& renderBackend, CommandBuffer& cmdBuffer, DescriptorSet& frameDescriptorSet, const ForwardRenderer& forwardRenderer)
{
	CPUTimer::Start("Scene::Draw()");
	const GraphicsPipeline& staticMeshGraphicsPipeline = forwardRenderer.GetStaticMeshGraphicsPipeline();
	const GraphicsPipeline& skinnedMeshGraphicsPipeline = forwardRenderer.GetSkinnedMeshGraphicsPipeline();

	std::array<std::pair<uint32_t, DescriptorSet>, 2> descriptorSetsIdPairs
	{
		{
			{ 0, frameDescriptorSet },
			{ 2, m_LightingManager->GetDescriptorSet() }
		}
	};

	for (std::shared_ptr<SceneNode> sceneNode : m_Nodes)
	{
		if (sceneNode->GetNodeType() == SceneNodeType::MESH)
		{
			std::static_pointer_cast<MeshNode>(sceneNode)->Draw(renderBackend, cmdBuffer, forwardRenderer, descriptorSetsIdPairs);
		}

		for (std::shared_ptr<SceneNode> child : sceneNode->GetChildren())
		{
			if (child->GetNodeType() == SceneNodeType::MESH)
			{
				std::static_pointer_cast<MeshNode>(child)->Draw(renderBackend, cmdBuffer, forwardRenderer, descriptorSetsIdPairs);
			}
		}
	}
	
	CPUTimer::Stop("Scene::Draw()");
}

void Scene::AddPointLight(glm::vec3 position, glm::vec3 color, float radius)
{
	int index = m_LightingManager->AddPointLight();

	Light* pPointLight = m_LightingManager->GetLight(index);

	if (pPointLight != nullptr)
	{
		pPointLight->color = color;
		pPointLight->position = position;
		pPointLight->radius = radius;
		m_RootNode->AddChild(std::make_shared<LightNode>(pPointLight, "PointLight #" + std::to_string(m_LightingManager->GetLightsCount())));
	}
}

void Scene::AddSpotLight(glm::vec3 position, glm::vec3 color, glm::vec3 direction, float innerConeCosAngle, float outerConeCosAngle)
{
	int index = m_LightingManager->AddSpotLight();

	Light* pSpotLight = m_LightingManager->GetLight(index);

	if (pSpotLight != nullptr)
	{
		pSpotLight->color = color;
		pSpotLight->position = position;
		pSpotLight->direction = direction;
		pSpotLight->innerConeAngle = innerConeCosAngle;
		pSpotLight->outerConeAngle = outerConeCosAngle;
		m_RootNode->AddChild(std::make_shared<LightNode>(pSpotLight, "SpotLight #" + std::to_string(m_LightingManager->GetLightsCount())));
	}
}

void Scene::AddDirectionalLight(glm::vec3 color, glm::vec3 direction)
{
	static int maxDirLightCount = 1;
	static int dirLightCount = 0;

	if (dirLightCount == 0)
	{
		int index = m_LightingManager->AddDirectionalLight();

		Light* pDirectionalLight = m_LightingManager->GetLight(index);

		if (pDirectionalLight != nullptr)
		{
			pDirectionalLight->color = color;
			pDirectionalLight->direction = direction;
			m_RootNode->AddChild(std::make_shared<LightNode>(pDirectionalLight, "DirectionalLight" + std::to_string(m_LightingManager->GetLightsCount())));
		}

		dirLightCount++;
	}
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

void Scene::AddNode(std::shared_ptr<SceneNode> node)
{
	m_Nodes.push_back(node);
}

std::shared_ptr<SceneNode> Scene::GetNode(size_t nodeIndex) const
{
	return m_Nodes[nodeIndex];
}
