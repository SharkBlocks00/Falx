cmake_minimum_required(VERSION 3.20)
project(Falx VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(EmbedStdlib)

# Every .cpp under src/ is part of the interpreter; re-run CMake automatically when files are added.
file(GLOB_RECURSE FALX_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM FALX_SOURCES "${PROJECT_SOURCE_DIR}/src/main.cpp")

falx_embed_stdlib(FALX_STDLIB_SOURCE)

add_library(falx_core STATIC ${FALX_SOURCES} ${FALX_STDLIB_SOURCE}
        src/runtime/objects/CycleGuard.h)
target_include_directories(falx_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(falx_core PRIVATE FALX_TESTS_DIR="${PROJECT_SOURCE_DIR}/tests")

if(MSVC)
    target_compile_options(falx_core PUBLIC /W4 /permissive- /utf-8 /EHsc)
else()
    target_compile_options(falx_core PUBLIC -Wall -Wextra)
endif()

add_executable(falx src/main.cpp
        src/runtime/objects/CycleGuard.h)
target_link_libraries(falx PRIVATE falx_core)

# Give the main thread a generous stack for the waking tree interpreter (Linux already has 8 MB).
if(MSVC)
    target_link_options(falx PRIVATE /STACK:33554432)
elseif(WIN32)
    target_link_options(falx PRIVATE -Wl,--stack,33554432)
endif()

# Keep the language suite in one process: its own summary provides the precise
# per-script counts, while CTest supplies the aggregate pass/fail result.
enable_testing()
add_test(NAME falx-language-tests
         COMMAND falx test --dir "${PROJECT_SOURCE_DIR}/tests"
         WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}")

install(TARGETS falx RUNTIME DESTINATION bin)
