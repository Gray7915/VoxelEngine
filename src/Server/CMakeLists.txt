file(GLOB_RECURSE SERVER_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp)

add_executable(VoxelServer ${SERVER_SOURCES})

target_include_directories(VoxelServer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(VoxelServer PRIVATE Shared)