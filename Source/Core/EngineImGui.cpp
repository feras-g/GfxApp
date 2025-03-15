#include <Core/EngineImGui.h>
#include <Core/Window/Window.h>
#include <Core/Graphics/GraphicsResources.hpp>

#ifdef _WIN32
#include <ThirdParty/imgui/backends/imgui_impl_win32.h>
#endif // _WIN32

#ifdef ENGINE_PLATFORM_VULKAN
#include <Core/Graphics/Vulkan/VulkanRenderBackend.h>
#include <ThirdParty/imgui/backends/imgui_impl_vulkan.h>
#endif // ENGINE_PLATFORM_VULKAN
#include <ThirdParty/ImGuizmo/ImGuizmo.h>

#include <Core/Window/Input.h>

#include <fstream>

constexpr uint32_t MAX_TEXTURE_COUNT = 64;

void EngineImGui::init(WindowHandle windowHandle, RenderBackend& renderBackend)
{
    m_pGraphicsBackend = &renderBackend;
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
    //imguiVulkanInfo.PipelineRenderingCreateInfo.depthAttachmentFormat;
    //imguiVulkanInfo.PipelineRenderingCreateInfo.stencilAttachmentFormat;
#endif

    ImGui_ImplVulkan_Init(&imguiVulkanInfo);
    
    /* Config */
    ImGui::GetIO().ConfigWindowsMoveFromTitleBarOnly = true;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;

#endif // ENGINE_PLATFORM_VULKAN

}

void EngineImGui::update(float dt)
{
#ifdef ENGINE_PLATFORM_VULKAN
    ImGui_ImplVulkan_NewFrame();
#endif // ENGINE_PLATFORM_VULKAN

#ifdef _WIN32
    ImGui_ImplWin32_NewFrame();
#endif // _WIN32

    ImGui::NewFrame();
}

void EngineImGui::render(const CommandBuffer& cmdBuffer)
{
    ImGui::Render();
#ifdef ENGINE_PLATFORM_VULKAN
    VkCommandBuffer vkCmdBuffer = *static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObjectPtr);
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), vkCmdBuffer);
#endif // ENGINE_PLATFORM_VULKAN
}

void EngineImGui::cleanup()
{
#ifdef ENGINE_PLATFORM_VULKAN
    ImGui_ImplVulkan_Shutdown();
#endif // ENGINE_PLATFORM_VULKAN

#ifdef _WIN32
    ImGui_ImplWin32_Shutdown();
#endif // _WIN32

    ImGui::DestroyContext();
}

bool EngineImGui::beginWindow(const char* name, UIWindowFlags flags)
{
    ImGuiWindowFlags imguiWinFlags = 0;
    if (!!(flags & UIWindowFlags::WF_ALWAYS_FIT_CONTENT))
    {
        imguiWinFlags |= ImGuiWindowFlags_AlwaysAutoResize;
    }
    return ImGui::Begin(name, 0, imguiWinFlags);
}

void EngineImGui::endWindow()
{
    ImGui::End();
}

int EngineImGui::listBox(const char* name, const char* items[], size_t itemCount)
{
    static int currentSelectedItem = 0;
    ImGui::ListBox(name, &currentSelectedItem, items, itemCount, 4);
    return currentSelectedItem;
}

void EngineImGui::image(const Texture& texture, const Sampler& sampler, const char* name, int mipLevel)
{
    if (not m_Textures.contains(texture.gfxApiResourceHandle))
    {
#ifdef ENGINE_PLATFORM_VULKAN
        const VulkanTexture* pVulkanTexture = static_cast<VulkanTexture const *>(m_pGraphicsBackend->getApiTexture(texture));
        const VulkanRenderBackend* vulkanBackend = static_cast<VulkanRenderBackend*>(m_pGraphicsBackend);

        VulkanSampler const * vulkanSampler = static_cast<VulkanSampler const *>(m_pGraphicsBackend->getApiSampler(sampler));
        
        if (mipLevel > -1)
        {
            m_Textures.insert({ texture.gfxApiResourceHandle, uint64_t(ImGui_ImplVulkan_AddTexture(vulkanSampler->sampler, pVulkanTexture->mipLevelImageView[mipLevel], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL))});
        }
        else
        {
            m_Textures.insert({ texture.gfxApiResourceHandle, uint64_t(ImGui_ImplVulkan_AddTexture(vulkanSampler->sampler, pVulkanTexture->imageView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)) });
        }
#endif
    }
    ImGui::Image(m_Textures[texture.gfxApiResourceHandle], ImVec2 { (float)texture.desc.width, (float)texture.desc.height });
    ImGui::SameLine();
}

