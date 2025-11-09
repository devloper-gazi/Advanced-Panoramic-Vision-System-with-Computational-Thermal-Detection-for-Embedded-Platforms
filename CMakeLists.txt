cmake_minimum_required(VERSION 3.16)
project(Advanced360VisionSystem VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Build options
option(BUILD_SHARED_LIBS "Build shared libraries" ON)
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_EXAMPLES "Build example applications" ON)
option(ENABLE_SIMD "Enable SIMD optimizations" ON)
option(ENABLE_TFLITE "Enable TensorFlow Lite support" ON)
option(ENABLE_NCNN "Enable NCNN framework support" ON)
option(ENABLE_LIBCAMERA "Enable libcamera backend" ON)
option(ENABLE_OPENPNP "Enable OpenPnP-Capture backend" ON)
option(ENABLE_PTP "Enable IEEE 1588 PTP synchronization" ON)

# Platform detection
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm.*)")
    set(TARGET_ARCH "ARM")
    message(STATUS "Target architecture: ARM/AARCH64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)")
    set(TARGET_ARCH "X86_64")
    message(STATUS "Target architecture: x86_64")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "^(i.86|x86)")
    set(TARGET_ARCH "X86")
    message(STATUS "Target architecture: x86")
endif()

# Compiler optimizations
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    if(TARGET_ARCH STREQUAL "ARM")
        # ARM NEON optimizations for Raspberry Pi 5 / Jetson
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=armv8-a -mtune=cortex-a76 -mfpu=neon-fp-armv8 -ftree-vectorize")
    elseif(TARGET_ARCH STREQUAL "X86_64")
        # x86-64 AVX2 optimizations
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native -mavx2 -mfma -ftree-vectorize")
    endif()

    # Additional optimizations
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -ffast-math -funroll-loops -fomit-frame-pointer")
endif()

# Find required packages
find_package(OpenCV 4.5 REQUIRED COMPONENTS core imgproc features2d calib3d stitching highgui video)
find_package(Threads REQUIRED)

# Optional dependencies
if(ENABLE_TFLITE)
    find_package(TensorflowLite)
    if(NOT TensorflowLite_FOUND)
        message(WARNING "TensorFlow Lite not found. Building without TFLite support.")
        set(ENABLE_TFLITE OFF)
    endif()
endif()

if(ENABLE_NCNN)
    find_package(ncnn)
    if(NOT ncnn_FOUND)
        message(WARNING "NCNN not found. Building without NCNN support.")
        set(ENABLE_NCNN OFF)
    endif()
endif()

if(ENABLE_LIBCAMERA)
    find_package(PkgConfig)
    if(PkgConfig_FOUND)
        pkg_check_modules(LIBCAMERA libcamera)
        if(NOT LIBCAMERA_FOUND)
            message(WARNING "libcamera not found. Building without libcamera support.")
            set(ENABLE_LIBCAMERA OFF)
        endif()
    else()
        set(ENABLE_LIBCAMERA OFF)
    endif()
endif()

if(ENABLE_PTP)
    find_package(PkgConfig)
    if(PkgConfig_FOUND)
        pkg_check_modules(LIBPTP libptp)
        if(NOT LIBPTP_FOUND)
            message(WARNING "libptp not found. Building without PTP support.")
            set(ENABLE_PTP OFF)
        endif()
    else()
        set(ENABLE_PTP OFF)
    endif()
endif()

# SIMDe for portable SIMD
if(ENABLE_SIMD)
    include(FetchContent)
    FetchContent_Declare(
        simde
        GIT_REPOSITORY https://github.com/simd-everywhere/simde.git
        GIT_TAG v0.8.2
    )
    FetchContent_MakeAvailable(simde)
endif()

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)

if(ENABLE_SIMD)
    include_directories(${simde_SOURCE_DIR})
endif()

# Generate config header
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/include/core/config.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/include/core/config.hpp
)
include_directories(${CMAKE_CURRENT_BINARY_DIR}/include)

# Source files
add_subdirectory(src)

# Applications
if(BUILD_EXAMPLES)
    add_subdirectory(apps)
endif()

# Tests
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Installation
install(DIRECTORY include/ DESTINATION include/vision360)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/include/core/config.hpp
        DESTINATION include/vision360/core)

# Package configuration
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/Vision360ConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/Vision360ConfigVersion.cmake"
    DESTINATION lib/cmake/Vision360
)
