cmake_minimum_required(VERSION 3.16)

project(pushk2pre2spc VERSION 0.2.0 LANGUAGES CXX)

# App version header generated from version.h.in (single source: project() VERSION above)
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/version_pushk2pre2spc.h"
)

# System-wide installation paths (CMAKE_INSTALL_BINDIR)
include(GNUInstallDirs)

# Compilation options
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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

# Executable file (explicit source list: no GLOB)
add_executable(${PROJECT_NAME}
    src/main.cpp
    src/misc/fileio.cpp
    src/mods/argspars/argspars.cpp
    src/mods/memarrblk/memarrblk.cpp
    src/mods/fingerprint/fingerprint.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

# Compiler warnings for project sources only
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
elseif(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE vhlib_platform vhlib_args)

# CLI test suite (Python unittest) via CTest
include(CTest)
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_Interpreter_FOUND)
        add_test(NAME cli_tests
            COMMAND ${CMAKE_COMMAND} -E env
                    "PUSHK2PRE2SPC=$<TARGET_FILE:${PROJECT_NAME}>"
                    ${Python3_EXECUTABLE} -m unittest discover -s "${PROJECT_SOURCE_DIR}/tests")
        set_tests_properties(cli_tests PROPERTIES
            WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
            TIMEOUT 120)
    else()
        message(STATUS "Python3 not found: CLI tests are disabled")
    endif()
endif()

# System-wide installation
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
