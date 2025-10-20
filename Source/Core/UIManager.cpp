#include <Core/UIManager.h>

#ifdef _WIN32
    #include <ThirdParty/imgui/backends/imgui_impl_win32.h>
#endif

#ifdef ENGINE_PLATFORM_VULKAN
    #include <Core/Graphics/RenderBackends/Vulkan/VulkanRenderBackend.h>
    #include <ThirdParty/imgui/backends/imgui_impl_vulkan.h>
#endif // ENGINE_PLATFORM_VULKAN

#include <fstream>

#include <Core/Camera/Camera.h>
#include <Core/Graphics/Mesh.h>
#include <Core/Graphics/LightingManager.hpp>
#include <Core/PlatformDefinitions.h>
#include <Core/SceneGraph/SceneNode.hpp>
#include <Core/Window/Input.h>
#include <ThirdParty/ImGuizmo/ImGuizmo.h>
#include <Core/Util/RandomNumberGenerator.hpp>
#include <Core/Graphics/CommandBuffer.hpp>
#include <Core/EngineConfig.hpp>
#include <Core/Graphics/Pipeline.hpp>
#include <Core/Graphics/Scene.hpp>
#include <Core/SceneGraph/LightComponent.hpp>
#include <Core/SceneGraph/MeshComponent.hpp>

constexpr uint32_t MAX_TEXTURE_COUNT = 64;

void UIManager::Init(WindowHandle windowHandle, RenderBackend& renderBackend)
{
    m_pRenderBackend = &renderBackend;
    UI::m_pRenderBackend = &renderBackend;

    ImGui::CreateContext();
#ifdef _WIN32
    ImGui_ImplWin32_Init(windowHandle);
#endif // _WIN32

#ifdef ENGINE_PLATFORM_VULKAN
    const VulkanRenderBackend& vulkanBackend = static_cast<VulkanRenderBackend&>(renderBackend);
    const VulkanContext& vkContext = vulkanBackend.getVulkanContext();

    std::array<VkDescriptorPoolSize, 1> poolSizes =
    {
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 },
    };

    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;

    VkDescriptorPoolCreateInfo descriptorPoolInfo = {};
    descriptorPoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descriptorPoolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    descriptorPoolInfo.maxSets = MAX_TEXTURE_COUNT; // Minimum of 1 required for the font texture
    descriptorPoolInfo.poolSizeCount = (uint32_t)poolSizes.size();
    descriptorPoolInfo.pPoolSizes = poolSizes.data();
    vkCreateDescriptorPool(vkContext.device, &descriptorPoolInfo, nullptr, &descriptorPool);
    renderBackend.pushToDeletionQueue([=]() { vkDestroyDescriptorPool(vkContext.device, descriptorPool, nullptr); });
    ImGui_ImplVulkan_InitInfo imguiVulkanInfo = {};
    imguiVulkanInfo.Instance = vkContext.instance;
    imguiVulkanInfo.PhysicalDevice = vkContext.physicalDevice;
    imguiVulkanInfo.Device = vkContext.device;
    imguiVulkanInfo.QueueFamily = (uint32_t)QueueFamily::QF_GRAPHICS;
    imguiVulkanInfo.Queue = vkContext.queue[imguiVulkanInfo.QueueFamily];
    imguiVulkanInfo.DescriptorPool = descriptorPool;               // See requirements in note above
    imguiVulkanInfo.MinImageCount = vulkanBackend.swapchain->desc.imageCount;                // >= 2
    imguiVulkanInfo.ImageCount = vulkanBackend.swapchain->desc.imageCount;                   // >= MinImageCount
    imguiVulkanInfo.MSAASamples = VK_SAMPLE_COUNT_1_BIT;                  // 0 defaults to VK_SAMPLE_COUNT_1_BIT
    imguiVulkanInfo.UseDynamicRendering = true;
#ifdef IMGUI_IMPL_VULKAN_HAS_DYNAMIC_RENDERING
    VkFormat colorAttachementFormat = ConvertFormat(vulkanBackend.swapchain->desc.format);
    imguiVulkanInfo.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    imguiVulkanInfo.PipelineRenderingCreateInfo.viewMask = 0;
    imguiVulkanInfo.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
    imguiVulkanInfo.PipelineRenderingCreateInfo.pColorAttachmentFormats = &colorAttachementFormat;
