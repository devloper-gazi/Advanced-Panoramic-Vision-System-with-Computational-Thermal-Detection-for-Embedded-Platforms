/**
 * @file libcamera_backend.hpp
 * @brief libcamera backend implementation for Linux platforms
 *
 * Provides camera access through the modern libcamera framework,
 * supporting Raspberry Pi, Intel IPU, NXP i.MX8MP, and ARM Mali ISPs.
 */

#ifndef VISION360_HAL_LIBCAMERA_BACKEND_HPP
#define VISION360_HAL_LIBCAMERA_BACKEND_HPP

#include "camera_interface.hpp"

#ifdef ENABLE_LIBCAMERA

#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>

// Forward declarations to avoid pulling in libcamera headers in public API
namespace libcamera {
    class CameraManager;
    class Camera;
    class FrameBufferAllocator;
    class Request;
}

namespace vision360 {
namespace hal {

/**
 * @brief libcamera backend implementation
 *
 * Uses libcamera API for modern Linux camera support with full control
 * over ISP pipeline and zero-copy buffer management.
 */
class LibcameraBackend : public CameraInterface {
public:
    LibcameraBackend();
    ~LibcameraBackend() override;

    // CameraInterface implementation
    ErrorCode open(int deviceId) override;
    ErrorCode open(const std::string& devicePath) override;
    void close() override;
    bool isOpen() const override { return isOpen_.load(); }

    ErrorCode start() override;
    void stop() override;
    bool isCapturing() const override { return isCapturing_.load(); }

    ErrorCode captureFrame(Frame& frame, int timeoutMs = 1000) override;
    void setFrameCallback(FrameCallback callback) override;

    ErrorCode setResolution(int width, int height) override;
    Resolution getResolution() const override { return resolution_; }

    ErrorCode setFrameRate(int fps) override;
    int getFrameRate() const override { return frameRate_; }

    ErrorCode setPixelFormat(PixelFormat format) override;
    PixelFormat getPixelFormat() const override { return pixelFormat_; }

    ErrorCode setAutoExposure(bool enable) override;
    ErrorCode setExposureTime(int exposureTimeUs) override;
    int getExposureTime() const override { return exposureTime_; }

    ErrorCode setGain(float gain) override;
    float getGain() const override { return gain_; }

    ErrorCode setAutoWhiteBalance(bool enable) override;

    std::vector<std::string> getCapabilities() const override;
    std::string getDeviceInfo() const override;

private:
    void captureThread();
    void onRequestComplete(libcamera::Request* request);
    cv::Mat convertToOpenCV(void* data, size_t size);

    // libcamera objects (opaque pointers)
    std::unique_ptr<libcamera::CameraManager> cameraManager_;
    std::shared_ptr<libcamera::Camera> camera_;
    std::unique_ptr<libcamera::FrameBufferAllocator> allocator_;

    // Configuration
    Resolution resolution_;
    int frameRate_;
    PixelFormat pixelFormat_;
    int exposureTime_;
    float gain_;
    bool autoExposure_;
    bool autoWhiteBalance_;

    // Threading
    std::thread captureThread_;
    std::mutex frameMutex_;
    std::condition_variable frameCV_;
    std::queue<Frame> frameQueue_;
    static constexpr size_t MAX_QUEUE_SIZE = 3;
};

} // namespace hal
} // namespace vision360

#endif // ENABLE_LIBCAMERA
#endif // VISION360_HAL_LIBCAMERA_BACKEND_HPP
