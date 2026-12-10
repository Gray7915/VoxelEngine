file(GLOB_RECURSE SHARED_HEADERS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/*.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/*.inl
    ${CMAKE_CURRENT_SOURCE_DIR}/*.h
)

add_library(Shared INTERFACE)
target_sources(Shared INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
    FILES ${SHARED_HEADERS}
)

target_include_directories(Shared INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Shared INTERFACE glm::glm GameNetworkingSockets::GameNetworkingSockets)
target_compile_features(Shared INTERFACE cxx_std_20)