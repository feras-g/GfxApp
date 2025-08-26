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

bool UIManager::InputDragFloat4(const char* label, float& x, float& y, float& z, float& w, float increment)
{
    ImGui::Text(label);
    float arr[4]{ x, y, z, w };
    ImGui::PushID(&arr);
    bool isUpdated = ImGui::DragFloat4("", arr, increment);
    ImGui::PopID();

    if (isUpdated)
    {
        x = arr[0];
        y = arr[1];
        z = arr[2];
        w = arr[3];
    }
    return isUpdated;
}

bool UIManager::InputColorEdit3(const char* label, float xyz[3])
{
    return ImGui::ColorEdit3(label, xyz);
}

bool UIManager::InputDragFloat3(const char* label, float xyz[3], float vspeed)
{
    return ImGui::DragFloat3(label, xyz, vspeed);
}

bool UIManager::InputFloat3(const char* label, float xyz[3])
{
    return ImGui::InputFloat3(label, xyz);
}

bool UIManager::InputDragFloat(const char* label, float& x, float vspeed)
{
    return ImGui::DragFloat(label, &x, vspeed);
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

void UI::ShowSceneHierarchy(Scene& scene)
{
    if (ImGui::Begin("Scene Hierarchy"))
    {
        RenderNodeHierarchy(&scene.GetRootNode());
    }
    ImGui::End();

    UI::ShowSelectedNodeProperties();
}

void UI::RenderNodeHierarchy(SceneNode* sceneNode)
{
    if (sceneNode != nullptr)
    {
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;
        if (sceneNode->HasChildren() == false)
        {
            flags |= ImGuiTreeNodeFlags_Leaf;
        }

        if (pSelectedNode == sceneNode)
        {
            flags |= ImGuiTreeNodeFlags_Selected;
        }
            
        bool isOpen = ImGui::TreeNodeEx((void*)sceneNode, flags, "%s", sceneNode->GetName().c_str());

        if (ImGui::IsItemClicked()) 
        {
            pSelectedNode = sceneNode;
        }

        if (isOpen)
        {
            for (auto child = sceneNode->ChildrenBegin(); child != sceneNode->ChildrenEnd(); child++)
            {
                RenderNodeHierarchy(child->get());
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

void UI::ShowSelectedNodeProperties()
{
    if (UI::pSelectedNode != nullptr)
    {
        UIManager::SeparatorText("Local Transform");
        UIManager::PrintColumMajorMat4x4(&UI::pSelectedNode->GetLocalTransform()[0][0]);
        UIManager::SeparatorText("World Transform");
        UIManager::PrintColumMajorMat4x4(&UI::pSelectedNode->GetWorldTransform()[0][0]);

        if (UI::pSelectedNode->m_Light != nullptr)
        {
            ShowLightNodeProperties(UI::pSelectedNode);
        }
    }
}

void UI::ShowLightNodeProperties(SceneNode* lightNode)
{
    UIManager::InputDragFloat3("Color", glm::value_ptr(lightNode->m_Light->color));

    if (lightNode->m_Light->type == LIGHT_TYPE_POINTLIGHT)
    {
        UIManager::SeparatorText("Point Light Properties");
        UIManager::InputDragFloat3("Position", glm::value_ptr(lightNode->m_Light->position), 0.1f);
        UIManager::InputDragFloat("Radius", lightNode->m_Light->radius, 0.1f);
    }

    if (lightNode->m_Light->type == LIGHT_TYPE_DIRECTIONAL)
    {
        UIManager::SeparatorText("Directional Light Properties");
        UIManager::InputDragFloat3("Direction", glm::value_ptr(lightNode->m_Light->direction), 0.1f);
    }

    if (lightNode->m_Light->type == LIGHT_TYPE_SPOTLIGHT)
    {
        UIManager::SeparatorText("Spot Light Properties");
        UIManager::InputDragFloat3("Position", glm::value_ptr(lightNode->m_Light->position), 0.1f);
        UIManager::InputDragFloat3("Direction", glm::value_ptr(lightNode->m_Light->direction), 0.1f);
        UIManager::InputDragFloat("Inner Cone Angle (Cosine)", lightNode->m_Light->innerConeAngle, 0.01f);
        UIManager::InputDragFloat("Outer Cone Angle (Cosine)", lightNode->m_Light->outerConeAngle, 0.01f);

        lightNode->m_Light->innerConeAngle = std::clamp(lightNode->m_Light->innerConeAngle, 0.0f, M_PI_OVER_2);
        lightNode->m_Light->outerConeAngle = std::clamp(lightNode->m_Light->outerConeAngle, 0.0f, M_PI_OVER_2);
        lightNode->m_Light->innerConeAngle = std::min(lightNode->m_Light->innerConeAngle, UI::pSelectedNode->m_Light->outerConeAngle);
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

void UI::ShowSceneLightingManager(Scene& scene)
{
    if (UIManager::BeginWindow("Scene Light Manager"))
    {
        ImGui::Text("Total lights count : %u", scene.GetLightingManager()->GetLightsCount());

        RandomNumberGenerator& rng = RandomNumberGenerator::Get();

        glm::vec3 randomColor{ rng.GetUniformReal(0.0f, 1.0f), rng.GetUniformReal(0.0f, 1.0f), rng.GetUniformReal(0.0f, 1.0f) };
        glm::vec3 randomPosition{ rng.GetUniformReal(-5.0f, 5.0f), rng.GetUniformReal(0.0f, 2.5f), rng.GetUniformReal(-5.0f, 5.0f) };
        glm::vec3 randomDirection{ rng.GetUniformReal(-1.0f, 1.0f), rng.GetUniformReal(-1.0f, 1.0f), rng.GetUniformReal(-1.0f, 1.0f) };

        if (UIManager::Button("Add Point Light"))
        {
            scene.AddPointLight(randomPosition, randomColor, rng.GetUniformReal(1.0f, 5.0f));
        }

        if (UIManager::Button("Add Spot Light"))
        {
            scene.AddSpotLight(randomPosition, randomColor, randomDirection, rng.GetUniformReal(0.0f, M_PI / 2), rng.GetUniformReal(0.0f, M_PI / 2));
        }
    }
    UIManager::EndWindow();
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
            if (pSelectedNode->m_Parent) 
            { 
                parentWorld = pSelectedNode->m_Parent->GetWorldTransform();
            }
            pSelectedNode->SetLocalTransform(glm::inverse(parentWorld) * delta);

            glm::vec3 translation, rotation, scale;
            ImGuizmo::DecomposeMatrixToComponents(&delta[0][0], &translation[0], &rotation[0], &scale[0]);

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
