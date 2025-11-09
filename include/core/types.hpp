/**
 * @file types.hpp
 * @brief Core type definitions for the 360 Vision System
 *
 * Provides fundamental data structures, enumerations, and type aliases
 * used throughout the system for camera management, image processing,
 * and performance tracking.
 */

#ifndef VISION360_CORE_TYPES_HPP
#define VISION360_CORE_TYPES_HPP

#include <opencv2/core.hpp>
#include <chrono>
#include <vector>
#include <string>
#include <memory>
#include <optional>

namespace vision360 {

// Type aliases for clarity and portability
using Timestamp = std::chrono::time_point<std::chrono::high_resolution_clock>;
using Duration = std::chrono::duration<double, std::milli>;
using ImagePtr = std::shared_ptr<cv::Mat>;
using ImageConstPtr = std::shared_ptr<const cv::Mat>;

/**
 * @brief Camera pixel format enumeration
 */
enum class PixelFormat {
    RGB8,           ///< 8-bit RGB
    BGR8,           ///< 8-bit BGR (OpenCV default)
    RGBA8,          ///< 8-bit RGBA
    BGRA8,          ///< 8-bit BGRA
    YUV420,         ///< YUV 4:2:0 planar
    YUV422,         ///< YUV 4:2:2 packed
    YUYV,           ///< YUYV 4:2:2 packed
    MJPEG,          ///< Motion JPEG
    H264,           ///< H.264 compressed
    BAYER_RGGB,     ///< Bayer RGGB pattern
    GRAY8,          ///< 8-bit grayscale
    GRAY16          ///< 16-bit grayscale
};

/**
 * @brief Image enhancement mode for adaptive processing
 */
enum class EnhancementMode {
    AUTO,           ///< Automatic mode selection based on scene analysis
    DAY,            ///< Day mode: dehazing and cloud detection
    NIGHT,          ///< Night mode: low-light enhancement (Zero-DCE++)
    FOG,            ///< Fog mode: Dark Channel Prior with guided filter
    CLOUD,          ///< Cloud mode: RS-Net U-Net architecture
    NONE            ///< No enhancement (pass-through)
};

/**
 * @brief Thermal mapping mode for RGB-to-thermal conversion
 */
enum class ThermalMode {
    HSV_INTENSITY,      ///< HSV-based intensity-to-hue mapping
    LEARNED_MODEL,      ///< Cross-spectral transformation network
    MATERIAL_BASED,     ///< Material segmentation with temperature inference
    CLAHE_ONLY          ///< CLAHE enhancement only
};

/**
 * @brief Synchronization method for multi-camera systems
 */
enum class SyncMethod {
    NONE,           ///< No synchronization (free-running)
    SOFTWARE,       ///< Software timestamp alignment
    HARDWARE,       ///< Hardware trigger signal
    PTP,            ///< IEEE 1588 Precision Time Protocol
    WIFI_NTP        ///< WiFi-based NTP synchronization
};

/**
 * @brief Camera calibration model type
 */
enum class CalibrationModel {
    PINHOLE,        ///< Standard pinhole camera model (Zhang's method)
    FISHEYE,        ///< Fisheye model (Scaramuzza or OpenCV fisheye)
    OMNIDIRECTIONAL ///< Omnidirectional camera model
};

/**
 * @brief Resolution configuration
 */
struct Resolution {
    int width;      ///< Image width in pixels
    int height;     ///< Image height in pixels

    Resolution() : width(0), height(0) {}
    Resolution(int w, int h) : width(w), height(h) {}

    /**
     * @brief Calculate aspect ratio
     */
    float aspectRatio() const {
        return height > 0 ? static_cast<float>(width) / height : 0.0f;
    }

    /**
     * @brief Calculate total pixel count
     */
    int pixelCount() const {
        return width * height;
    }

    bool operator==(const Resolution& other) const {
        return width == other.width && height == other.height;
    }

