cmake_minimum_required(VERSION 3.20 FATAL_ERROR)

# Project configuration
project(CUDAAdvisor
    VERSION 2.0.0
    DESCRIPTION "Modern LLVM-based Runtime Profiling Tool for CUDA"
    LANGUAGES CXX
)

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build type configuration
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# LLVM configuration
find_package(LLVM REQUIRED CONFIG)

# Check LLVM version
if(LLVM_VERSION VERSION_LESS "15.0")
    message(FATAL_ERROR "CUDAAdvisor requires LLVM 15.0 or later (found ${LLVM_VERSION})")
endif()

message(STATUS "Found LLVM ${LLVM_VERSION}")
message(STATUS "Using LLVMConfig.cmake in: ${LLVM_DIR}")

# Include LLVM directories
include_directories(${LLVM_INCLUDE_DIRS})
separate_arguments(LLVM_DEFINITIONS_LIST NATIVE_COMMAND ${LLVM_DEFINITIONS})
add_definitions(${LLVM_DEFINITIONS_LIST})

# CUDA support (optional)
find_package(CUDA QUIET)
if(CUDA_FOUND)
    message(STATUS "CUDA found: ${CUDA_VERSION}")
    add_definitions(-DHAVE_CUDA)
else()
    message(STATUS "CUDA not found - building without CUDA support")
endif()

# Project options
option(CUDA_ADVISOR_BUILD_SHARED "Build shared library" ON)
option(CUDA_ADVISOR_BUILD_STATIC "Build static library" ON)
option(CUDA_ADVISOR_BUILD_TESTS "Build test programs" ON)
option(CUDA_ADVISOR_ENABLE_DEBUG "Enable debug output" OFF)
option(CUDA_ADVISOR_ENABLE_ASAN "Enable AddressSanitizer" OFF)

# Debug configuration
if(CUDA_ADVISOR_ENABLE_DEBUG)
    add_definitions(-DCUDA_ADVISOR_DEBUG)
endif()

# Sanitizer configuration
if(CUDA_ADVISOR_ENABLE_ASAN)
    add_compile_options(-fsanitize=address -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address)
endif()

# Source files
set(CUDA_ADVISOR_SOURCES
    src/CUDAAdvisor.cpp
)

set(CUDA_ADVISOR_HEADERS
    include/CUDAAdvisor.h
)

# Create library target
if(CUDA_ADVISOR_BUILD_SHARED)
    add_library(cuda_advisor_shared SHARED ${CUDA_ADVISOR_SOURCES} ${CUDA_ADVISOR_HEADERS})
    target_include_directories(cuda_advisor_shared
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    target_link_libraries(cuda_advisor_shared PUBLIC LLVM)
    set_target_properties(cuda_advisor_shared PROPERTIES
        OUTPUT_NAME "cuda_advisor"
        VERSION ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}
    )
endif()

if(CUDA_ADVISOR_BUILD_STATIC)
    add_library(cuda_advisor_static STATIC ${CUDA_ADVISOR_SOURCES} ${CUDA_ADVISOR_HEADERS})
    target_include_directories(cuda_advisor_static
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:include>
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    target_link_libraries(cuda_advisor_static PUBLIC LLVM)
    set_target_properties(cuda_advisor_static PROPERTIES
        OUTPUT_NAME "cuda_advisor"
    )
endif()

# Create an alias for easier usage
if(CUDA_ADVISOR_BUILD_SHARED)
    add_library(cuda_advisor::cuda_advisor ALIAS cuda_advisor_shared)
elseif(CUDA_ADVISOR_BUILD_STATIC)
    add_library(cuda_advisor::cuda_advisor ALIAS cuda_advisor_static)
endif()

# Test programs
if(CUDA_ADVISOR_BUILD_TESTS)
    add_subdirectory(tests)
endif()

# Documentation
find_package(Doxygen QUIET)
if(DOXYGEN_FOUND)
    set(DOXYGEN_PROJECT_NAME "CUDAAdvisor")
    set(DOXYGEN_PROJECT_VERSION ${PROJECT_VERSION})
    set(DOXYGEN_PROJECT_DESCRIPTION ${PROJECT_DESCRIPTION})
    set(DOXYGEN_INPUT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
    set(DOXYGEN_OUTPUT_DIR ${CMAKE_CURRENT_BINARY_DIR}/docs)

    doxygen_add_docs(cuda_advisor_docs
        ${DOXYGEN_INPUT_DIR}
        COMMENT "Generate documentation"
    )
endif()

# Installation
include(GNUInstallDirs)

# Install headers
install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.h"
)

# Install libraries
if(CUDA_ADVISOR_BUILD_SHARED)
    install(TARGETS cuda_advisor_shared
        EXPORT cuda_advisor_targets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

if(CUDA_ADVISOR_BUILD_STATIC)
    install(TARGETS cuda_advisor_static
        EXPORT cuda_advisor_targets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )
endif()

# Install CMake configuration files
install(EXPORT cuda_advisor_targets
    FILE cuda_advisorTargets.cmake
    NAMESPACE cuda_advisor::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cuda_advisor
)

include(CMakePackageConfigHelpers)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/cuda_advisorConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/cuda_advisorConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cuda_advisor
    PATH_VARS
        CMAKE_INSTALL_INCLUDEDIR
        CMAKE_INSTALL_LIBDIR
)

write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/cuda_advisorConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/cuda_advisorConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/cuda_advisorConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/cuda_advisor
)

# Generate and install pkg-config file
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/cuda_advisor.pc.in
    ${CMAKE_CURRENT_BINARY_DIR}/cuda_advisor.pc
    @ONLY
)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/cuda_advisor.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
)

# Print configuration summary
message(STATUS "")
message(STATUS "CUDAAdvisor Configuration Summary:")
message(STATUS "==================================")
message(STATUS "Version: ${PROJECT_VERSION}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Shared library: ${CUDA_ADVISOR_BUILD_SHARED}")
message(STATUS "Static library: ${CUDA_ADVISOR_BUILD_STATIC}")
message(STATUS "Tests: ${CUDA_ADVISOR_BUILD_TESTS}")
message(STATUS "Debug output: ${CUDA_ADVISOR_ENABLE_DEBUG}")
message(STATUS "AddressSanitizer: ${CUDA_ADVISOR_ENABLE_ASAN}")
if(CUDA_FOUND)
    message(STATUS "CUDA support: ${CUDA_VERSION}")
else()
    message(STATUS "CUDA support: Disabled")
endif()
message(STATUS "LLVM version: ${LLVM_VERSION}")
message(STATUS "Install prefix: ${CMAKE_INSTALL_PREFIX}")
message(STATUS "")
