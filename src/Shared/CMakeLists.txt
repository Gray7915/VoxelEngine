# src/Shared/CMakeLists.txt
file(GLOB_RECURSE SHARED_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp
)
file(GLOB_RECURSE SHARED_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/*.inl
    ${CMAKE_CURRENT_SOURCE_DIR}/*.h
)

add_library(Shared STATIC ${SHARED_SOURCES})
target_sources(Shared PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
    FILES ${SHARED_HEADERS}
)

target_include_directories(Shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Shared PUBLIC
    glm::glm
    GameNetworkingSockets::GameNetworkingSockets
)
target_compile_features(Shared PUBLIC cxx_std_20)

# Keep glm configured identically everywhere that sees shared types
target_compile_definitions(Shared PUBLIC GLM_FORCE_DEPTH_ZERO_TO_ONE)