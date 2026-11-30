include(FetchContent)

# System packages are preferred when present (CMake 3.24 FIND_PACKAGE_ARGS),
# otherwise the sources are downloaded at configure time.

set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)

FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    TRUE
    FIND_PACKAGE_ARGS NAMES glm)

FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE
    FIND_PACKAGE_ARGS 3.3 NAMES glfw3)

FetchContent_MakeAvailable(glm glfw)

if(OVERLOADED_ENABLE_AUDIO)
    # miniaudio is a single header. SOURCE_SUBDIR points at a folder that does
    # not exist so that only the download happens, no add_subdirectory.
    FetchContent_Declare(miniaudio
        GIT_REPOSITORY https://github.com/mackron/miniaudio.git
        GIT_TAG        0.11.21
        GIT_SHALLOW    TRUE
        SOURCE_SUBDIR  doesNotExist)
    FetchContent_MakeAvailable(miniaudio)
    add_library(miniaudio INTERFACE)
    target_include_directories(miniaudio SYSTEM INTERFACE "${miniaudio_SOURCE_DIR}")
endif()
