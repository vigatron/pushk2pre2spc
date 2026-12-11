cmake_minimum_required(VERSION 3.16)

project(pushk2pre2spc VERSION 0.2.0 LANGUAGES CXX)

# App version header generated from version.h.in (single source: project() VERSION above)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/version_pushk2pre2spc.h"
)

include_directories(${CMAKE_SOURCE_DIR}/src
                    ${CMAKE_SOURCE_DIR}/src/mods
                    ${CMAKE_SOURCE_DIR}/src/misc)


# Compilation options
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Sources
file(GLOB_RECURSE source_list
    src/*.cpp
    src/*.hpp
	src/mods/*
	src/misc/*
)

# External submodules from src/extmods must never be compiled as
# part of this executable (they are separate vhlib_platform / vhlib_args targets)
list(FILTER source_list EXCLUDE REGEX ".*/extmods/.*")

# External submodule: vhlibplatform (STATIC target vhlib_platform)
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/extmods/vhlibplatform/CMakeLists.txt")
    message(FATAL_ERROR
        "Submodule src/extmods/vhlibplatform is not initialized. "
        "Run: git submodule update --init --recursive")
endif()
add_subdirectory(src/extmods/vhlibplatform)

# External submodule: vhlibargs (header-only, INTERFACE target vhlib_args)
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/extmods/vhlibargs/CMakeLists.txt")
    message(FATAL_ERROR
        "Submodule src/extmods/vhlibargs is not initialized. "
        "Run: git submodule update --init --recursive")
endif()
add_subdirectory(src/extmods/vhlibargs)

# Executable file
add_executable(${PROJECT_NAME} ${source_list})
target_link_libraries(${PROJECT_NAME} PRIVATE vhlib_platform vhlib_args)
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")


# System-wide installation
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

# python3 -m unittest discover -s tests
