cmake_minimum_required(VERSION 3.25)#set(CMAKE_BUILD_TYPE Debug)
project(VulkanEngine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(SLANGC_EXECUTABLE "C:/VulkanSDK/1.4.363.1/bin/slangc.exe")
set(SHADER_SLANG_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/shaders/shader.slang"
)
# Find dependencies
find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
add_subdirectory(src/Shared)
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
list(FILTER SOURCES EXCLUDE REGEX "/src/Shared/")
# Executable
add_executable(VulkanEngine
    ${SOURCES}
)

# Include directories
target_include_directories(VulkanEngine PRIVATE
     ${PROJECT_SOURCE_DIR}/src
     ${PROJECT_SOURCE_DIR}/external
     ${PROJECT_SOURCE_DIR}/external/nlohmann
)

# Link libraries
target_link_libraries(VulkanEngine PRIVATE
    Shared 
    Vulkan::Vulkan
    glfw
    glm::glm
)

target_compile_definitions(VulkanEngine PRIVATE
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1   # makes vk::ApplicationInfo etc. aggregates, so designated initializers work
    VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
    GLM_FORCE_DEPTH_ZERO_TO_ONE           # Vulkan depth range is 0..1
    SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
)

function (add_slang_shader_target TARGET)
  cmake_parse_arguments ("SHADER" "" "" "SOURCES" ${ARGN})
  set (SHADERS_DIR ${CMAKE_CURRENT_LIST_DIR}/shaders)
  set (ENTRY_POINTS -entry vertMain -entry fragMain)
  add_custom_command (
          OUTPUT ${SHADERS_DIR}
          COMMAND ${CMAKE_COMMAND} -E make_directory ${SHADERS_DIR}
  )
  add_custom_command (
          OUTPUT  ${SHADERS_DIR}/slang.spv
          COMMAND ${SLANGC_EXECUTABLE} ${SHADER_SOURCES} -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name ${ENTRY_POINTS} -o slang.spv
          WORKING_DIRECTORY ${SHADERS_DIR}
          DEPENDS ${SHADERS_DIR} ${SHADER_SOURCES}
          COMMENT "Compiling Slang Shaders"
          VERBATIM
  )
  add_custom_target (${TARGET} DEPENDS ${SHADERS_DIR}/slang.spv)
endfunction()

add_slang_shader_target(foo SOURCES ${SHADER_SLANG_SOURCES})
add_dependencies(VulkanEngine foo)