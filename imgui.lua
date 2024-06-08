project "imgui"
    kind "StaticLib"
    language "C++"
    cppdialect "C++20"

    imgui_dir = "./Source/ThirdParty/imgui/"

    location(imgui_dir)

    printf(_WORKING_DIR .. "/Source/ThirdParty/imgui/")

    targetdir (_WORKING_DIR .. "/Build/Bin/%{cfg.buildcfg}-%{cfg.architecture}/%{prj.name}/")
    objdir (_WORKING_DIR .. "./Build/Obj/%{cfg.buildcfg}-%{cfg.architecture}/%{prj.name}/")

    includedirs {
        _WORKING_DIR .. "/Source/",
        _WORKING_DIR .. "/Source/ThirdParty/imgui/"
    }

    filter { "system:windows", "configurations:*VK*" }
        includedirs(os.getenv("VULKAN_SDK") .. "/Include")
        libdirs(os.getenv("VULKAN_SDK") .. "/Lib")
        links("vulkan-1")
        files { 
            imgui_dir .. "*.h", imgui_dir .. "*.cpp",
            imgui_dir .. "/backends/imgui_impl_vulkan.h",
            imgui_dir .. "/backends/imgui_impl_vulkan.cpp",
            imgui_dir .. "/backends/imgui_impl_win32.h",
            imgui_dir .. "/backends/imgui_impl_win32.cpp",
        }

 