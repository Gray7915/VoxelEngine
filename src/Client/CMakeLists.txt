# Everything under src/ that isn't Shared or Server, since the client files haven't moved yet
file(GLOB_RECURSE CLIENT_SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
list(FILTER CLIENT_SOURCES EXCLUDE REGEX "/src/(Shared|Server)/")


add_executable(VulkanEngine ${CLIENT_SOURCES})


target_include_directories(VulkanEngine PRIVATE
    ${PROJECT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${PROJECT_SOURCE_DIR}/external
    ${PROJECT_SOURCE_DIR}/external/nlohmann
)

target_link_libraries(VulkanEngine PRIVATE
    Shared
    Vulkan::Vulkan
    glfw
    glm::glm
)

target_link_libraries(VoxelServer PRIVATE Shared)

target_compile_definitions(VulkanEngine PRIVATE
    VULKAN_HPP_NO_STRUCT_CONSTRUCTORS=1
    VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
    GLM_FORCE_DEPTH_ZERO_TO_ONE
    SHADER_DIR="${PROJECT_SOURCE_DIR}/shaders"
)