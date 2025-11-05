# GfxApp

Work in progress Vulkan renderer with a thin abstraction, focusing on engine features rather than rendering techniques for now.

## Instructions
* git clone
* git submodule update --init
* Run GenVS22.bat to generate the Visual Studio 2022 solution
* In Visual Studio, go to "Projects" folder and set "SceneGraph" project as default project and run. You should see Sponza rendered, ImGui interface with Scene Hierarchy and a skeletal mesh animated.
* ZSQD to move around, left click to orbit the camera
* By default the app is in Debug mode with validation layers enabled

## Features
* Small Vulkan abstraction
* glTF mesh loading and rendering
* Naive skinned mesh animation
* Naive scene graph for glTF nodes transforms
* Forward renderer
* Orbit camera
* Can add Point light / Directional light / Spot lights to the scene with the Scene/Create Panel 
* Mipmapping
* Allows selection of scene elements and transform with gizmos