bool EngineImGui::button(const char* name)
{
    return ImGui::Button(name);
}

void EngineImGui::text(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    ImGui::Text(fmt, args);
    va_end(args);
}

void EngineImGui::textColored(const char* text, float r, float g, float b, float a)
{
    ImGui::TextColored({ r, g, b, a }, text);
}

bool EngineImGui::inputVec4(const char* label, float xyzw[4])
{
    return ImGui::InputFloat4(label, xyzw);
}

bool EngineImGui::inputDragVec4(const char* label, float& x, float& y, float& z, float& w, float increment)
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

bool EngineImGui::inputDragVec3(const char* label, float xyz[3], float increment)
{
    return ImGui::DragFloat3(label, xyz, increment);
}

bool EngineImGui::inputDragFloat(const char* label, float& x, float increment)
{
    return ImGui::DragFloat(label, &x, increment);
}

bool EngineImGui::inputDragInt(const char* label, int& x, int increment)
{
    return ImGui::DragInt(label, &x, increment);
}

bool EngineImGui::inputDragMat4x4(const char* label, float mat4x4[16], float increment)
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


bool EngineImGui::wantCaptureMouse()
{
    return ImGui::GetIO().WantCaptureMouse;
}

bool EngineImGui::isWindowHovered()
{
    return ImGui::IsWindowHovered();
}

bool EngineImGui::isItemHovered()
{
    return ImGui::IsItemHovered();
}

glm::vec2 EngineImGui::getItemSize()
{
    return { ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y };
}

void EngineImGui::separatorText(const char* text)
{
    ImGui::SeparatorText(text);
}

void EngineImGui::printColumMajorMat4x4(float mat[16], const char* titleCol1, const char* titleCol2, const char* titleCol3, const char* titleCol4)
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

bool EngineImGui::beginTabBar(const char* title)
{
   return ImGui::BeginTabBar(title);
}

bool EngineImGui::beginTabItem(const char* title)
{
    return ImGui::BeginTabItem(title);
}

void EngineImGui::endTabItem()
{
    ImGui::EndTabItem();
}

void EngineImGui::endTabBar()
{
    ImGui::EndTabBar();
}

void EngineImGui::sameLine()
{
    ImGui::SameLine();
}

glm::vec2 EngineImGui::getMousePosInsideItem()
{
    const ImVec2 mousePos = ImGui::GetMousePos();
    const ImVec2 itemTopLeftCorner = ImGui::GetCursorScreenPos();

    const glm::vec2 mousePosRelItem = { mousePos.x - itemTopLeftCorner.x, mousePos.y - itemTopLeftCorner.y };
    
    const ImVec2 itemSize = ImGui::GetContentRegionAvail();
    return glm::clamp(mousePosRelItem, glm::vec2(0.0f), glm::vec2(itemSize.x, itemSize.y));
}


void TextEditorUI::render(std::string_view fileToEditPath)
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
    ImGui::Begin("Text Editor Demo", nullptr, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_MenuBar);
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


static void renderNodeTree(const Scene& scene, const Node* node)
{
    if (node != nullptr)
    {
        if (node->childNodesIndices.empty())
        {
            ImGui::MenuItem(node->name.c_str());
        }
        else
        {
            if (ImGui::TreeNode(node->name.c_str()))
            {
                for (int childIdx : node->childNodesIndices)
                {
                    renderNodeTree(scene, &scene.nodes[childIdx]);
                }
                ImGui::TreePop();
            }
        }

    }
}

void UI::renderSceneTree(const Scene& scene)
{
    if (ImGui::Begin("Scene Hierarchy"))
    {
        for (int rootNodeIdx : scene.rootNodeIndices)
        {
            renderNodeTree(scene, &scene.nodes[rootNodeIdx]);
        }
    }
    ImGui::End();
}

