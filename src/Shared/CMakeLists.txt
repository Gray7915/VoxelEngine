add_library(Shared INTERFACE)

target_sources(Shared INTERFACE
    FILE_SET HEADERS
    BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
    FILES
        utils/Constants.hpp
        utils/Direction.hpp
        utils/types.hpp
)

target_include_directories(Shared INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Shared INTERFACE glm::glm)
target_compile_features(Shared INTERFACE cxx_std_20)