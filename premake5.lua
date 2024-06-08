workspace "Engine"
	configurations { "VK_Debug", "VK_Release", "DX12_Debug", "DX12_Release", }
	architecture "x64"

	subsystems_source_root = "./Source/Engine/"
	thirdparty_source_root = "./Source/ThirdParty/"
	projects_source_root = "./Source/Projects/"

	-- Retrieve folder names for each engine subsystem and project
	os.chdir(subsystems_source_root)
	subsystems = os.matchdirs("*")
	os.chdir(_WORKING_DIR)

	os.chdir(projects_source_root)
	projects = os.matchdirs("*")
	os.chdir(_WORKING_DIR)

	function generate_project(project_kind, project_name, project_location, libraries_to_link)
		printf("Generating %s : %s", project_kind, project_name)
			project(project_name)
				kind(project_kind)
				language "C++"
				cppdialect "C++20"

				targetdir (_WORKING_DIR .. "/Build/Bin/%{cfg.buildcfg}-%{cfg.architecture}/%{prj.name}/")
				objdir (_WORKING_DIR .. "./Build/Obj/%{cfg.buildcfg}-%{cfg.architecture}/%{prj.name}/")

				location(project_location)
				includedirs{
					"Source/",
					-- GLM
					thirdparty_source_root .. "glm/",
					-- spdlog
					thirdparty_source_root .. "spdlog/include",
					-- Vulkan
					os.getenv("VULKAN_SDK") .. "/Include",
					-- ImGui
					thirdparty_source_root .. "/imgui/"
				}
				files { 
					subsystems_source_root .. "Common.h",
					"%{prj.location}/**.h", "%{prj.location}/**.hpp", 
					"%{prj.location}/**.cpp",
					"%{prj.location}/*.ini",
				}

				links(libraries_to_link)

				filter "configurations:*Release*"
					defines("ENGINE_RELEASE")
					optimize "On"

				filter "configurations:*Debug*"
					defines("ENGINE_DEBUG")
					symbols "On"
					buildoptions {"/Od /EHsc /W4 /D_DEBUG /MDd" }

				filter "configurations:*VK*"
					includedirs(os.getenv("VULKAN_SDK") .. "/Include")
					libdirs(os.getenv("VULKAN_SDK") .. "/Lib")
					links("vulkan-1")
					defines("ENGINE_CONFIG_VULKAN")

				filter "configurations:*DX12*"
					defines("ENGINE_CONFIG_DX12")

	end

	-- Run premake scripts for thirdparty libs
	thirdparty_premake_scripts = { "imgui.lua" } -- premake scripts for thirdparty libs located in engine root
	for i, script in ipairs(thirdparty_premake_scripts) do
		include(script)
	end

	-- Generates a Visual Studio Project for each engine subsystem. Each subsystem is a static library.
	for i, name in ipairs(subsystems) do
		local location = subsystems_source_root .. "/%{prj.name}/"
		local kind = "StaticLib"
		generate_project(kind, name, location, {})
	end

	-- Generates a Visual Studio Project for each engine project. Each project is a console app.

	for i, name in ipairs(projects) do
		local kind = "ConsoleApp"
		local location = projects_source_root .. "/%{prj.name}/"
		generate_project(kind, name, location, { subsystems, "imgui" }) -- Projects are linked against the subsystems static libraries
	end
