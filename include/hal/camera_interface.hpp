/**
 * @file camera_interface.hpp
 * @brief Abstract camera interface for hardware abstraction
 *
 * Provides a unified API for camera access across different backends
 * (libcamera, OpenPnP-Capture, V4L2, etc.)
 */

#ifndef VISION360_HAL_CAMERA_INTERFACE_HPP
#define VISION360_HAL_CAMERA_INTERFACE_HPP

#include "core/types.hpp"
#include "core/utils.hpp"
#include <functional>
#include <memory>
#include <atomic>

namespace vision360 {
namespace hal {

/**
 * @brief Callback function type for new frames
 */
using FrameCallback = std::function<void(const Frame&)>;

/**
 * @brief Abstract camera interface
 *
 * Provides hardware-agnostic camera control and frame capture.
 * Implementations handle platform-specific details (V4L2, DirectShow, etc.)
 */
class CameraInterface {
public:
    virtual ~CameraInterface() = default;

    /**
     * @brief Open camera device
     * @param deviceId Camera device identifier
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode open(int deviceId) = 0;

    /**
     * @brief Open camera by device path
     * @param devicePath Path to camera device (e.g., /dev/video0)
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode open(const std::string& devicePath) = 0;

    /**
     * @brief Close camera device
     */
    virtual void close() = 0;

    /**
     * @brief Check if camera is open
     */
    virtual bool isOpen() const = 0;

    /**
     * @brief Start frame capture
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode start() = 0;

    /**
     * @brief Stop frame capture
     */
    virtual void stop() = 0;

    /**
     * @brief Check if camera is capturing
     */
    virtual bool isCapturing() const = 0;

    /**
     * @brief Capture a single frame (blocking)
     * @param frame Output frame
     * @param timeoutMs Timeout in milliseconds
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode captureFrame(Frame& frame, int timeoutMs = 1000) = 0;

    /**
     * @brief Set frame callback for async capture
     * @param callback Function to call when new frame arrives
     */
    virtual void setFrameCallback(FrameCallback callback) = 0;

    /**
     * @brief Set camera resolution
     * @param width Image width
     * @param height Image height
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode setResolution(int width, int height) = 0;

    /**
     * @brief Get current resolution
     */
    virtual Resolution getResolution() const = 0;

    /**
     * @brief Set frame rate
     * @param fps Target frames per second
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode setFrameRate(int fps) = 0;

    /**
     * @brief Get current frame rate
     */
    virtual int getFrameRate() const = 0;

    /**
     * @brief Set pixel format
     * @param format Desired pixel format
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode setPixelFormat(PixelFormat format) = 0;

    /**
     * @brief Get current pixel format
     */
    virtual PixelFormat getPixelFormat() const = 0;

    /**
     * @brief Enable/disable auto exposure
     * @param enable True to enable auto exposure
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode setAutoExposure(bool enable) = 0;

    /**
     * @brief Set manual exposure time
     * @param exposureTimeUs Exposure time in microseconds
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode setExposureTime(int exposureTimeUs) = 0;

    /**
     * @brief Get current exposure time
     */
    virtual int getExposureTime() const = 0;

    /**
     * @brief Set analog gain
     * @param gain Gain value (typically 1.0 to 16.0)
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode setGain(float gain) = 0;

    /**
     * @brief Get current gain
     */
    virtual float getGain() const = 0;

    /**
     * @brief Enable/disable auto white balance
     * @param enable True to enable auto white balance
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode setAutoWhiteBalance(bool enable) = 0;

    /**
     * @brief Get camera capabilities
     * @return List of supported resolutions, formats, etc.
     */
    virtual std::vector<std::string> getCapabilities() const = 0;

    /**
     * @brief Get device information
     */
    virtual std::string getDeviceInfo() const = 0;

    /**
     * @brief Get camera identifier
     */
    int getCameraId() const { return cameraId_; }

    /**
     * @brief Set camera identifier
     */
    void setCameraId(int id) { cameraId_ = id; }

    /**
     * @brief Apply full configuration
     * @param config Camera configuration
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode applyConfig(const CameraConfig& config) {
        ErrorCode result = ErrorCode::SUCCESS;

        result = setResolution(config.resolution.width, config.resolution.height);
        if (result != ErrorCode::SUCCESS) return result;

        result = setFrameRate(config.frameRate);
        if (result != ErrorCode::SUCCESS) return result;

        result = setPixelFormat(config.pixelFormat);
        if (result != ErrorCode::SUCCESS) return result;

        result = setAutoExposure(config.autoExposure);
        if (result != ErrorCode::SUCCESS) return result;

        if (!config.autoExposure) {
            result = setExposureTime(config.exposureTime);
            if (result != ErrorCode::SUCCESS) return result;
        }

        result = setGain(config.gain);
        if (result != ErrorCode::SUCCESS) return result;

        result = setAutoWhiteBalance(config.autoWhiteBalance);
        if (result != ErrorCode::SUCCESS) return result;

        return ErrorCode::SUCCESS;
    }

protected:
    int cameraId_ = -1;
    std::atomic<bool> isOpen_{false};
    std::atomic<bool> isCapturing_{false};
    FrameCallback frameCallback_;
    uint64_t frameSequence_ = 0;

    /**
     * @brief Generate frame metadata
     */
    FrameMetadata generateMetadata() {
        FrameMetadata metadata;
        metadata.cameraId = cameraId_;
        metadata.sequenceNumber = frameSequence_++;
        metadata.captureTime = std::chrono::high_resolution_clock::now();
        metadata.systemTime = metadata.captureTime;
        return metadata;
    }
};

} // namespace hal
} // namespace vision360

#endif // VISION360_HAL_CAMERA_INTERFACE_HPP
