# Source files for Vision360 library

# Core sources
set(CORE_SOURCES
    core/utils.cpp
)

# HAL sources
set(HAL_SOURCES
    hal/camera_factory.cpp
    hal/opencv_backend.cpp
)

if(ENABLE_LIBCAMERA)
    list(APPEND HAL_SOURCES hal/libcamera_backend.cpp)
endif()

# Stitching sources
set(STITCHING_SOURCES
    stitching/feature_detector.cpp
    stitching/homography_estimator.cpp
    stitching/multi_band_blender.cpp
)

# Optimization sources
set(OPTIMIZATION_SOURCES
    optimization/simd_image_ops.cpp
)

# ML sources
set(ML_SOURCES
    ml/model_interface.cpp
)

if(ENABLE_TFLITE)
    list(APPEND ML_SOURCES ml/tflite_detector.cpp)
endif()

if(ENABLE_NCNN)
    list(APPEND ML_SOURCES ml/ncnn_detector.cpp)
endif()

# Enhancement sources
set(ENHANCEMENT_SOURCES
    enhancement/enhancement_pipeline.cpp
)

# Thermal sources
set(THERMAL_SOURCES
    thermal/thermal_mapper.cpp
    thermal/hsv_thermal.cpp
    thermal/clahe_processor.cpp
)

# Sync sources
set(SYNC_SOURCES
    sync/wifi_sync.cpp
)

if(ENABLE_PTP)
    list(APPEND SYNC_SOURCES sync/ptp_sync.cpp)
endif()

# Calibration sources
set(CALIBRATION_SOURCES
    calibration/zhang_calibrator.cpp
)

# Combine all sources
set(VISION360_SOURCES
    ${CORE_SOURCES}
    ${HAL_SOURCES}
    ${STITCHING_SOURCES}
    ${OPTIMIZATION_SOURCES}
    ${ML_SOURCES}
    ${ENHANCEMENT_SOURCES}
    ${THERMAL_SOURCES}
    ${SYNC_SOURCES}
    ${CALIBRATION_SOURCES}
)

# Create library
add_library(vision360 ${VISION360_SOURCES})

# Link dependencies
target_link_libraries(vision360
    PUBLIC
        ${OpenCV_LIBS}
        Threads::Threads
)

if(ENABLE_LIBCAMERA)
    target_link_libraries(vision360 PUBLIC ${LIBCAMERA_LIBRARIES})
    target_include_directories(vision360 PUBLIC ${LIBCAMERA_INCLUDE_DIRS})
endif()

if(ENABLE_TFLITE)
    target_link_libraries(vision360 PUBLIC tensorflow-lite)
endif()

if(ENABLE_NCNN)
    target_link_libraries(vision360 PUBLIC ncnn)
endif()

if(ENABLE_PTP)
    target_link_libraries(vision360 PUBLIC ${LIBPTP_LIBRARIES})
endif()

# Set include directories
target_include_directories(vision360
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_SOURCE_DIR}/include>
        $<BUILD_INTERFACE:${CMAKE_BINARY_DIR}/include>
        $<INSTALL_INTERFACE:include/vision360>
)

# Set compile features
target_compile_features(vision360 PUBLIC cxx_std_17)

# Installation
install(TARGETS vision360
    EXPORT Vision360Targets
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    RUNTIME DESTINATION bin
)
