# GfxApp

Work in progress Vulkan renderer with a thin abstraction, focusing on engine features rather than rendering techniques for now.

## Instructions
* git clone
* git submodule update --init
* Run GenerateSolutionVS26.bat to generate the Visual Studio 2026 solution
* Run Clean-Build.bat to build the solution
* In Visual Studio, go to "Projects" folder and set "SceneGraph" project as default project and run. You should see Sponza rendered, ImGui interface with Scene Hierarchy and a skeletal mesh animated.
* ZSQD to move around, left click to orbit the camera
* By default the app is in Debug mode with validation layers enabled

## Features
* Small graphics API abstraction in Core/Source/Graphics/RenderBackend, implemented with VulkanRenderBackend.cpp
* glTF mesh loading and rendering
* Naive skinned mesh animation
* Naive scene graph for glTF nodes transforms
* Forward renderer
* Orbit camera
* Can add Point light / Directional light / Spot lights to the scene with the Scene/Create Panel 
* Mipmapping
* Allows selection of scene elements and transform with gizmos




