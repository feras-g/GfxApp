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

		for (size_t i = 0; i < m_Nodes.size(); i++)
		{
			if (m_Nodes[i]->m_Mesh != nullptr)
			{
				if (m_Nodes[i]->m_Mesh->IsSkinned())
				{
					m_SkinnedMeshNodesIndices.push_back(i);
				}
				else
				{
					m_StaticMeshNodesIndices.push_back(i);
				}
			}
		}

		LOG_INFO("Scene \"{}\" : ", modelPath);
		LOG_INFO("{} nodes", m_Nodes.size());
		LOG_INFO("{} Static mesh nodes", m_StaticMeshNodesIndices.size());
		LOG_INFO("{} Skinned mesh nodes", m_SkinnedMeshNodesIndices.size());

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

	/* Static meshes */
	if (!m_StaticMeshNodesIndices.empty())
	{
		/* Bind once */
		renderBackend.BindPipeline(cmdBuffer, staticMeshGraphicsPipeline);
		renderBackend.BindDescriptorSet(cmdBuffer, 0, staticMeshGraphicsPipeline, frameDescriptorSet);
		renderBackend.BindDescriptorSet(cmdBuffer, 2, staticMeshGraphicsPipeline, m_LightingManager->GetDescriptorSet());
		renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::FILL);

		for (size_t staticMeshNodeIndex : m_StaticMeshNodesIndices)
		{
			m_Nodes[staticMeshNodeIndex]->Draw(renderBackend, cmdBuffer, staticMeshGraphicsPipeline);
		}
	}

	/* Skinned meshes */
	if (!m_SkinnedMeshNodesIndices.empty())
	{
		/* Bind once */
		renderBackend.BindPipeline(cmdBuffer, skinnedMeshGraphicsPipeline);
		renderBackend.BindDescriptorSet(cmdBuffer, 0, skinnedMeshGraphicsPipeline, frameDescriptorSet);
		renderBackend.BindDescriptorSet(cmdBuffer, 2, skinnedMeshGraphicsPipeline, m_LightingManager->GetDescriptorSet());
		renderBackend.SetPolygonMode(cmdBuffer, PolygonMode::FILL);

		for (size_t skinnedMeshNodeIndex : m_SkinnedMeshNodesIndices)
		{
			m_Nodes[skinnedMeshNodeIndex]->Draw(renderBackend, cmdBuffer, skinnedMeshGraphicsPipeline);
		}
	}
	
	CPUTimer::Stop("Scene::Draw()");
}

void Scene::AddPointLight(glm::vec3 position, glm::vec3 color, float radius)
{
	int index = m_LightingManager->AddPointLight();

	Light* pointLight = m_LightingManager->GetLight(index);

	if (pointLight != nullptr)
	{
		pointLight->color = color;
		pointLight->position = position;
		pointLight->radius = radius;
		m_RootNode->AddChild(std::make_shared<SceneNode>(pointLight, "PointLight #" + std::to_string(m_LightingManager->GetLightsCount())));
	}
}

void Scene::AddSpotLight(glm::vec3 position, glm::vec3 color, glm::vec3 direction, float innerConeCosAngle, float outerConeCosAngle)
{
	int index = m_LightingManager->AddSpotLight();

	Light* spotLight = m_LightingManager->GetLight(index);

	if (spotLight != nullptr)
	{
		spotLight->color = color;
		spotLight->position = position;
		spotLight->direction = direction;
		spotLight->innerConeAngle = innerConeCosAngle;
		spotLight->outerConeAngle = outerConeCosAngle;
		m_RootNode->AddChild(std::make_shared<SceneNode>(spotLight, "SpotLight #" + std::to_string(m_LightingManager->GetLightsCount())));
	}
}

void Scene::AddDirectionalLight(glm::vec3 color, glm::vec3 direction)
{
	static int maxDirLightCount = 1;
	static int dirLightCount = 0;

	if (dirLightCount == 0)
	{
		int index = m_LightingManager->AddDirectionalLight();

		Light* directionalLight = m_LightingManager->GetLight(index);

		if (directionalLight != nullptr)
		{
			directionalLight->color = color;
			directionalLight->direction = direction;
			m_RootNode->AddChild(std::make_shared<SceneNode>(directionalLight, "DirectionalLight" + std::to_string(m_LightingManager->GetLightsCount())));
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