    bool operator!=(const Resolution& other) const {
        return !(*this == other);
    }
};

/**
 * @brief Camera configuration structure
 */
struct CameraConfig {
    int deviceId;                           ///< Camera device identifier
    std::string devicePath;                 ///< Device path (e.g., /dev/video0)
    Resolution resolution;                  ///< Target resolution
    int frameRate;                          ///< Target frame rate (fps)
    PixelFormat pixelFormat;                ///< Pixel format
    bool autoExposure;                      ///< Enable auto-exposure
    bool autoWhiteBalance;                  ///< Enable auto white balance
    int exposureTime;                       ///< Manual exposure time (μs)
    float gain;                             ///< Analog gain
    SyncMethod syncMethod;                  ///< Synchronization method

    CameraConfig()
        : deviceId(0)
        , devicePath("/dev/video0")
        , resolution(1920, 1080)
        , frameRate(30)
        , pixelFormat(PixelFormat::BGR8)
        , autoExposure(true)
        , autoWhiteBalance(true)
        , exposureTime(10000)
        , gain(1.0f)
        , syncMethod(SyncMethod::SOFTWARE)
    {}
};

/**
 * @brief Camera calibration parameters
 */
struct CameraCalibration {
    CalibrationModel model;             ///< Calibration model type
    cv::Mat cameraMatrix;               ///< 3x3 camera intrinsic matrix
    cv::Mat distCoeffs;                 ///< Distortion coefficients
    cv::Size imageSize;                 ///< Calibrated image size
    double reprojectionError;           ///< RMS reprojection error

    // Fisheye-specific parameters
    std::vector<double> fisheyeCoeffs;  ///< Fisheye polynomial coefficients

    CameraCalibration()
        : model(CalibrationModel::PINHOLE)
        , reprojectionError(0.0)
    {}

    /**
     * @brief Check if calibration is valid
     */
    bool isValid() const {
        return !cameraMatrix.empty() && !distCoeffs.empty();
    }
};

/**
 * @brief Frame metadata for synchronization and tracking
 */
struct FrameMetadata {
    int cameraId;                       ///< Source camera identifier
    uint64_t sequenceNumber;            ///< Frame sequence number
    Timestamp captureTime;              ///< Hardware/software capture timestamp
    Timestamp systemTime;               ///< System reception timestamp
    Duration exposureTime;              ///< Actual exposure time
    float temperature;                  ///< Sensor temperature (if available)
    bool synchronized;                  ///< PTP/hardware sync status

    FrameMetadata()
        : cameraId(-1)
        , sequenceNumber(0)
        , captureTime(std::chrono::high_resolution_clock::now())
        , systemTime(std::chrono::high_resolution_clock::now())
        , exposureTime(0)
        , temperature(0.0f)
        , synchronized(false)
    {}
};

/**
 * @brief Captured frame with metadata
 */
struct Frame {
    cv::Mat image;                      ///< Image data
    FrameMetadata metadata;             ///< Frame metadata

    Frame() {}
    Frame(const cv::Mat& img, const FrameMetadata& meta)
        : image(img), metadata(meta) {}

    /**
     * @brief Check if frame is valid
     */
    bool isValid() const {
        return !image.empty();
    }
};

/**
 * @brief Stitching configuration
 */
struct StitchingConfig {
    int numFeatures;                    ///< Number of ORB features to detect
    float matchRatio;                   ///< Lowe's ratio test threshold
    float reprojThreshold;              ///< RANSAC reprojection threshold (pixels)
    int minMatches;                     ///< Minimum matches required
    float overlapRatio;                 ///< Expected overlap between cameras (0-1)
    int blendLevels;                    ///< Laplacian pyramid levels for blending
    bool useMask;                       ///< Use seam masks for blending

    StitchingConfig()
        : numFeatures(1000)
        , matchRatio(0.7f)
        , reprojThreshold(3.5f)
        , minMatches(10)
        , overlapRatio(0.2f)
        , blendLevels(5)
        , useMask(true)
    {}
};

/**
 * @brief ML inference configuration
 */
struct MLConfig {
    std::string modelPath;              ///< Path to model file
    std::string labelsPath;             ///< Path to labels file
    Resolution inputSize;               ///< Model input resolution
    bool useINT8;                       ///< Use INT8 quantization
    int numThreads;                     ///< Number of inference threads
    float confidenceThreshold;          ///< Detection confidence threshold
    float nmsThreshold;                 ///< Non-maximum suppression threshold
    bool useTPU;                        ///< Use hardware accelerator (Coral TPU)

