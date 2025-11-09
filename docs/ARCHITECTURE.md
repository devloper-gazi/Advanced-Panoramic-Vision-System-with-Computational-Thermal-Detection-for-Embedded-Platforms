# System Architecture

## Overview

The Advanced 360° Vision System follows a modular, layered architecture that enables hardware-agnostic operation across ARM and x86 platforms while providing real-time panoramic stitching with thermal-like detection capabilities.

## Architecture Layers

### 1. Application Layer

**Purpose**: Hardware-agnostic algorithms and business logic

**Components**:
- **Stitching Pipeline**: ORB feature detection, FLANN matching, homography estimation
- **Thermal Mapping**: RGB-to-thermal transformation (HSV, CLAHE, ML-based)
- **ML Inference**: Object detection using YOLOv8-Nano
- **Enhancement**: Adaptive image processing (day/night/fog modes)

**Key Characteristics**:
- No hardware dependencies
- Platform-independent algorithms
- Modular, pluggable components
- Unit testable

### 2. Abstraction Layer

**Purpose**: Unified API over platform-specific implementations

**Components**:
- **Camera Interface**: Abstract camera control API
- **Platform Detector**: Runtime platform and backend detection
- **Camera Factory**: Factory pattern for backend instantiation
- **SIMD Abstraction**: Portable SIMD via SIMDe library

**Key Characteristics**:
- Factory pattern for runtime polymorphism
- Clean separation of interface and implementation
- Automatic platform detection
- Graceful fallback to compatible backends

### 3. Driver Layer

**Purpose**: Platform-specific camera and hardware drivers

**Components**:
- **libcamera Backend**: Modern Linux camera framework (RPi, Intel IPU, NXP i.MX8MP)
- **V4L2 Backend**: Video4Linux2 for legacy Linux cameras
- **OpenCV Backend**: Cross-platform fallback using cv::VideoCapture
- **OpenPnP Backend**: Unified wrapper over DirectShow/AVFoundation/V4L2

**Key Characteristics**:
- Conditional compilation based on platform
- Zero-copy buffer management where possible
- ISP pipeline control (libcamera)
- Hardware trigger support

### 4. Hardware Layer

**Purpose**: Direct hardware access and control

**Components**:
- **Camera Sensors**: Physical camera hardware
- **ISP (Image Signal Processor)**: On-chip image processing
- **DMA Controllers**: Direct memory access for efficient data transfer
- **TPU/NPU**: Hardware accelerators (Google Coral, Jetson GPU)

## Component Interaction Diagram

```
┌────────────────────────────────────────────────────────────┐
│                   Application Layer                        │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐  │
│  │Stitching │  │ Thermal  │  │    ML    │  │Enhancement│  │
│  │ Pipeline │  │ Mapping  │  │Inference │  │  Engine   │  │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬──────┘  │
└───────┼─────────────┼─────────────┼─────────────┼─────────┘
        │             │             │             │
┌───────┼─────────────┼─────────────┼─────────────┼─────────┐
│       │    Abstraction Layer      │             │         │
│  ┌────▼─────┐  ┌───▼──────┐  ┌───▼─────┐  ┌───▼──────┐  │
│  │  Camera  │  │  SIMD    │  │   ML    │  │ Platform │  │
│  │ Factory  │  │ Wrapper  │  │Wrapper  │  │ Detector │  │
│  └────┬─────┘  └──────────┘  └─────────┘  └──────────┘  │
└───────┼──────────────────────────────────────────────────┘
        │
┌───────▼──────────────────────────────────────────────────┐
│                   Driver Layer                            │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐ │
│  │libcamera │  │   V4L2   │  │  OpenCV  │  │ OpenPnP  │ │
│  │ Backend  │  │ Backend  │  │ Backend  │  │ Backend  │ │
│  └────┬─────┘  └────┬─────┘  └────┬─────┘  └────┬─────┘ │
└───────┼─────────────┼─────────────┼─────────────┼────────┘
        │             │             │             │
┌───────▼─────────────▼─────────────▼─────────────▼────────┐
│                   Hardware Layer                          │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐  ┌──────────┐ │
│  │  Camera  │  │   ISP    │  │   DMA    │  │ TPU/NPU  │ │
│  │ Sensors  │  │          │  │          │  │          │ │
│  └──────────┘  └──────────┘  └──────────┘  └──────────┘ │
└───────────────────────────────────────────────────────────┘
```

