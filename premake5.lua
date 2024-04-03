workspace "Engine"
	configurations { "Debug", "Release" }
	architecture "x64"

lib_dir = "./Source/Engine/"

local libs = os.matchdirs(lib_dir .. "*")
for i, lib in ipairs(libs) do
    project(lib)
		kind "StaticLib"
		language "C++"
		cppdialect "C++20"

		targetdir (_WORKING_DIR .. "/Build/Bin/%{cfg.buildcfg}-%{cfg.architecture}")
		objdir (_WORKING_DIR .. "./Build/Obj/%{cfg.buildcfg}-%{cfg.architecture}/%{prj.name}/")

		location(lib_dir .. "/%{prj.name}/")
		files { 
			"%{prj.location}/**.h", "%{prj.location}/**.hpp", 
			"%{prj.location}/**.cpp",
			"%{prj.location}/*.ini",
		}

		filter "configurations:Debug"
			symbols "On"

		filter "configurations:Release"
			optimize "On"

	printf("Generating %s", lib)
end


