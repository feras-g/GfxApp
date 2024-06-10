#include "BaseImGuiApp.h"
#include "BaseImGuiApp.h"
#include <Engine/Core/BaseImGuiApp.h>

#ifdef _WIN32
#include <ThirdParty/imgui/backends/imgui_impl_win32.h>
#endif // _WIN32

#ifdef ENGINE_PLATFORM_VULKAN
#include <Engine/Graphics/GraphicsBackendVulkan.h>
#include <ThirdParty/imgui/backends/imgui_impl_vulkan.h>
#endif // ENGINE_PLATFORM_VULKAN

void BaseImGuiApp::init(const char* appName)
{
	if (App::init(appName))
	{
		initImGui();
		sampleInit();
	}
}

void BaseImGuiApp::update(float dt)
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

void BaseImGuiApp::initImGui()
{
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
#ifdef _WIN32
	ImGui_ImplWin32_Init(App::window->getHandle());
#endif // _WIN32

#ifdef ENGINE_PLATFORM_VULKAN
    GraphicsBackendVulkan* gfxBackendVulkan = static_cast<GraphicsBackendVulkan*>(graphicsBackend.get());
    const VulkanContext& vulkanContext = gfxBackendVulkan->getContext();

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
    vkCreateDescriptorPool(vulkanContext.device, &descriptorPoolInfo, nullptr, &descriptorPool);

    ImGui_ImplVulkan_InitInfo imguiVulkanInfo = {};
    imguiVulkanInfo.Instance = vulkanContext.instance;
    imguiVulkanInfo.PhysicalDevice = vulkanContext.physicalDevice;
    imguiVulkanInfo.Device = vulkanContext.device;
    imguiVulkanInfo.QueueFamily = QueueFamily::GRAPHICS;
    imguiVulkanInfo.Queue = vulkanContext.queue[imguiVulkanInfo.QueueFamily];
    imguiVulkanInfo.DescriptorPool = descriptorPool;               // See requirements in note above
    imguiVulkanInfo.MinImageCount = gfxBackendVulkan->genericSwapchain->desc.imageCount;                // >= 2
    imguiVulkanInfo.ImageCount= gfxBackendVulkan->genericSwapchain->desc.imageCount;                   // >= MinImageCount
    imguiVulkanInfo.MSAASamples = VK_SAMPLE_COUNT_1_BIT;                  // 0 defaults to VK_SAMPLE_COUNT_1_BIT
    imguiVulkanInfo.UseDynamicRendering = true;
#ifdef IMGUI_IMPL_VULKAN_HAS_DYNAMIC_RENDERING
    VkFormat colorAttachementFormat = ConvertFormat(gfxBackendVulkan->genericSwapchain->desc.format);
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

void BaseImGuiApp::renderImGui(const CommandBuffer& cmdBuffer)
{
    ImGui::Render();
#ifdef ENGINE_PLATFORM_VULKAN
    VkCommandBuffer* vkCmdBuffer = static_cast<VkCommandBuffer*>(cmdBuffer.gfxApiObject);
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), *vkCmdBuffer);
#endif // ENGINE_PLATFORM_VULKAN
}

void BaseImGuiApp::cleanup()
{
#ifdef ENGINE_PLATFORM_VULKAN
    graphicsBackend->waitForIdleGPU();
    ImGui_ImplVulkan_Shutdown();
#endif // ENGINE_PLATFORM_VULKAN

#ifdef _WIN32
    ImGui_ImplWin32_Shutdown();
#endif // _WIN32

    ImGui::DestroyContext();

    App::cleanup();
}
