/**
 * @file opencv_backend.cpp
 * @brief OpenCV VideoCapture backend implementation
 *
 * Provides camera access through OpenCV's VideoCapture API.
 * Used as fallback when platform-specific backends are unavailable.
 */

#include "hal/opencv_backend.hpp"
#include "core/utils.hpp"
#include <opencv2/imgproc.hpp>

namespace vision360 {
namespace hal {

OpenCVBackend::OpenCVBackend()
    : capture_()
    , captureThread_()
    , stopThread_(false)
{
    LOG_DEBUG("OpenCVBackend: Constructor");
}

OpenCVBackend::~OpenCVBackend() {
    LOG_DEBUG("OpenCVBackend: Destructor");
    stop();
    close();
}

ErrorCode OpenCVBackend::open(int deviceId) {
    LOG_INFO("OpenCVBackend: Opening camera device ", deviceId);

    if (capture_.isOpened()) {
        LOG_WARNING("OpenCVBackend: Camera already open, closing first");
        close();
    }

    // Try to open the camera
    if (!capture_.open(deviceId)) {
        LOG_ERROR("OpenCVBackend: Failed to open camera device ", deviceId);
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    // Verify camera is actually working by reading a test frame
    cv::Mat testFrame;
    if (!capture_.read(testFrame) || testFrame.empty()) {
        LOG_ERROR("OpenCVBackend: Camera opened but cannot read frames");
        capture_.release();
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    isOpen_.store(true);
    cameraId_ = deviceId;
    LOG_INFO("OpenCVBackend: Successfully opened camera ", deviceId);

    return ErrorCode::SUCCESS;
}

ErrorCode OpenCVBackend::open(const std::string& devicePath) {
    LOG_INFO("OpenCVBackend: Opening camera at path ", devicePath);

    if (capture_.isOpened()) {
        LOG_WARNING("OpenCVBackend: Camera already open, closing first");
        close();
    }

    // Try to parse device path to device ID (e.g., /dev/video0 -> 0)
    int deviceId = 0;
    size_t pos = devicePath.find_last_of("0123456789");
    if (pos != std::string::npos) {
        try {
            deviceId = std::stoi(devicePath.substr(pos));
        } catch (...) {
            LOG_WARNING("OpenCVBackend: Failed to parse device ID from path, using 0");
        }
    }

    return open(deviceId);
}

void OpenCVBackend::close() {
    if (!capture_.isOpened()) {
        return;
    }

    LOG_INFO("OpenCVBackend: Closing camera");

    // Stop capture thread first
    stop();

    // Release the capture object
    capture_.release();
    isOpen_.store(false);

    LOG_INFO("OpenCVBackend: Camera closed");
}

ErrorCode OpenCVBackend::start() {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot start - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    if (isCapturing_.load()) {
        LOG_WARNING("OpenCVBackend: Already capturing");
        return ErrorCode::SUCCESS;
    }

    LOG_INFO("OpenCVBackend: Starting capture");

    // Start capture thread
    stopThread_.store(false);
    isCapturing_.store(true);
    captureThread_ = std::thread(&OpenCVBackend::captureThread, this);

    return ErrorCode::SUCCESS;
}

void OpenCVBackend::stop() {
    if (!isCapturing_.load()) {
        return;
    }

    LOG_INFO("OpenCVBackend: Stopping capture");

    // Signal thread to stop
    stopThread_.store(true);
    isCapturing_.store(false);

    // Wait for thread to finish
    if (captureThread_.joinable()) {
        captureThread_.join();
    }

    LOG_INFO("OpenCVBackend: Capture stopped");
}

ErrorCode OpenCVBackend::captureFrame(Frame& frame, int timeoutMs) {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot capture - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    std::lock_guard<std::mutex> lock(captureMutex_);

    cv::Mat image;
    if (!capture_.read(image) || image.empty()) {
        LOG_ERROR("OpenCVBackend: Failed to capture frame");
        return ErrorCode::UNKNOWN_ERROR;
    }

    // Create frame with metadata
    frame.image = image.clone();
    frame.metadata = generateMetadata();

    return ErrorCode::SUCCESS;
}

void OpenCVBackend::setFrameCallback(FrameCallback callback) {
    frameCallback_ = callback;
}

void OpenCVBackend::captureThread() {
    LOG_DEBUG("OpenCVBackend: Capture thread started");

    while (!stopThread_.load()) {
        Frame frame;
        ErrorCode result = captureFrame(frame, 1000);

        if (result == ErrorCode::SUCCESS && frameCallback_) {
            frameCallback_(frame);
        }

        // Small sleep to avoid busy waiting
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }

    LOG_DEBUG("OpenCVBackend: Capture thread stopped");
}

ErrorCode OpenCVBackend::setResolution(int width, int height) {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot set resolution - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    LOG_INFO("OpenCVBackend: Setting resolution to ", width, "x", height);

    std::lock_guard<std::mutex> lock(captureMutex_);

    capture_.set(cv::CAP_PROP_FRAME_WIDTH, width);
    capture_.set(cv::CAP_PROP_FRAME_HEIGHT, height);

    // Verify the resolution was actually set
    int actualWidth = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH));
    int actualHeight = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT));

    if (actualWidth != width || actualHeight != height) {
        LOG_WARNING("OpenCVBackend: Requested ", width, "x", height,
                   " but got ", actualWidth, "x", actualHeight);
    }

    return ErrorCode::SUCCESS;
}

