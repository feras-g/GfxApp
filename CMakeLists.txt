cmake_minimum_required(VERSION 3.10)

project(GfxEngine CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_COMPILE_WARNING_AS_ERROR ON)

add_library(GfxEngineCore STATIC)

file(GLOB_RECURSE CORE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Core/Source/*.cpp")
file(GLOB_RECURSE CORE_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/Core/Include/*.h*")
file(GLOB_RECURSE THIRDPARTY_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/*.h*")

if(WIN32)
    file(GLOB IMGUI_SOURCES 
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/imgui/*.cpp" 
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/imgui/backends/imgui_impl_win32.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/imgui/backends/imgui_impl_vulkan.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/ImGuizmo/*.cpp"
    )
endif()

# https://cmake.org/cmake/help/latest/module/FindVulkan.html
find_package(Vulkan REQUIRED dxc REQUIRED)
add_definitions(-DENGINE_PLATFORM_VULKAN)
add_definitions(-D_CRT_SECURE_NO_WARNINGS)

if(Vulkan_FOUND)
    message(STATUS "Vulkan_INCLUDE_DIRS = ${Vulkan_INCLUDE_DIRS}")
    message(STATUS "Vulkan_LIBRARIES = ${Vulkan_LIBRARIES}")
endif()

target_include_directories(GfxEngineCore 
    PUBLIC 
        "${CMAKE_CURRENT_SOURCE_DIR}/Core/Include"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/glm/"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/spdlog/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/imgui"
        ${Vulkan_INCLUDE_DIRS}
)

target_compile_definitions(GfxEngineCore
    PUBLIC
        $<$<CONFIG:Debug>:ENGINE_DEBUG_BUILD>
        $<$<CONFIG:Release>:ENGINE_RELEASE_BUILD>
)

target_sources(GfxEngineCore
    PRIVATE
        ${CORE_SOURCES}
        ${IMGUI_SOURCES}
    PUBLIC
        FILE_SET HEADERS
        FILES
            ${CORE_HEADERS}
            ${THIRDPARTY_HEADERS}
)

target_link_libraries(GfxEngineCore
    ${Vulkan_LIBRARIES}
    ${Vulkan_dxc_LIBRARY}
)

add_subdirectory(Projects)