    MLConfig()
        : modelPath("")
        , labelsPath("")
        , inputSize(640, 640)
        , useINT8(true)
        , numThreads(4)
        , confidenceThreshold(0.5f)
        , nmsThreshold(0.45f)
        , useTPU(false)
    {}
};

/**
 * @brief Performance statistics
 */
struct PerformanceStats {
    Duration captureLatency;            ///< Camera capture latency
    Duration processingLatency;         ///< Image processing latency
    Duration inferenceLatency;          ///< ML inference latency
    Duration stitchingLatency;          ///< Stitching pipeline latency
    Duration totalLatency;              ///< End-to-end latency
    float fps;                          ///< Achieved frames per second
    size_t memoryUsageMB;               ///< Current memory usage

    PerformanceStats()
        : captureLatency(0)
        , processingLatency(0)
        , inferenceLatency(0)
        , stitchingLatency(0)
        , totalLatency(0)
        , fps(0.0f)
        , memoryUsageMB(0)
    {}

    /**
     * @brief Check if meeting real-time targets (33ms @ 30fps)
     */
    bool meetsRealTimeTarget() const {
        return totalLatency.count() < 33.0;
    }
};

/**
 * @brief Detection result from ML inference
 */
struct Detection {
    int classId;                        ///< Detected object class ID
    std::string className;              ///< Class name
    float confidence;                   ///< Detection confidence [0-1]
    cv::Rect bbox;                      ///< Bounding box
    cv::Point2f center;                 ///< Center point
    std::optional<float> temperature;   ///< Estimated temperature (if thermal enabled)

    Detection()
        : classId(-1)
        , className("")
        , confidence(0.0f)
    {}
};

/**
 * @brief System status enumeration
 */
enum class SystemStatus {
    UNINITIALIZED,      ///< System not initialized
    INITIALIZING,       ///< Initialization in progress
    READY,              ///< Ready to start processing
    RUNNING,            ///< Active processing
    PAUSED,             ///< Temporarily paused
    ERROR,              ///< Error state
    SHUTDOWN            ///< Shutting down
};

/**
 * @brief Error codes for the system
 */
enum class ErrorCode {
    SUCCESS = 0,
    CAMERA_NOT_FOUND,
    CAMERA_OPEN_FAILED,
    CALIBRATION_LOAD_FAILED,
    INSUFFICIENT_FEATURES,
    HOMOGRAPHY_ESTIMATION_FAILED,
    MODEL_LOAD_FAILED,
    SYNC_TIMEOUT,
    INSUFFICIENT_MEMORY,
    INVALID_CONFIGURATION,
    UNKNOWN_ERROR
};

/**
 * @brief Convert error code to string
 */
inline std::string errorCodeToString(ErrorCode code) {
    switch (code) {
        case ErrorCode::SUCCESS: return "Success";
        case ErrorCode::CAMERA_NOT_FOUND: return "Camera not found";
        case ErrorCode::CAMERA_OPEN_FAILED: return "Failed to open camera";
        case ErrorCode::CALIBRATION_LOAD_FAILED: return "Failed to load calibration";
        case ErrorCode::INSUFFICIENT_FEATURES: return "Insufficient features detected";
        case ErrorCode::HOMOGRAPHY_ESTIMATION_FAILED: return "Homography estimation failed";
        case ErrorCode::MODEL_LOAD_FAILED: return "Failed to load ML model";
        case ErrorCode::SYNC_TIMEOUT: return "Synchronization timeout";
        case ErrorCode::INSUFFICIENT_MEMORY: return "Insufficient memory";
        case ErrorCode::INVALID_CONFIGURATION: return "Invalid configuration";
        default: return "Unknown error";
    }
}

} // namespace vision360

#endif // VISION360_CORE_TYPES_HPP
