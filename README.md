# GfxApp

Work in progress Vulkan renderer with an abstraction, written in C++20.

![Sponza with an animated character, normal mapping and dynamic lights](Docs/Sponza.jpg)

## Features

**Rendering**
* Forward renderer with point, directional and spot lights
* Normal mapping, using the tangents stored in the glTF files
* Skinned mesh animation
* Bindless textures (descriptor indexing)
* Mipmap generation in a compute shader

**Engine**
* Graphics API abstraction in `Core/Source/Graphics/RenderBackend`, implemented for Vulkan 1.3 (dynamic rendering, synchronization2)
* glTF loading: meshes, materials, node hierarchy, skins and animations
* Scene graph for node transforms
* HLSL shaders compiled to SPIR-V at runtime with DXC, and recompiled from the app without restarting

**Tools**
* Scene inspector to select nodes and edit their transform and light properties
* Gizmos to move, rotate and scale the selected node
* Orbit and first person cameras

![Scene inspector and gizmo](Docs/SceneInspector.jpg)

## Build and run

Requirements: Windows, Visual Studio 2026, CMake and a recent [Vulkan SDK](https://vulkan.lunarg.com/). The other dependencies are included in `ThirdParty`.

1. Clone the repository
2. Run `GenerateSolutionVS26.bat` to generate the Visual Studio 2026 solution
3. Run `Build.bat`, or build from Visual Studio
4. In Visual Studio, open the "Projects" folder, set `SceneGraph` as the startup project and run it

You should see Sponza, an animated character and the ImGui interface. By default the app is in Debug mode with validation layers enabled.

## Controls

| Input | Action |
| --- | --- |
| Z / Q / S / D | Move the camera |
| Space / Shift | Move the camera up / down |
| Left mouse drag, arrow keys | Rotate the camera |
| W / E / R | Move / rotate / scale gizmo |
| Create > Light menu | Add a point or spot light |

## Assets

Sponza (Crytek) and [CesiumMan](https://github.com/KhronosGroup/glTF-Sample-Assets/tree/main/Models/CesiumMan) (Cesium) are sample models used for testing.