Resolution OpenCVBackend::getResolution() const {
    if (!capture_.isOpened()) {
        return Resolution(0, 0);
    }

    int width = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_WIDTH));
    int height = static_cast<int>(capture_.get(cv::CAP_PROP_FRAME_HEIGHT));

    return Resolution(width, height);
}

ErrorCode OpenCVBackend::setFrameRate(int fps) {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot set frame rate - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    LOG_INFO("OpenCVBackend: Setting frame rate to ", fps, " fps");

    std::lock_guard<std::mutex> lock(captureMutex_);
    capture_.set(cv::CAP_PROP_FPS, fps);

    return ErrorCode::SUCCESS;
}

int OpenCVBackend::getFrameRate() const {
    if (!capture_.isOpened()) {
        return 0;
    }

    return static_cast<int>(capture_.get(cv::CAP_PROP_FPS));
}

ErrorCode OpenCVBackend::setPixelFormat(PixelFormat format) {
    // OpenCV VideoCapture typically provides BGR8 format
    // Format conversion would need to be done after capture
    if (format != PixelFormat::BGR8) {
        LOG_WARNING("OpenCVBackend: Pixel format conversion not implemented, using BGR8");
    }

    return ErrorCode::SUCCESS;
}

ErrorCode OpenCVBackend::setAutoExposure(bool enable) {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot set auto exposure - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    LOG_INFO("OpenCVBackend: Setting auto exposure to ", enable ? "enabled" : "disabled");

    std::lock_guard<std::mutex> lock(captureMutex_);

    // OpenCV's auto exposure control is platform-dependent and may not work
    double autoMode = enable ? 0.75 : 0.25; // Platform-specific values
    capture_.set(cv::CAP_PROP_AUTO_EXPOSURE, autoMode);

    return ErrorCode::SUCCESS;
}

ErrorCode OpenCVBackend::setExposureTime(int exposureTimeUs) {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot set exposure time - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    LOG_INFO("OpenCVBackend: Setting exposure time to ", exposureTimeUs, " µs");

    std::lock_guard<std::mutex> lock(captureMutex_);

    // OpenCV exposure is typically in logarithmic scale or absolute time
    // This is platform-dependent and may not work reliably
    double exposureValue = exposureTimeUs / 10000.0; // Simplified conversion
    capture_.set(cv::CAP_PROP_EXPOSURE, exposureValue);

    return ErrorCode::SUCCESS;
}

int OpenCVBackend::getExposureTime() const {
    if (!capture_.isOpened()) {
        return 0;
    }

    // Platform-dependent conversion from OpenCV exposure value
    double exposureValue = capture_.get(cv::CAP_PROP_EXPOSURE);
    return static_cast<int>(exposureValue * 10000.0);
}

ErrorCode OpenCVBackend::setGain(float gain) {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot set gain - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    LOG_INFO("OpenCVBackend: Setting gain to ", gain);

    std::lock_guard<std::mutex> lock(captureMutex_);

    // OpenCV gain is typically 0-255 or normalized 0-1
    double gainValue = gain * 100.0; // Convert to percentage-like value
    capture_.set(cv::CAP_PROP_GAIN, gainValue);

    return ErrorCode::SUCCESS;
}

float OpenCVBackend::getGain() const {
    if (!capture_.isOpened()) {
        return 0.0f;
    }

    double gainValue = capture_.get(cv::CAP_PROP_GAIN);
    return static_cast<float>(gainValue / 100.0);
}

ErrorCode OpenCVBackend::setAutoWhiteBalance(bool enable) {
    if (!capture_.isOpened()) {
        LOG_ERROR("OpenCVBackend: Cannot set auto white balance - camera not open");
        return ErrorCode::CAMERA_OPEN_FAILED;
    }

    LOG_INFO("OpenCVBackend: Setting auto white balance to ", enable ? "enabled" : "disabled");

    std::lock_guard<std::mutex> lock(captureMutex_);

    // OpenCV auto white balance support is limited
    capture_.set(cv::CAP_PROP_AUTO_WB, enable ? 1.0 : 0.0);

    return ErrorCode::SUCCESS;
}

std::vector<std::string> OpenCVBackend::getCapabilities() const {
    std::vector<std::string> capabilities;

    if (!capture_.isOpened()) {
        return capabilities;
    }

    // Query available capabilities
    Resolution res = getResolution();
    capabilities.push_back("Resolution: " + std::to_string(res.width) + "x" + std::to_string(res.height));

    int fps = getFrameRate();
    if (fps > 0) {
        capabilities.push_back("FPS: " + std::to_string(fps));
    }

    capabilities.push_back("Backend: OpenCV VideoCapture");
    capabilities.push_back("Format: BGR8");

    // Check if various properties are supported (non-zero values might indicate support)
    if (capture_.get(cv::CAP_PROP_AUTO_EXPOSURE) != 0) {
        capabilities.push_back("Auto Exposure: Supported");
    }

    if (capture_.get(cv::CAP_PROP_AUTO_WB) != 0) {
        capabilities.push_back("Auto White Balance: Supported");
    }

    return capabilities;
}

std::string OpenCVBackend::getDeviceInfo() const {
    std::ostringstream info;
    info << "OpenCV VideoCapture Backend\n";
    info << "Camera ID: " << cameraId_ << "\n";

    if (capture_.isOpened()) {
        Resolution res = getResolution();
        info << "Resolution: " << res.width << "x" << res.height << "\n";
        info << "FPS: " << getFrameRate() << "\n";
        info << "Backend API: " << capture_.getBackendName() << "\n";
    } else {
        info << "Status: Not opened\n";
    }

    return info.str();
}

} // namespace hal
} // namespace vision360