#endif

    ImGui_ImplVulkan_Init(&imguiVulkanInfo);
    
    /* Config */
    ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    UI::viewportSize = { renderBackend.swapchain->desc.width, renderBackend.swapchain->desc.height };
#endif // ENGINE_PLATFORM_VULKAN

}

void UIManager::BeginNewFrame()
{
#ifdef ENGINE_PLATFORM_VULKAN
    ImGui_ImplVulkan_NewFrame();
#endif // ENGINE_PLATFORM_VULKAN

#ifdef _WIN32
    ImGui_ImplWin32_NewFrame();
#endif // _WIN32

    ImGui::NewFrame();
}

void UIManager::Render(const CommandBuffer& cmdBuffer)
{
    ImGui::Render();
#ifdef ENGINE_PLATFORM_VULKAN
    VkCommandBuffer vkCmdBuffer = *static_cast<VkCommandBuffer*>(cmdBuffer.GetGfxApiResourcePtr());
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), vkCmdBuffer);
#endif // ENGINE_PLATFORM_VULKAN
}

void UIManager::Cleanup()
{
#ifdef ENGINE_PLATFORM_VULKAN
    ImGui_ImplVulkan_Shutdown();
#endif // ENGINE_PLATFORM_VULKAN

#ifdef _WIN32
    ImGui_ImplWin32_Shutdown();
#endif // _WIN32

    ImGui::DestroyContext();
}

bool UIManager::BeginWindow(const char* name, UIWindowFlags flags)
{
    ImGuiWindowFlags imguiWinFlags = 0;
    if (!!(flags & UIWindowFlags::WF_ALWAYS_FIT_CONTENT))
    {
        imguiWinFlags |= ImGuiWindowFlags_AlwaysAutoResize;
    }
    return ImGui::Begin(name, 0, imguiWinFlags);
}

void UIManager::EndWindow()
{
    ImGui::End();
}

int UIManager::ListBox(const char* name, const char* items[], size_t itemCount)
{
    static int currentSelectedItem = 0;
    ImGui::ListBox(name, &currentSelectedItem, items, (int)itemCount, 4);
    return currentSelectedItem;
}

void UIManager::Image(const Texture& texture, const Sampler& sampler, const char* name, int mipLevel)
{
    if (ImGui::Begin(name))
    {
        if (not m_Textures.contains(texture.GetGfxApiResourceHandle()))
        {
#ifdef ENGINE_PLATFORM_VULKAN
            const VulkanTexture* pVulkanTexture = static_cast<VulkanTexture const*>(m_pRenderBackend->getApiTexture(texture));
            const VulkanRenderBackend* vulkanBackend = static_cast<VulkanRenderBackend*>(m_pRenderBackend);

            VulkanSampler const* vulkanSampler = static_cast<VulkanSampler const*>(m_pRenderBackend->getApiSampler(sampler));

            if (mipLevel > -1)
            {
                m_Textures.insert({ texture.GetGfxApiResourceHandle(), uint64_t(ImGui_ImplVulkan_AddTexture(vulkanSampler->sampler, pVulkanTexture->mipLevelImageView[mipLevel], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)) });
            }
            else
            {
                m_Textures.insert({ texture.GetGfxApiResourceHandle(), uint64_t(ImGui_ImplVulkan_AddTexture(vulkanSampler->sampler, pVulkanTexture->imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)) });
            }
#endif
        }
        ImGui::Image(m_Textures[texture.GetGfxApiResourceHandle()], ImVec2{ (float)texture.desc.width, (float)texture.desc.height });
        ImGui::SameLine();
    }
    ImGui::End();
}

bool UIManager::Button(const char* name)
{
    return ImGui::Button(name);
}

bool UIManager::InputFloat(const char* label, float& x)
{
    return ImGui::InputFloat(label, &x);
}

bool UIManager::InputFloat4(const char* label, float xyzw[4])
{
    return ImGui::InputFloat4(label, xyzw);
}