## Data Flow

### Frame Capture Pipeline

```
Camera → ISP → DMA → Driver Buffer → Camera Interface →
→ Application Buffer → Processing Pipeline → Output
```

**Optimization**: Zero-copy where supported (libcamera), memory-mapped buffers

### Stitching Pipeline

```
N Cameras → Feature Detection (ORB) → Feature Matching (FLANN) →
→ Homography Estimation (RANSAC) → Image Warping →
→ Multi-band Blending (Laplacian Pyramids) → Panorama
```

**Performance**:
- Feature detection: 500-2000 keypoints/image
- RANSAC iterations: <2000
- Reprojection error: <3.5 pixels
- Throughput: 18 fps for 6×1080p

### Thermal Pipeline

```
RGB Image → CLAHE Enhancement → Intensity Extraction →
→ HSV Mapping (Intensity→Hue) → Colormap Application →
→ Thermal-like Visualization
```

**Temperature Estimation**:
- HSV method: Linear intensity-to-temperature mapping
- ML method: Cross-spectral transformation network
- Material-based: Segmentation + learned temperature profiles

### ML Inference Pipeline

```
RGB Image → Preprocessing (Resize, Normalize) →
→ TFLite/NCNN Inference → Postprocessing (NMS) →
→ Detection Results
```

**Optimization**:
- INT8 quantization: 4× model size reduction, 3× speedup
- TPU acceleration: 16ms inference on Coral
- Multi-threading: 4-6 CPU threads

## Module Dependencies

### Core Dependencies
- **OpenCV 4.5+**: Image processing, stitching, calibration
- **C++17**: Modern C++ features, filesystem
- **CMake 3.16+**: Build system

### Optional Dependencies
- **libcamera**: Modern Linux camera support
- **TensorFlow Lite**: ML inference with INT8 quantization
- **NCNN**: ARM-optimized neural network inference
- **SIMDe**: Portable SIMD intrinsics
- **libptp**: IEEE 1588 Precision Time Protocol

## Scalability

### Single Camera → Multi-Camera Array

**1-6 Cameras (Embedded)**:
- Single-device processing
- Shared memory IPC
- Local stitching

**10-50 Cameras (Decentralized)**:
- Distributed processing nodes
- Message passing (ZeroMQ, DDS)
- Hierarchical stitching

**50+ Cameras (Industrial)**:
- Peer-to-peer collaboration
- Load balancing
- Cloud upload for global view

### Processing Distribution

```
Edge Devices (Cameras) → Edge Nodes (Raspberry Pi/Jetson) →
→ Aggregation Nodes → Central Server → Cloud Storage
```

## Memory Architecture

### Buffer Management

**Circular Buffers**:
- Frame queue: 3-5 frames per camera
- Bounded memory usage
- Lock-free where possible

**Memory Pools**:
- Pre-allocated image buffers
- SIMD-aligned allocations
- Zero-copy buffer sharing

### Memory Budget (Raspberry Pi 5, 8GB)

| Component | Memory Usage |
|-----------|--------------|
| 6× Frame Buffers (1080p) | ~36 MB |
| Stitching Pipeline | ~150 MB |
| ML Model (INT8) | ~5 MB |
| Inference Buffers | ~8 MB |
| Misc Overhead | ~50 MB |
| **Total** | **~250 MB** |

Remaining: ~1.75 GB for OS, applications, recording

## Thread Architecture

### Thread Pools

**Capture Threads**:
- 1 thread per camera
- Blocking I/O operations
- Frame callbacks to processing

**Processing Threads**:
- Feature detection: 4-6 threads (OpenCV parallel)
- SIMD operations: Vectorized loops
- ML inference: 4 threads (TFLite)

**Synchronization**:
- Mutex-protected frame queues
- Condition variables for signaling
- Atomic flags for state management

## Error Handling Strategy

### Error Propagation

