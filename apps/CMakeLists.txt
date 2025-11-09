# Example applications

# Thermal overlay demo
add_executable(thermal_demo
    thermal_overlay_demo/thermal_demo.cpp
)
target_link_libraries(thermal_demo
    PRIVATE vision360
    ${OpenCV_LIBS}
)

# Real-time stitching demo
add_executable(vision360_live
    real_time_stitching/vision360_live.cpp
)
target_link_libraries(vision360_live
    PRIVATE vision360
    ${OpenCV_LIBS}
)

# Calibration tool
add_executable(calibrate_camera
    calibration_tool/calibrate_camera.cpp
)
target_link_libraries(calibrate_camera
    PRIVATE vision360
    ${OpenCV_LIBS}
)

# Benchmark suite
add_executable(vision360_bench
    benchmark/benchmark.cpp
)
target_link_libraries(vision360_bench
    PRIVATE vision360
    ${OpenCV_LIBS}
)

# Installation
install(TARGETS thermal_demo vision360_live calibrate_camera vision360_bench
    RUNTIME DESTINATION bin
)
