set(FETCHCONTENT_BASE_DIR ${CMAKE_SOURCE_DIR}/external)

include(FetchContent)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
)

FetchContent_MakeAvailable(raylib)

add_library(ExternalLibrary INTERFACE)
target_link_libraries(ExternalLibrary INTERFACE raylib)