bool UIManager::InputColorEdit3(const char* label, float xyz[3])
{
    return ImGui::ColorEdit3(label, xyz);
}

bool UIManager::InputFloat3(const char* label, float xyz[3])
{
    return ImGui::InputFloat3(label, xyz);
}

bool UIManager::InputDragFloat(const char* label, float& x, float vspeed, float vmin)
{
    return ImGui::DragFloat(label, &x, vspeed, vmin);
}

bool UIManager::InputDragFloat3(const char* label, float xyz[3], float vspeed, float vmin)
{
    return ImGui::DragFloat3(label, xyz, vspeed, vmin);
}

bool UIManager::InputDragFloat4(const char* label, float xyzw[3], float vspeed, float vmin)
{
    return ImGui::DragFloat4(label, xyzw, vspeed, vmin);
}

bool UIManager::InputDragInt(const char* label, int& x, float vspeed)
{
    return ImGui::DragInt(label, &x, vspeed);
}

bool UIManager::InputDragFloat4x4(const char* label, float mat4x4[16], float increment)
{
    std::string strLabel = label;

    bool isUpdated = false;

    ImGui::Text(label);

    ImGui::PushID(&mat4x4[0]);
    isUpdated |= ImGui::DragFloat4("R0", &mat4x4[0], increment);
    ImGui::PopID();

    ImGui::PushID(&mat4x4[4]);
    isUpdated |= ImGui::DragFloat4("R1", &mat4x4[4], increment);
    ImGui::PopID();

    ImGui::PushID(&mat4x4[8]);
    isUpdated |= ImGui::DragFloat4("R2", &mat4x4[8], increment);
    ImGui::PopID();

    ImGui::PushID(&mat4x4[12]);
    isUpdated |= ImGui::DragFloat4("R3", &mat4x4[12], increment);
    ImGui::PopID();

    return isUpdated;
}


bool UIManager::WantCaptureMouse()
{
    return ImGui::GetIO().WantCaptureMouse;
}

bool UIManager::IsWindowHovered()
{
    return ImGui::IsWindowHovered();
}

bool UIManager::IsItemHovered()
{
    return ImGui::IsItemHovered();
}

glm::vec2 UIManager::GetItemSize()
{
    return { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y };
}

void UIManager::SeparatorText(const char* text)
{
    ImGui::SeparatorText(text);
}

void UIManager::PrintColumMajorMat4x4(float const mat[16], const char* titleCol1, const char* titleCol2, const char* titleCol3, const char* titleCol4)
{
    if (ImGui::BeginTable("##table", 4, ImGuiTableFlags_Borders))
    {
        const float id_width = ImGui::CalcTextSize("ABCDEFGHIJKLMNOPQRSTUVWXYZ").x;

        ImGui::TableSetupColumn(titleCol1, ImGuiTableColumnFlags_WidthFixed, id_width);
        ImGui::TableSetupColumn(titleCol2, ImGuiTableColumnFlags_WidthFixed, id_width);
        ImGui::TableSetupColumn(titleCol3, ImGuiTableColumnFlags_WidthFixed, id_width);
        ImGui::TableSetupColumn(titleCol4, ImGuiTableColumnFlags_WidthFixed, id_width);
        
        ImGui::TableHeadersRow();
        for (int row = 0; row < 4; row++)
        {
            ImGui::TableNextRow();
            for (int column = 0; column < 4; column++)
            {
                static int flatIndex = 0;
                ImGui::TableSetColumnIndex(column);

                float val = mat[column * 4 + row];
                if (val == 0.0f)
                {
                    ImGui::Text("0");
                }
                else
                {
                    ImGui::Text("%.3g", mat[column * 4 + row]);
                }
            }
        }
        ImGui::EndTable();
    }
}

bool UIManager::BeginTabBar(const char* title)
{
   return ImGui::BeginTabBar(title);
}

bool UIManager::BeginTabItem(const char* title)
{
    return ImGui::BeginTabItem(title);
}

void UIManager::EndTabItem()
{
    ImGui::EndTabItem();
}

