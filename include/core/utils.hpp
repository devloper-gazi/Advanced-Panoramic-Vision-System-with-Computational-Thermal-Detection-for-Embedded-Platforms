/**
 * @file utils.hpp
 * @brief Utility functions for the 360 Vision System
 *
 * Provides helper functions for logging, timing, memory management,
 * and common operations used throughout the system.
 */

#ifndef VISION360_CORE_UTILS_HPP
#define VISION360_CORE_UTILS_HPP

#include "types.hpp"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <fstream>
#include <sys/stat.h>

namespace vision360 {
namespace utils {

/**
 * @brief Log levels for system logging
 */
enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    FATAL
};

/**
 * @brief Simple logging class
 */
class Logger {
public:
    static Logger& getInstance() {
        static Logger instance;
        return instance;
    }

    void setLogLevel(LogLevel level) {
        currentLevel_ = level;
    }

    template<typename... Args>
    void log(LogLevel level, const Args&... args) {
        if (level < currentLevel_) return;

        std::ostringstream oss;
        oss << "[" << getTimestamp() << "] "
            << levelToString(level) << ": ";
        (oss << ... << args);
        oss << std::endl;

        std::cout << oss.str();
    }

    template<typename... Args>
    void debug(const Args&... args) { log(LogLevel::DEBUG, args...); }

    template<typename... Args>
    void info(const Args&... args) { log(LogLevel::INFO, args...); }

    template<typename... Args>
    void warning(const Args&... args) { log(LogLevel::WARNING, args...); }

    template<typename... Args>
    void error(const Args&... args) { log(LogLevel::ERROR, args...); }

    template<typename... Args>
    void fatal(const Args&... args) { log(LogLevel::FATAL, args...); }

private:
    Logger() : currentLevel_(LogLevel::INFO) {}

    std::string getTimestamp() const {
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        std::ostringstream oss;
        oss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    std::string levelToString(LogLevel level) const {
        switch (level) {
            case LogLevel::DEBUG: return "DEBUG";
            case LogLevel::INFO: return "INFO";
            case LogLevel::WARNING: return "WARN";
            case LogLevel::ERROR: return "ERROR";
            case LogLevel::FATAL: return "FATAL";
            default: return "UNKNOWN";
        }
    }

    LogLevel currentLevel_;
};

/**
 * @brief Timer class for performance measurements
 */
class Timer {
public:
    Timer() : start_(std::chrono::high_resolution_clock::now()) {}

    void reset() {
        start_ = std::chrono::high_resolution_clock::now();
    }

    Duration elapsed() const {
        auto end = std::chrono::high_resolution_clock::now();
        return std::chrono::duration_cast<Duration>(end - start_);
    }

    double elapsedMs() const {
        return elapsed().count();
    }

    double elapsedSeconds() const {
        return elapsedMs() / 1000.0;
    }

private:
    Timestamp start_;
};

/**
 * @brief RAII-based scoped timer for profiling
 */
class ScopedTimer {
public:
    explicit ScopedTimer(const std::string& name)
        : name_(name), timer_() {}

    ~ScopedTimer() {
        Logger::getInstance().debug(name_, " took ", timer_.elapsedMs(), " ms");
    }

private:
    std::string name_;
    Timer timer_;
};

/**
 * @brief FPS calculator with moving average
 */
class FPSCounter {
public:
    explicit FPSCounter(size_t windowSize = 30)
        : windowSize_(windowSize)
        , frameCount_(0)
        , lastTime_(std::chrono::high_resolution_clock::now())
    {}

    void tick() {
        auto now = std::chrono::high_resolution_clock::now();
        Duration delta = std::chrono::duration_cast<Duration>(now - lastTime_);

        if (delta.count() > 0) {
            float instantFps = 1000.0f / delta.count();
            fpsHistory_.push_back(instantFps);

            if (fpsHistory_.size() > windowSize_) {
                fpsHistory_.erase(fpsHistory_.begin());
            }
        }

        lastTime_ = now;
        frameCount_++;
    }

    float getFPS() const {
        if (fpsHistory_.empty()) return 0.0f;

        float sum = 0.0f;
        for (float fps : fpsHistory_) {
            sum += fps;
        }
        return sum / fpsHistory_.size();
    }

    uint64_t getFrameCount() const {
        return frameCount_;
    }

