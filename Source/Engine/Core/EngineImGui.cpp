#include <Engine/Core/EngineImGui.h>
#include <Engine/Window/Window.h>

#ifdef _WIN32
#include <ThirdParty/imgui/backends/imgui_impl_win32.h>
#endif // _WIN32

#ifdef ENGINE_PLATFORM_VULKAN
#include <Engine/Graphics/Vulkan/VulkanRenderBackend.h>
#include <ThirdParty/imgui/backends/imgui_impl_vulkan.h>
#endif // ENGINE_PLATFORM_VULKAN

void EngineImGui::init(WindowHandle windowHandle, RenderBackend* graphicsBackend)
{
    ImGui::CreateContext();
#ifdef _WIN32
    ImGui_ImplWin32_Init(windowHandle);
#endif // _WIN32

#ifdef ENGINE_PLATFORM_VULKAN
    const VulkanRenderBackend* renderBackend = static_cast<VulkanRenderBackend*>(graphicsBackend);
    const VulkanRenderDevice& renderDevice = renderBackend->getRenderDevice();

    std::array<VkDescriptorPoolSize, 1> poolSizes =
    {
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 },
    };

    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;

    VkDescriptorPoolCreateInfo descriptorPoolInfo = {};
    descriptorPoolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    descriptorPoolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    descriptorPoolInfo.maxSets = 1; // Minimum of 1 required for the font texture
    descriptorPoolInfo.poolSizeCount = (uint32_t)poolSizes.size();
    descriptorPoolInfo.pPoolSizes = poolSizes.data();
    vkCreateDescriptorPool(renderDevice.device, &descriptorPoolInfo, nullptr, &descriptorPool);
    graphicsBackend->pushToDeletionQueue([=]() { vkDestroyDescriptorPool(renderDevice.device, descriptorPool, nullptr); });
    ImGui_ImplVulkan_InitInfo imguiVulkanInfo = {};
    imguiVulkanInfo.Instance = renderDevice.instance;
    imguiVulkanInfo.PhysicalDevice = renderDevice.physicalDevice;
    imguiVulkanInfo.Device = renderDevice.device;
    imguiVulkanInfo.QueueFamily = QueueFamily::GRAPHICS;
    imguiVulkanInfo.Queue = renderDevice.queue[imguiVulkanInfo.QueueFamily];
    imguiVulkanInfo.DescriptorPool = descriptorPool;               // See requirements in note above
    imguiVulkanInfo.MinImageCount = renderBackend->genericSwapchain->desc.imageCount;                // >= 2
    imguiVulkanInfo.ImageCount = renderBackend->genericSwapchain->desc.imageCount;                   // >= MinImageCount
    imguiVulkanInfo.MSAASamples = VK_SAMPLE_COUNT_1_BIT;                  // 0 defaults to VK_SAMPLE_COUNT_1_BIT
    imguiVulkanInfo.UseDynamicRendering = true;
#ifdef IMGUI_IMPL_VULKAN_HAS_DYNAMIC_RENDERING
    VkFormat colorAttachementFormat = ConvertFormat(renderBackend->genericSwapchain->desc.format);
    imguiVulkanInfo.PipelineRenderingCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    imguiVulkanInfo.PipelineRenderingCreateInfo.viewMask = 0;
    imguiVulkanInfo.PipelineRenderingCreateInfo.colorAttachmentCount = 1;
    imguiVulkanInfo.PipelineRenderingCreateInfo.pColorAttachmentFormats = &colorAttachementFormat;
    //imguiVulkanInfo.PipelineRenderingCreateInfo.depthAttachmentFormat;
    //imguiVulkanInfo.PipelineRenderingCreateInfo.stencilAttachmentFormat;
#endif

    ImGui_ImplVulkan_Init(&imguiVulkanInfo);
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

    ImGui::ShowDemoWindow();
}

void EngineImGui::render(const CommandBuffer& cmdBuffer)
{
    ImGui::Render();
#ifdef ENGINE_PLATFORM_VULKAN
    VkCommandBuffer* vkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObject);
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), *vkCmdBuffer);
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
