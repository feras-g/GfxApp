workspace "Engine"
	configurations { "Debug", "Release" }
	platforms { "Win64Vulkan", "Win64D3D12" }

	architecture "x64"

	corelib_name = "EngineCore"
	subsystems_source_root = "./Source/Core/"
	thirdparty_source_root = "./Source/ThirdParty/"
	projects_source_root = "./Source/Projects/"

	os.chdir(projects_source_root)
	projects = os.matchdirs("*")
	os.chdir(_WORKING_DIR)

	function generate_project(project_kind, project_name, project_location, libraries_to_link)
		printf("Generating %s : %s", project_kind, project_name)
			project(project_name)
				kind(project_kind)
				language "C++"
				cppdialect "C++20"
				warnings "Extra"
				
				targetdir (_WORKING_DIR .. "/Build/Bin/%{cfg.platform}%{cfg.buildcfg}-%{cfg.architecture}/%{prj.name}/")
				objdir (_WORKING_DIR .. "./Build/Obj/%{cfg.platform}%{cfg.buildcfg}-%{cfg.architecture}/%{prj.name}/")
				debugdir "./"
				location(project_location)
				includedirs{
					"Source/",
					thirdparty_source_root .. "glm/", -- GLM
					thirdparty_source_root .. "spdlog/include", -- spdlog
					os.getenv("VULKAN_SDK") .. "/Include", -- Vulkan
					thirdparty_source_root .. "/imgui/", -- ImGui
					thirdparty_source_root .. "/dxc_2024_07_31/inc", -- Dxcompiler
					thirdparty_source_root .. "/stb",
					thirdparty_source_root .. "/ImGuiColorTextEdit",
					thirdparty_source_root .. "/ImGuizmo"
				}
				files { 
					"%{prj.location}/**.h", "%{prj.location}/**.hpp", 
					"%{prj.location}/**.cpp",
					"%{prj.location}/*.ini",
					thirdparty_source_root .. "/ImGuiColorTextEdit/TextEditor.cpp",
					thirdparty_source_root .. "/ImGuizmo/*.cpp",
				}

				links(libraries_to_link)

				defines("GLM_ENABLE_EXPERIMENTAL")

				filter "configurations:Release"
					defines("ENGINE_RELEASE_BUILD")
					optimize "On"

				filter "configurations:Debug"
					defines("ENGINE_DEBUG_BUILD")
					symbols "On"
					buildoptions { "/Od /EHsc /W4 /D_DEBUG /MDd" }

				filter "platforms:Win64Vulkan"
					includedirs(os.getenv("VULKAN_SDK") .. "/Include")
					libdirs(os.getenv("VULKAN_SDK") .. "/Lib")
					links("vulkan-1")
					defines("ENGINE_PLATFORM_VULKAN", "NOMINMAX")

				filter "configurations:Win64D3D12"
					defines("ENGINE_PLATFORM_D3D12", "NOMINMAX")

	end

	-- Run premake scripts for thirdparty libs
	thirdparty_premake_scripts = { "imgui.lua" } -- premake scripts for thirdparty libs located in engine root
	for i, script in ipairs(thirdparty_premake_scripts) do
		group("ThirdParty")
		include(script)
	end

	-- Generates a Visual Studio Project for the engine's main library.
	group("Engine")
	dxcompiler_lib_path = thirdparty_source_root .. "dxc_2024_07_31/lib/x64/dxcompiler.lib"
	generate_project("StaticLib", corelib_name, subsystems_source_root, { dxcompiler_lib_path })

	-- Generates a Visual Studio Project for each engine project. Each project is a console app.

	group("Projects")
	for i, name in ipairs(projects) do
		local kind = "ConsoleApp"
		local location = projects_source_root .. "/%{prj.name}/"
		generate_project(kind, name, location, { corelib_name, "imgui" }) -- Projects are linked against the subsystems static libraries
	end