    void reset() {
        fpsHistory_.clear();
        frameCount_ = 0;
        lastTime_ = std::chrono::high_resolution_clock::now();
    }

private:
    size_t windowSize_;
    std::vector<float> fpsHistory_;
    uint64_t frameCount_;
    Timestamp lastTime_;
};

/**
 * @brief Check if file exists
 */
inline bool fileExists(const std::string& path) {
    struct stat buffer;
    return (stat(path.c_str(), &buffer) == 0);
}

/**
 * @brief Get current memory usage in MB
 */
inline size_t getMemoryUsageMB() {
    std::ifstream statusFile("/proc/self/status");
    std::string line;
    size_t memoryKB = 0;

    while (std::getline(statusFile, line)) {
        if (line.substr(0, 6) == "VmRSS:") {
            std::istringstream iss(line.substr(6));
            iss >> memoryKB;
            break;
        }
    }

    return memoryKB / 1024; // Convert to MB
}

/**
 * @brief Convert pixel format to string
 */
inline std::string pixelFormatToString(PixelFormat format) {
    switch (format) {
        case PixelFormat::RGB8: return "RGB8";
        case PixelFormat::BGR8: return "BGR8";
        case PixelFormat::RGBA8: return "RGBA8";
        case PixelFormat::BGRA8: return "BGRA8";
        case PixelFormat::YUV420: return "YUV420";
        case PixelFormat::YUV422: return "YUV422";
        case PixelFormat::YUYV: return "YUYV";
        case PixelFormat::MJPEG: return "MJPEG";
        case PixelFormat::H264: return "H264";
        case PixelFormat::BAYER_RGGB: return "BAYER_RGGB";
        case PixelFormat::GRAY8: return "GRAY8";
        case PixelFormat::GRAY16: return "GRAY16";
        default: return "UNKNOWN";
    }
}

/**
 * @brief Clamp value to range [min, max]
 */
template<typename T>
inline T clamp(T value, T min, T max) {
    return std::max(min, std::min(value, max));
}

/**
 * @brief Linear interpolation
 */
template<typename T>
inline T lerp(T a, T b, float t) {
    return a + (b - a) * clamp(t, 0.0f, 1.0f);
}

/**
 * @brief Convert degrees to radians
 */
inline constexpr double deg2rad(double degrees) {
    return degrees * M_PI / 180.0;
}

/**
 * @brief Convert radians to degrees
 */
inline constexpr double rad2deg(double radians) {
    return radians * 180.0 / M_PI;
}

/**
 * @brief Calculate overlap percentage between two rectangles
 */
inline float calculateOverlap(const cv::Rect& r1, const cv::Rect& r2) {
    cv::Rect intersection = r1 & r2;
    if (intersection.area() == 0) return 0.0f;

    float unionArea = r1.area() + r2.area() - intersection.area();
    return static_cast<float>(intersection.area()) / unionArea;
}

/**
 * @brief Create directory if it doesn't exist
 */
inline bool createDirectory(const std::string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0) {
        return S_ISDIR(st.st_mode);
    }

    return mkdir(path.c_str(), 0755) == 0;
}

/**
 * @brief Split string by delimiter
 */
inline std::vector<std::string> split(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;

    while (std::getline(ss, token, delimiter)) {
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }

    return tokens;
}

/**
 * @brief Format bytes to human-readable string
 */
inline std::string formatBytes(size_t bytes) {
    const char* units[] = {"B", "KB", "MB", "GB", "TB"};
    int unitIndex = 0;
    double size = static_cast<double>(bytes);

    while (size >= 1024.0 && unitIndex < 4) {
        size /= 1024.0;
        unitIndex++;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2) << size << " " << units[unitIndex];
    return oss.str();
}

/**
 * @brief Calculate Intersection over Union (IoU) for two bounding boxes
 */
inline float calculateIoU(const cv::Rect& box1, const cv::Rect& box2) {
    cv::Rect intersection = box1 & box2;
    if (intersection.area() == 0) return 0.0f;

    float unionArea = box1.area() + box2.area() - intersection.area();
    return static_cast<float>(intersection.area()) / unionArea;
}

/**
 * @brief Non-maximum suppression for object detection
 */
inline std::vector<Detection> nonMaximumSuppression(
    const std::vector<Detection>& detections,
    float iouThreshold)
{
    if (detections.empty()) return {};

    // Sort by confidence (descending)
    std::vector<Detection> sorted = detections;
    std::sort(sorted.begin(), sorted.end(),
              [](const Detection& a, const Detection& b) {
                  return a.confidence > b.confidence;
              });

    std::vector<Detection> result;
    std::vector<bool> suppressed(sorted.size(), false);

    for (size_t i = 0; i < sorted.size(); ++i) {
        if (suppressed[i]) continue;

        result.push_back(sorted[i]);

        for (size_t j = i + 1; j < sorted.size(); ++j) {
            if (suppressed[j]) continue;

            // Check same class and high IoU
            if (sorted[i].classId == sorted[j].classId) {
                float iou = calculateIoU(sorted[i].bbox, sorted[j].bbox);
                if (iou > iouThreshold) {
                    suppressed[j] = true;
                }
            }
        }
    }

    return result;
}

/**
 * @brief Align value to specified byte boundary
 */
inline size_t alignTo(size_t value, size_t alignment) {
    return ((value + alignment - 1) / alignment) * alignment;
}

/**
 * @brief Check if pointer is aligned to specified boundary
 */
inline bool isAligned(const void* ptr, size_t alignment) {
    return (reinterpret_cast<uintptr_t>(ptr) % alignment) == 0;
}

} // namespace utils
} // namespace vision360

// Convenience macros for logging
#define LOG_DEBUG(...) vision360::utils::Logger::getInstance().debug(__VA_ARGS__)
#define LOG_INFO(...) vision360::utils::Logger::getInstance().info(__VA_ARGS__)
#define LOG_WARNING(...) vision360::utils::Logger::getInstance().warning(__VA_ARGS__)
#define LOG_ERROR(...) vision360::utils::Logger::getInstance().error(__VA_ARGS__)
#define LOG_FATAL(...) vision360::utils::Logger::getInstance().fatal(__VA_ARGS__)

// Scoped timer macro
#define SCOPED_TIMER(name) vision360::utils::ScopedTimer _scoped_timer_##__LINE__(name)

#endif // VISION360_CORE_UTILS_HPP