void UI::renderSceneViewport(const Scene& scene, Camera& camera, const Texture& viewportTexture, const Sampler& sampler)
{
    ImGuiWindowFlags imguiWinFlags = 0;

    viewportSize = { viewportTexture.desc.width, viewportTexture.desc.height };

    ImGui::Begin("Viewport", 0, imguiWinFlags);

    viewportMousePos = EngineImGui::getMousePosInsideItem();
    EngineImGui::image(viewportTexture, sampler, viewportTexture.debugName);
    isViewportHovered = ImGui::IsItemHovered();

    renderGizmo(camera);
    renderInspector(scene);
    renderSceneTree(scene);
    ImGui::End();
}

void UI::renderGizmo(Camera& camera)
{
    static ImGuizmo::OPERATION currentOperation = ImGuizmo::TRANSLATE;

    InputManager& input = InputManager::getInstance();
    if (input.isKeyDown(EngineKey::EngineKey_W)) { currentOperation = ImGuizmo::OPERATION::TRANSLATE; }
    if (input.isKeyDown(EngineKey::EngineKey_E)) { currentOperation = ImGuizmo::OPERATION::ROTATE; }
    if (input.isKeyDown(EngineKey::EngineKey_R)) { currentOperation = ImGuizmo::OPERATION::SCALE; }

    ImGuizmo::SetOrthographic(false);
    ImGuizmo::BeginFrame();
    ImGuizmo::SetDrawlist();
    ImGuizmo::SetRect(ImGui::GetWindowPos().x, ImGui::GetWindowPos().y, viewportSize.x, viewportSize.y);
    canMousePick = isViewportHovered && (not ImGuizmo::IsOver());

    if (nullptr != pLastSelectedPrimitiveNode)
    {
        glm::mat4 proj = camera.getProjection();
        proj[1][1] *= -1.0f;

        glm::mat4 delta;

        ImGuizmo::Manipulate(&camera.getView()[0][0], &proj[0][0], currentOperation, ImGuizmo::MODE::LOCAL, &UI::pLastSelectedPrimitiveNode->worldMatrix[0][0], &delta[0][0]);

        /* Update bounding box */
        glm::vec3 translation, rotation, scale;
        ImGuizmo::DecomposeMatrixToComponents(&delta[0][0], &translation[0], &rotation[0], &scale[0]);

        glm::vec3 center = UI::pLastSelectedPrimitiveAABB->center();
        glm::vec3 halfExtent = (UI::pLastSelectedPrimitiveAABB->pMax - UI::pLastSelectedPrimitiveAABB->pMin) * 0.5f;
        
        /* Scale around center */
        UI::pLastSelectedPrimitiveAABB->pMin = center - (halfExtent * scale);
        UI::pLastSelectedPrimitiveAABB->pMax = center + (halfExtent * scale);

        UI::pLastSelectedPrimitiveAABB->pMin += translation;
        UI::pLastSelectedPrimitiveAABB->pMax += translation;
    }

    float camDistance = 8.f;
    float viewManipulateRight = ImGui::GetWindowPos().x + viewportSize.x;
    float viewManipulateTop = ImGui::GetWindowPos().y;

    glm::mat4 view = camera.getView();
    ImGuizmo::ViewManipulate(&view[0][0], camDistance, ImVec2(viewManipulateRight - 128, viewManipulateTop), ImVec2(128, 128), ImU32(0x10101010));
}

void UI::renderInspector(const Scene& scene)
{
    if (ImGui::Begin("Inspector"))
    {
        if (nullptr != pLastSelectedPrimitiveNode)
        {
            GltfMeshPrimitive& primitive = *pLastSelectedPrimitiveNode;
            AABB& primitiveAABB = *UI::pLastSelectedPrimitiveAABB;

            if (ImGui::TreeNode("AABB"))
            {
                ImGui::Text("Min = (X: %f, Y: %f, Z: %f) \nMax = (X: %f, Y: %f, Z: %f)", primitiveAABB.pMin.x, primitiveAABB.pMin.y, primitiveAABB.pMin.z, primitiveAABB.pMax.x, primitiveAABB.pMax.y, primitiveAABB.pMax.z);
                ImGui::TreePop();
            }

            
        }
    }
    ImGui::End();
}
