cmake_minimum_required(VERSION 3.10)

file(GLOB PROJECT_FOLDERS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} *)

foreach(PROJECT_NAME ${PROJECT_FOLDERS})
		if(IS_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME})
			message(STATUS ${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME})

			file(GLOB PROJECT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/${PROJECT_NAME}/*.cpp")

			add_executable(${PROJECT_NAME})

			set_target_properties(${PROJECT_NAME} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/..")

			target_sources(${PROJECT_NAME}
				PRIVATE
					${PROJECT_SOURCES}
			)

			target_include_directories(${PROJECT_NAME}
				PUBLIC 
					"${CMAKE_CURRENT_SOURCE_DIR}/../Core/Include"
					"${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/"
					"${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/glm/"
					"${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/spdlog/include"
					"${CMAKE_CURRENT_SOURCE_DIR}/../ThirdParty/imgui"
					${Vulkan_INCLUDE_DIRS}
			)

			target_link_libraries(${PROJECT_NAME}
				${Vulkan_LIBRARIES}
				GfxEngineCore
			)
		endif()
endforeach()
