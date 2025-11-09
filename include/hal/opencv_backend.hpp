/**
 * @file opencv_backend.hpp
 * @brief OpenCV VideoCapture backend (fallback implementation)
 *
 * Provides camera access through OpenCV's VideoCapture API.
 * Used as fallback when platform-specific backends are unavailable.
 */

#ifndef VISION360_HAL_OPENCV_BACKEND_HPP
#define VISION360_HAL_OPENCV_BACKEND_HPP

#include "camera_interface.hpp"
#include <opencv2/videoio.hpp>
#include <thread>
#include <mutex>
#include <atomic>

namespace vision360 {
namespace hal {

/**
 * @brief OpenCV VideoCapture backend
 *
 * Simple, portable camera backend using OpenCV.
 * Limited control compared to platform-specific backends.
 */
class OpenCVBackend : public CameraInterface {
public:
    OpenCVBackend();
    ~OpenCVBackend() override;

    // CameraInterface implementation
    ErrorCode open(int deviceId) override;
    ErrorCode open(const std::string& devicePath) override;
    void close() override;
    bool isOpen() const override { return capture_.isOpened(); }

    ErrorCode start() override;
    void stop() override;
    bool isCapturing() const override { return isCapturing_.load(); }

    ErrorCode captureFrame(Frame& frame, int timeoutMs = 1000) override;
    void setFrameCallback(FrameCallback callback) override;

    ErrorCode setResolution(int width, int height) override;
    Resolution getResolution() const override;

    ErrorCode setFrameRate(int fps) override;
    int getFrameRate() const override;

    ErrorCode setPixelFormat(PixelFormat format) override;
    PixelFormat getPixelFormat() const override { return PixelFormat::BGR8; }

    ErrorCode setAutoExposure(bool enable) override;
    ErrorCode setExposureTime(int exposureTimeUs) override;
    int getExposureTime() const override;

    ErrorCode setGain(float gain) override;
    float getGain() const override;

    ErrorCode setAutoWhiteBalance(bool enable) override;

    std::vector<std::string> getCapabilities() const override;
    std::string getDeviceInfo() const override;

private:
    void captureThread();

    cv::VideoCapture capture_;
    std::thread captureThread_;
    std::mutex captureMutex_;
    std::atomic<bool> stopThread_{false};
};

} // namespace hal
} // namespace vision360

#endif // VISION360_HAL_OPENCV_BACKEND_HPP