void UIManager::EndTabBar()
{
    ImGui::EndTabBar();
}

void UIManager::SameLine()
{
    ImGui::SameLine();
}

glm::vec2 UIManager::GetMousePosInsideItem()
{
    const ImVec2 mousePos = ImGui::GetMousePos();
    const ImVec2 itemTopLeftCorner = ImGui::GetCursorScreenPos();

    const glm::vec2 mousePosRelItem = { mousePos.x - itemTopLeftCorner.x, mousePos.y - itemTopLeftCorner.y };
    
    const ImVec2 itemSize = ImGui::GetContentRegionAvail();
    return glm::clamp(mousePosRelItem, glm::vec2(0.0f), glm::vec2(itemSize.x, itemSize.y));
}

bool UIManager::WantCapture()
{
    // We want to avoid capturing mouse inputs when the mouse cursor is only hovering the gizmos without manipulating them
    if (ImGuizmo::IsOver() && ImGuizmo::IsUsingAny() == false)
    {
        return false;
    }

    return ImGui::GetIO().WantCaptureMouse || ImGui::GetIO().WantCaptureKeyboard;
}

void TextEditorUI::Render(std::string_view fileToEditPath)
{
    if (fileToEditPath != currentEditedFilePath)
    {
        std::ifstream t(fileToEditPath.data());
        if (t.good())
        {
            currentEditedFilePath = fileToEditPath;
            std::string str((std::istreambuf_iterator<char>(t)), std::istreambuf_iterator<char>());
            editor.SetText(str);
        }
    }

    TextEditor::Coordinates cpos = editor.GetCursorPosition();
    ImGui::Begin("Text Editor", nullptr, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_MenuBar);
    ImGui::SetWindowSize(ImVec2(800, 600), ImGuiCond_FirstUseEver);
    
    if (ImGui::BeginMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Save"))
            {
                auto textToSave = editor.GetText();
                /// save text....
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Edit"))
        {
            bool ro = editor.IsReadOnly();
            if (ImGui::MenuItem("Read-only mode", nullptr, &ro))
                editor.SetReadOnly(ro);
            ImGui::Separator();

            if (ImGui::MenuItem("Undo", "ALT-Backspace", nullptr, !ro && editor.CanUndo()))
                editor.Undo();
            if (ImGui::MenuItem("Redo", "Ctrl-Y", nullptr, !ro && editor.CanRedo()))
                editor.Redo();

            ImGui::Separator();

            if (ImGui::MenuItem("Copy", "Ctrl-C", nullptr, editor.HasSelection()))
                editor.Copy();
            if (ImGui::MenuItem("Cut", "Ctrl-X", nullptr, !ro && editor.HasSelection()))
                editor.Cut();
            if (ImGui::MenuItem("Delete", "Del", nullptr, !ro && editor.HasSelection()))
                editor.Delete();
            if (ImGui::MenuItem("Paste", "Ctrl-V", nullptr, !ro && ImGui::GetClipboardText() != nullptr))
                editor.Paste();

            ImGui::Separator();

            if (ImGui::MenuItem("Select all", nullptr, nullptr))
                editor.SetSelection(TextEditor::Coordinates(), TextEditor::Coordinates(editor.GetTotalLines(), 0));

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View"))
        {
            if (ImGui::MenuItem("Dark palette"))
                editor.SetPalette(TextEditor::GetDarkPalette());
            if (ImGui::MenuItem("Light palette"))
                editor.SetPalette(TextEditor::GetLightPalette());
            if (ImGui::MenuItem("Retro blue palette"))
                editor.SetPalette(TextEditor::GetRetroBluePalette());
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }

    ImGui::Text("%6d/%-6d %6d lines  | %s | %s | %s | %s", cpos.mLine + 1, cpos.mColumn + 1, editor.GetTotalLines(),
        editor.IsOverwrite() ? "Ovr" : "Ins",
        editor.CanUndo() ? "*" : " ",
        editor.GetLanguageDefinition().mName.c_str(), currentEditedFilePath);

    editor.Render("TextEditor");
    ImGui::End();
}

void UI::ShowScenePanel(Scene& scene)
{
    ImGui::ShowDemoWindow();

    if (ImGui::Begin("Scene", nullptr, ImGuiWindowFlags_MenuBar))
    {
        /* Tools Menu bar */
        if (ImGui::BeginMenuBar())
        {
            if (ImGui::BeginMenu("Create"))
            {
                if (ImGui::BeginMenu("Light"))
                {
                    if (ImGui::MenuItem("Point Light"))
                    {
                        RandomNumberGenerator& rng = RandomNumberGenerator::Get();
                        glm::vec3 randomColor{ rng.GetUniformReal(0.0f, 1.0f), rng.GetUniformReal(0.0f, 1.0f), rng.GetUniformReal(0.0f, 1.0f) };
                        glm::vec3 randomPosition{ rng.GetUniformReal(-5.0f, 5.0f), rng.GetUniformReal(0.0f, 2.5f), rng.GetUniformReal(-5.0f, 5.0f) };

                        scene.AddPointLight(randomPosition, randomColor, rng.GetUniformReal(1.0f, 5.0f));
                    }

                    if (ImGui::MenuItem("Spot Light"))
                    {
                        RandomNumberGenerator& rng = RandomNumberGenerator::Get();
                        glm::vec3 randomDirection{ rng.GetUniformReal(-1.0f, 1.0f), rng.GetUniformReal(-1.0f, 1.0f), rng.GetUniformReal(-1.0f, 1.0f) };
                        glm::vec3 randomColor{ rng.GetUniformReal(0.0f, 1.0f), rng.GetUniformReal(0.0f, 1.0f), rng.GetUniformReal(0.0f, 1.0f) };
                        glm::vec3 randomPosition{ rng.GetUniformReal(-5.0f, 5.0f), rng.GetUniformReal(0.0f, 2.5f), rng.GetUniformReal(-5.0f, 5.0f) };

                        scene.AddSpotLight(randomPosition, randomColor, randomDirection, rng.GetUniformReal(0.0f, M_PI / 2), rng.GetUniformReal(0.0f, M_PI / 2));
                    }

                    ImGui::EndMenu();
                }
                ImGui::EndMenu();
            }
        }
        ImGui::EndMenuBar();

		/* Scene Hierarchy */
		{
            SceneNode* dragSource = nullptr;
            SceneNode* dragTarget = nullptr;

			ImGui::BeginChild("left pane", ImVec2(450, 0), ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);
			RenderTreeNode(scene.GetRootNode());
			ImGui::EndChild();
		}
		ImGui::SameLine();

		/* Selected object properties / details */
		if (UI::pSelectedNode != nullptr)
		{
			ImGui::BeginGroup();
			ImGui::BeginChild("item view", ImVec2(0, -ImGui::GetFrameHeightWithSpacing())); // Leave room for 1 line below us
			ImGui::Text("%s | Children: %d", UI::pSelectedNode->GetName().c_str(), UI::pSelectedNode->GetChildren().size());
			ImGui::Separator();
			if (ImGui::BeginTabBar("##Tabs", ImGuiTabBarFlags_None))
			{
				if (ImGui::BeginTabItem("Properties"))
				{
					UI::ShowNodeEditPanel(UI::pSelectedNode);
					ImGui::EndTabItem();
				}
				if (ImGui::BeginTabItem("Details"))
				{
                    ImGui::Text("Pointer Refcount : %d", UI::pSelectedNode.use_count());
                    SceneNode* parent = UI::pSelectedNode->GetParent();
                    if (parent != nullptr)
                    {
                        ImGui::Text("Parent Node Name : %s", parent->GetName().c_str());
                    }
                    else
                    {
                        ImGui::Text("Parent Node Name : %s", "None");
                    }

					ImGui::EndTabItem();
				}
				ImGui::EndTabBar();
			}
			ImGui::EndChild();
			if (ImGui::Button("Placeholder Btn 1")) {}
			ImGui::SameLine();
			if (ImGui::Button("Placeholder Btn 2")) {}
			ImGui::EndGroup();
		}
    }
    ImGui::End();

}

void UI::RenderTreeNode(std::shared_ptr<SceneNode>& currentNode)
{
    if (currentNode != nullptr)
    {
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_None;

        if (currentNode->GetChildren().empty())
        {
            flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_Bullet;
        }
        else
        {
            flags |= ImGuiTreeNodeFlags_OpenOnArrow;
        }

        if (pSelectedNode == currentNode)
        {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        bool isNodeOpen = ImGui::TreeNodeEx(currentNode.get(), flags, "%s", currentNode->GetName().c_str());

        // Start drag source
        static std::shared_ptr<SceneNode> dragSource = nullptr;
        if (ImGui::BeginDragDropSource())
        {
            dragSource = currentNode;
            ImGui::SetDragDropPayload("NODE_PTR", &dragSource, sizeof(SceneNode*)); // send pointer address
            ImGui::Text("Dragging %s", dragSource->GetName().c_str());
            ImGui::EndDragDropSource();
        }

        // Accept drag target
        if (ImGui::BeginDragDropTarget())
        {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("NODE_PTR"))
            {
                currentNode->AddChild(dragSource);
            }
            ImGui::EndDragDropTarget();
        }

        if (ImGui::IsItemClicked())
        {
            pSelectedNode = currentNode;
        }

        if (isNodeOpen)
        {
            for (std::shared_ptr<SceneNode>& child : currentNode->GetChildren())
            {
                RenderTreeNode(child);
            }
            ImGui::TreePop();
        }
    }
}

void UI::ShowRenderStatistics(std::span<std::pair<const char*, double>> labeledTiming)
{
    ImGui::ShowMetricsWindow();
    if (ImGui::Begin("Statistics"))
    {
        for (const std::pair<const char*, double>& timing : labeledTiming)
        {
            ImGui::Text("%s : %f", timing.first, timing.second);
        }
    }
    ImGui::End();
}

void UI::ShowNodeEditPanel(std::shared_ptr<SceneNode>& node)
{
    if (node != nullptr)
    {
        ImGui::SeparatorText("Node Local Transform");

        bool isDirty = false;

        isDirty |= UIManager::InputDragFloat3("Translation", glm::value_ptr(node->m_Translation), 0.1f);
        isDirty |= UIManager::InputDragFloat4("Rotation", glm::value_ptr(node->m_Rotation), 0.1f);
        isDirty |= UIManager::InputDragFloat3("Scale", glm::value_ptr(node->m_Scale), 0.1f);

        ShowNodeComponentsEdit(node);

        if (isDirty)
        {
            node->MarkLocalTransformAsDirty();
        }

    }
}

void UI::ShowNodeComponentsEdit(std::shared_ptr<SceneNode>& node)
{
    if (node != nullptr)
    {
        /* Display components */
        std::vector<std::shared_ptr<IComponent>> nodeComponents = node->GetComponents();

        for (std::shared_ptr<IComponent> component : nodeComponents)
        {
            if (component->GetType() == ComponentType::LIGHT)
            {
                ShowLightComponentEdit(static_cast<LightComponent*>(component.get()));
            }

            if (component->GetType() == ComponentType::MESH)
            {
                ShowMeshComponentEdit(static_cast<MeshComponent*>(component.get()));
            }
        }
    }
}

void UI::ShowLightComponentEdit(LightComponent* lightNode)
{
    ImGui::SeparatorText("Light Component Properties");

    Light* light = lightNode->GetLight();

    if (light->type == LIGHT_TYPE_POINTLIGHT)
    {
        UIManager::SeparatorText("Point Light Properties");
        UIManager::InputDragFloat3("Position", glm::value_ptr(light->position), 0.1f, 0.0f);
        UIManager::InputDragFloat("Radius", light->radius, 0.1f);
    }

    if (light->type == LIGHT_TYPE_DIRECTIONAL)
    {
        UIManager::InputDragFloat3("Direction", glm::value_ptr(light->direction), 0.1f, 0.0f);
    }

    if (light->type == LIGHT_TYPE_SPOTLIGHT)
    {
        UIManager::InputDragFloat3("Position", glm::value_ptr(light->position), 0.1f);
        UIManager::InputDragFloat3("Direction", glm::value_ptr(light->direction), 0.1f);
        UIManager::InputDragFloat("Inner Cone Angle (Cosine)", light->innerConeAngle, 0.01f, 0.0f);
        UIManager::InputDragFloat("Outer Cone Angle (Cosine)", light->outerConeAngle, 0.01f, 0.0f);;

        light->innerConeAngle = std::clamp(light->innerConeAngle, 0.0f, M_PI_OVER_2);
        light->outerConeAngle = std::clamp(light->outerConeAngle, 0.0f, M_PI_OVER_2);
        light->innerConeAngle = std::min(light->innerConeAngle, light->outerConeAngle);
    }

    UIManager::InputDragFloat3("Color", glm::value_ptr(light->color));
}

void UI::ShowMeshComponentEdit(MeshComponent* meshComponent)
{
    ImGui::SeparatorText("Mesh Component Properties");

    if (meshComponent != nullptr)
    {
    }
}

void UI::ShowShaderEditor()
{
    if (ImGui::Begin("Shader Editor"))
    {
        static std::string shadersBasePath = EngineConfig::getAssetsBasePath() + "/Shaders/";

        UIManager::SeparatorText("Graphics Pipelines");

        static const char* selectedShaderFilename = nullptr;
        static std::unordered_set<GraphicsPipeline*> selectedShaderGraphicsPipelines;
            
        for (auto ite : m_pRenderBackend->graphicsPipelinesUsingShader)
        {
            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnDoubleClick;

            if (selectedShaderGraphicsPipelines == ite.second)
            {
                flags |= ImGuiTreeNodeFlags_Selected;
            }

            bool isOpen = ImGui::TreeNodeEx((void*)ite.first, flags, "%s (%i)", ite.first, ite.second.size());

            if (ImGui::IsItemClicked())
            {
                selectedShaderFilename = ite.first;
                selectedShaderGraphicsPipelines = ite.second;
            }

            if (isOpen)
            {
                for (GraphicsPipeline* graphicsPipelinePtr : ite.second)
                {
                    ImGui::TreeNodeEx((void*)&graphicsPipelinePtr->debugName, ImGuiTreeNodeFlags_Leaf, "%s", graphicsPipelinePtr->debugName);
                    ImGui::TreePop();
                }

                ImGui::TreePop();
            }
        }

        if (selectedShaderFilename != nullptr)
        {
            static const char* compileStatusSuccess = "Shader compilation succeeded";
            static const char* compileStatusFailed = "Shader compilation failed";

            static bool success = false;

            if (ImGui::Button("Recompile Shader"))
            {
                success = m_pRenderBackend->RecompileShader(selectedShaderFilename);
            
                ImGui::SameLine();
                if (success)
                {
                    ImGui::TextColored({ 0, 1, 0, 1 }, "%s", compileStatusSuccess);

                    m_pRenderBackend->WaitIdleGPU();

                    for (GraphicsPipeline* graphicsPipelinePtr : selectedShaderGraphicsPipelines)
                    {
                        m_pRenderBackend->CreateGraphicsPipeline(*graphicsPipelinePtr);
                    }
                }
                else
                {
                    ImGui::TextColored({ 1, 0, 0, 1 }, "%s", compileStatusFailed);
                }

            }
        }
        //UIManager::SeparatorText("Compute Pipelines");

        //for (auto ite : m_pRenderBackend->computePipelinesUsingShader)
        //{
        //    const char* shaderFilename = ite.first;
        //    bool isOpen = ImGui::TreeNodeEx((void*)ite.first, ImGuiTreeNodeFlags_OpenOnArrow, "%s (%i)", ite.first, ite.second.size());

        //    if (isOpen)
        //    {
        //        m_ShaderEditor.Render(shadersBasePath + shaderFilename);

        //        for (ComputePipeline* computePipelinePtr : ite.second)
        //        {
        //            ImGui::TreeNodeEx((void*)computePipelinePtr->debugName, ImGuiTreeNodeFlags_Leaf, "%s", computePipelinePtr->debugName);
        //            ImGui::TreePop();
        //        }
        //        ImGui::TreePop();
        //    }
        //}
    }
    ImGui::End();

}

void UI::ShowTimeSamplesPlot(std::span<TimerStats> timerStats)
{
    if (UIManager::BeginWindow("Timing Stats"))
    {
        for (TimerStats& timer : timerStats)
        {
            ImGui::Text("CPU average: %f ms, max: %f ms", timer.GetAvg(), timer.GetMax());
            ImGui::PlotLines(timer.GetName(), timer.GetArray().data(), timer.GetArray().size());
        }
    }
    UIManager::EndWindow();
}

void UI::ShowMainMenuBar()
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Edit"))
        {
            if (ImGui::MenuItem("Undo", "CTRL+Z")) {}
            if (ImGui::MenuItem("Redo", "CTRL+Y", false, false)) {}  // Disabled item
            ImGui::Separator();
            if (ImGui::MenuItem("Cut", "CTRL+X")) {}
            if (ImGui::MenuItem("Copy", "CTRL+C")) {}
            if (ImGui::MenuItem("Paste", "CTRL+V")) {}
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View"))
        {
            ImGui::EndMenu();
        }
        ImGui::EndMainMenuBar();
    }
}

void UI::ShowGizmo(Camera& camera)
{
    static ImGuizmo::OPERATION currentOperation = ImGuizmo::TRANSLATE;

    InputManager& input = InputManager::Get();
    if (input.IsKeyDown(EngineKey::W)) { currentOperation = ImGuizmo::OPERATION::TRANSLATE; }
    if (input.IsKeyDown(EngineKey::E)) { currentOperation = ImGuizmo::OPERATION::ROTATE; }
    if (input.IsKeyDown(EngineKey::R)) { currentOperation = ImGuizmo::OPERATION::SCALE; }

    ImGuizmo::SetOrthographic(false);
    ImGuizmo::BeginFrame();
    ImGuizmo::SetDrawlist(ImGui::GetBackgroundDrawList());
    ImGuizmo::SetRect(0,0, viewportSize.x, viewportSize.y);

    float camDistance = 8.f;
    float viewManipulateRight = ImGui::GetWindowPos().x + viewportSize.x;
    float viewManipulateTop = ImGui::GetWindowPos().y;
    ImGuizmo::ViewManipulate(&camera.getView()[0][0], camDistance, ImVec2(viewManipulateRight - 128, viewManipulateTop), ImVec2(128, 128), ImU32(0x10101010));

    if (nullptr != pSelectedNode)
    {
        glm::mat4 proj = camera.getProjection();
        proj[1][1] *= -1.0f;

        glm::mat4 delta = UI::pSelectedNode->GetWorldTransform();
        if (ImGuizmo::Manipulate(&camera.getView()[0][0], &proj[0][0], currentOperation, ImGuizmo::MODE::LOCAL, &delta[0][0]))
        {
            glm::mat4 parentWorld = glm::identity<glm::mat4>();
            SceneNode* parent = pSelectedNode->GetParent();
            if (parent != nullptr)
            { 
                parentWorld = parent->GetWorldTransform();
            }

            glm::mat4 localTransform = glm::inverse(parentWorld) * delta;

            pSelectedNode->SetLocalTransform(glm::inverse(parentWorld) * delta);

            glm::vec3 translation, rotation, scale;
            ImGuizmo::DecomposeMatrixToComponents(&localTransform[0][0], &translation[0], &rotation[0], &scale[0]);

            //pSelectedNode->SetLocalTranslation(translation);
            //pSelectedNode->SetLocalScale(scale);
            //pSelectedNode->SetLocalRotation();

            ///* Update bounding box */
            //const glm::vec3& center = UI::pSelectedAABB->center();
            //const glm::vec3& halfExtent = (UI::pSelectedAABB->pMax - UI::pSelectedAABB->pMin) * 0.5f;

            ///* Scale around center */
            //UI::pSelectedAABB->pMin = center - (halfExtent * scale);
            //UI::pSelectedAABB->pMax = center + (halfExtent * scale);

            ///* Translation */
            //UI::pSelectedAABB->pMin += translation;
            //UI::pSelectedAABB->pMax += translation;
        }
    }
}
