#include "Scene/Scene.hpp"

#include "Graphics/Renderer/ForwardRenderer.hpp"
#include "Utils/Timer.hpp"

void Scene::Init(RenderBackend& renderBackend)
{
	m_RootNode = std::make_unique<SceneNode>("SceneRoot");
	m_LightingManager = std::make_unique<LightingManager>();
	m_LightingManager->Init(renderBackend);
	m_IsInitialized = true;
}

bool Scene::LoadModel(RenderBackend& renderBackend, const char* relativeModelPath)
{
	ENGINE_ASSERT(m_IsInitialized);

	if (relativeModelPath == nullptr)
	{
		LOG_ERROR("Could not load model, path is NULL.");
		return false;
	}

	std::shared_ptr<Model> model = std::make_unique<Model>(relativeModelPath);
	if (model->LoadFromFile(renderBackend, *this, relativeModelPath))
	{
		m_Models.push_back(model);

		LOG_INFO("Scene \"{}\" : ", relativeModelPath);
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
		model->Animate(0, (float)Timer::GetTime());
	}
	CPUTimer::Stop("Scene::Update::Animate()");

	CPUTimer::Start("Scene::Update m_RootNode->Update");
	m_RootNode->Update(deltaTimeMs);
	CPUTimer::Stop("Scene::Update m_RootNode->Update");


	for (std::shared_ptr<LightComponent>& lightComponent : m_LightComponents)
	{
		lightComponent->Update(deltaTimeMs);
	}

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

	for (std::shared_ptr<MeshComponent>& meshComponent : m_MeshComponents)
	{
		meshComponent->Draw(renderBackend,cmdBuffer, forwardRenderer, descriptorSetsIdPairs);
	}
	
	CPUTimer::Stop("Scene::Draw()");
}

void Scene::AddMesh(std::shared_ptr<MeshComponent>& mesh)
{
	return m_MeshComponents.push_back(mesh);
}

std::shared_ptr<SceneNode> Scene::AddPointLight(glm::vec3 position, glm::vec3 color, float radius)
{
	int index = m_LightingManager->AddPointLight();
	Light* pPointLight = m_LightingManager->GetLight(index);
	std::shared_ptr<SceneNode> node = nullptr;

	if (pPointLight != nullptr)
	{
		pPointLight->color = color;
		pPointLight->position = position;
		pPointLight->radius = radius;
		node = CreateLightNode("Point Light #" + std::to_string(m_LightingManager->GetPointLightsCount()), pPointLight);
	}

	m_RootNode->AddChild(node);

	return node;
}

std::shared_ptr<SceneNode> Scene::AddSpotLight(glm::vec3 position, glm::vec3 color, glm::vec3 direction, float innerConeCosAngle, float outerConeCosAngle)
{
	int index = m_LightingManager->AddSpotLight();
	Light* pSpotLight = m_LightingManager->GetLight(index);
	std::shared_ptr<SceneNode> node = nullptr;

	if (pSpotLight != nullptr)
	{
		pSpotLight->color = color;
		pSpotLight->position = position;
		pSpotLight->direction = direction;
		pSpotLight->innerConeAngle = innerConeCosAngle;
		pSpotLight->outerConeAngle = outerConeCosAngle;
		node = CreateLightNode("Spot Light #" + std::to_string(m_LightingManager->GetSpotLightsCount()), pSpotLight);
	}

	m_RootNode->AddChild(node);

	return node;
}

std::shared_ptr<SceneNode> Scene::AddDirectionalLight(glm::vec3 color, glm::vec3 direction)
{
	int index = m_LightingManager->AddDirectionalLight();
	Light* pDirectionalLight = m_LightingManager->GetLight(index);
	std::shared_ptr<SceneNode> node = nullptr;

	if (pDirectionalLight != nullptr)
	{
		pDirectionalLight->color = color;
		pDirectionalLight->direction = direction;
		node = CreateLightNode("Directional Light #" + std::to_string(m_LightingManager->GetDirectionalLightsCount()), pDirectionalLight);
	}

	m_RootNode->AddChild(node);

	return node;
}

std::vector<std::shared_ptr<Model>>& Scene::GetModels()
{
	return m_Models;
}

LightingManager* Scene::GetLightingManager()
{
	return m_LightingManager.get();
}

std::shared_ptr<SceneNode>& Scene::GetRootNode()
{
	return m_RootNode;
}

void Scene::AddNode(std::shared_ptr<SceneNode> node)
{
	m_Nodes.push_back(node);
}

std::shared_ptr<SceneNode> Scene::CreateLightNode(std::string name, Light* light)
{
	std::shared_ptr<SceneNode> node = std::make_shared<SceneNode>(name);
	std::shared_ptr<LightComponent>& lightComponent = m_LightComponents.emplace_back(std::make_shared<LightComponent>(light, node.get()));

	node->SetLocalTranslation(lightComponent->GetLight()->position);

	if (lightComponent->GetLight()->type == LIGHT_TYPE_SPOTLIGHT || lightComponent->GetLight()->type == LIGHT_TYPE_DIRECTIONAL)
	{
		node->SetLocalRotation(glm::vec4(lightComponent->GetLight()->direction, 0.0f));
	}

	return node;
}