**ErrorCode Enum**:
```cpp
enum class ErrorCode {
    SUCCESS = 0,
    CAMERA_NOT_FOUND,
    CALIBRATION_LOAD_FAILED,
    HOMOGRAPHY_ESTIMATION_FAILED,
    // ...
};
```

**Logging Levels**:
- DEBUG: Detailed trace
- INFO: Normal operation
- WARNING: Recoverable errors
- ERROR: Failures requiring attention
- FATAL: Unrecoverable errors

### Recovery Mechanisms

**Camera Failure**:
1. Detect camera disconnect
2. Attempt reconnection (3 retries, exponential backoff)
3. Fall back to remaining cameras
4. Log error and continue

**Stitching Failure**:
1. Insufficient features detected
2. Fall back to last valid homography
3. Increase feature count if persistent
4. Alert user if unrecoverable

## Security Considerations

### Data Protection

**Camera Access**:
- Require explicit user permissions
- Sandboxed camera access via HAL
- No raw device access from application layer

**Network Communication**:
- Encrypted sync messages (WiFi/PTP)
- TLS for cloud upload
- Certificate pinning

### Resource Limits

**CPU/Memory**:
- Configurable thread limits
- Memory budget enforcement
- Graceful degradation under load

**Storage**:
- Disk space monitoring
- Auto-cleanup of old recordings
- Configurable retention policies

## Extension Points

### Custom Backends

Register custom camera backend:
```cpp
auto factory = CameraFactory::getInstance();
factory->registerBackend("custom", []() {
    return std::make_unique<CustomCameraBackend>();
});
```

### Custom Thermal Mappers

Implement `ThermalMapper` interface:
```cpp
class CustomThermalMapper : public ThermalMapper {
    cv::Mat map(const cv::Mat& rgb) override {
        // Custom implementation
    }
};
```

### Custom ML Models

Implement `ModelInterface`:
```cpp
class CustomDetector : public ModelInterface {
    ErrorCode load(const std::string& modelPath,
                   const MLConfig& config) override {
        // Load custom model
    }
};
```

## Configuration Management

### YAML-based Configuration

**Hierarchical Structure**:
```yaml
system:
  name: "My System"
cameras:
  num_cameras: 4
  resolution: {width: 1920, height: 1080}
stitching:
  num_features: 1000
```

**Runtime Override**:
- Command-line arguments
- Environment variables
- Runtime API calls

### Calibration Storage

**YAML Format**:
```yaml
calibration:
  model: "pinhole"
  camera_matrix: [fx, 0, cx, 0, fy, cy, 0, 0, 1]
  dist_coeffs: [k1, k2, p1, p2, k3]
  reprojection_error: 0.32
```

## Performance Monitoring

### Built-in Profiling

**Scoped Timers**:
```cpp
SCOPED_TIMER("FeatureDetection");
// Code to profile
```

**FPS Counter**:
```cpp
FPSCounter counter;
while (running) {
    counter.tick();
    // Process frame
    float fps = counter.getFPS();
}
```

### Metrics Collection

**PerformanceStats Structure**:
- Capture latency
- Processing latency
- Inference latency
- Stitching latency
- Total end-to-end latency
- Memory usage

## Future Enhancements

### Planned Features

1. **Multi-spectral Support**: NIR, thermal, RGB fusion
2. **3D Reconstruction**: Depth estimation from multi-view
3. **Semantic Segmentation**: Scene understanding
4. **Cloud Integration**: Remote monitoring, OTA updates
5. **AI-based Enhancement**: Learned denoising, super-resolution

### Research Directions

1. **Neural Stitching**: End-to-end learned panorama generation
2. **Event Cameras**: High-speed, low-latency capture
3. **Neuromorphic Processing**: Spike-based computation
4. **Federated Learning**: Distributed model training

## References

- Zhang, Z. (2000). A flexible new technique for camera calibration
- Lowe, D. (2004). Distinctive Image Features from Scale-Invariant Keypoints
- Rublee et al. (2011). ORB: An efficient alternative to SIFT or SURF
- Burt & Adelson (1983). The Laplacian Pyramid as a Compact Image Code
