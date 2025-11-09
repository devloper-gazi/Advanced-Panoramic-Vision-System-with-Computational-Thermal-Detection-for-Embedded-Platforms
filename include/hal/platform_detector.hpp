/**
 * @file platform_detector.hpp
 * @brief Runtime platform detection for camera backend selection
 *
 * Detects the current platform and available camera backends
 * to enable factory pattern instantiation.
 */

#ifndef VISION360_HAL_PLATFORM_DETECTOR_HPP
#define VISION360_HAL_PLATFORM_DETECTOR_HPP

#include "core/config.hpp"
#include "core/utils.hpp"
#include <string>
#include <vector>

namespace vision360 {
namespace hal {

/**
 * @brief Platform type enumeration
 */
enum class PlatformType {
    LINUX_ARM,          ///< Linux on ARM (Raspberry Pi, Jetson)
    LINUX_X86,          ///< Linux on x86/x64
    WINDOWS_X86,        ///< Windows
    MACOS,              ///< macOS
    UNKNOWN             ///< Unknown platform
};

/**
 * @brief Available camera backend types
 */
enum class BackendType {
    LIBCAMERA,          ///< Linux libcamera
    V4L2,               ///< Video4Linux2
    OPENCV,             ///< OpenCV VideoCapture (fallback)
    OPENPNP,            ///< OpenPnP-Capture (cross-platform)
    DIRECTSHOW,         ///< DirectShow (Windows)
    AVFOUNDATION,       ///< AVFoundation (macOS)
    UNKNOWN
};

/**
 * @brief Platform detector utility
 */
class PlatformDetector {
public:
    /**
     * @brief Get singleton instance
     */
    static PlatformDetector& getInstance() {
        static PlatformDetector instance;
        return instance;
    }

    /**
     * @brief Detect current platform
     */
    PlatformType detectPlatform() const {
#if defined(__linux__)
    #if defined(__arm__) || defined(__aarch64__)
        return PlatformType::LINUX_ARM;
    #else
        return PlatformType::LINUX_X86;
    #endif
#elif defined(_WIN32) || defined(_WIN64)
        return PlatformType::WINDOWS_X86;
#elif defined(__APPLE__) && defined(__MACH__)
        return PlatformType::MACOS;
#else
        return PlatformType::UNKNOWN;
#endif
    }

    /**
     * @brief Get platform name string
     */
    std::string getPlatformName() const {
        switch (detectPlatform()) {
            case PlatformType::LINUX_ARM: return "Linux ARM";
            case PlatformType::LINUX_X86: return "Linux x86";
            case PlatformType::WINDOWS_X86: return "Windows";
            case PlatformType::MACOS: return "macOS";
            default: return "Unknown";
        }
    }

    /**
     * @brief Detect available camera backends
     */
    std::vector<BackendType> detectAvailableBackends() const {
        std::vector<BackendType> backends;

#ifdef ENABLE_LIBCAMERA
        if (isLibcameraAvailable()) {
            backends.push_back(BackendType::LIBCAMERA);
        }
#endif

#ifdef __linux__
        // V4L2 always available on Linux
        backends.push_back(BackendType::V4L2);
#endif

#ifdef ENABLE_OPENPNP
        backends.push_back(BackendType::OPENPNP);
#endif

#if defined(_WIN32) || defined(_WIN64)
        backends.push_back(BackendType::DIRECTSHOW);
#endif

#if defined(__APPLE__) && defined(__MACH__)
        backends.push_back(BackendType::AVFOUNDATION);
#endif

        // OpenCV always available as fallback
        backends.push_back(BackendType::OPENCV);

        return backends;
    }

    /**
     * @brief Get recommended backend for current platform
     */
    BackendType getRecommendedBackend() const {
        PlatformType platform = detectPlatform();

        switch (platform) {
            case PlatformType::LINUX_ARM:
#ifdef ENABLE_LIBCAMERA
                if (isLibcameraAvailable()) {
                    return BackendType::LIBCAMERA;
                }
#endif
                return BackendType::V4L2;

            case PlatformType::LINUX_X86:
#ifdef ENABLE_LIBCAMERA
                if (isLibcameraAvailable()) {
                    return BackendType::LIBCAMERA;
                }
#endif
                return BackendType::V4L2;

            case PlatformType::WINDOWS_X86:
                return BackendType::DIRECTSHOW;

            case PlatformType::MACOS:
                return BackendType::AVFOUNDATION;

            default:
                return BackendType::OPENCV;
        }
    }

    /**
     * @brief Check if specific backend is available
     */
    bool isBackendAvailable(BackendType backend) const {
        auto available = detectAvailableBackends();
        return std::find(available.begin(), available.end(), backend) != available.end();
    }

    /**
     * @brief Convert backend type to string
     */
    std::string backendToString(BackendType backend) const {
        switch (backend) {
            case BackendType::LIBCAMERA: return "libcamera";
            case BackendType::V4L2: return "v4l2";
            case BackendType::OPENCV: return "opencv";
            case BackendType::OPENPNP: return "openpnp";
            case BackendType::DIRECTSHOW: return "directshow";
            case BackendType::AVFOUNDATION: return "avfoundation";
            default: return "unknown";
        }
    }

    /**
     * @brief Convert string to backend type
     */
    BackendType stringToBackend(const std::string& name) const {
        if (name == "libcamera") return BackendType::LIBCAMERA;
        if (name == "v4l2") return BackendType::V4L2;
        if (name == "opencv") return BackendType::OPENCV;
        if (name == "openpnp") return BackendType::OPENPNP;
        if (name == "directshow") return BackendType::DIRECTSHOW;
        if (name == "avfoundation") return BackendType::AVFOUNDATION;
        return BackendType::UNKNOWN;
    }

    /**
     * @brief Detect Raspberry Pi hardware
     */
    bool isRaspberryPi() const {
#ifdef __linux__
        return utils::fileExists("/sys/firmware/devicetree/base/model") &&
               checkRaspberryPiModel();
#else
        return false;
#endif
    }

    /**
     * @brief Detect Jetson hardware
     */
    bool isJetson() const {
#ifdef __linux__
        return utils::fileExists("/etc/nv_tegra_release") ||
               utils::fileExists("/sys/firmware/devicetree/base/model");
#else
        return false;
#endif
    }

    /**
     * @brief Get CPU architecture
     */
    std::string getCPUArchitecture() const {
#ifdef TARGET_ARCH_ARM
        return "ARM";
#elif defined(TARGET_ARCH_X86_64)
        return "x86_64";
#elif defined(TARGET_ARCH_X86)
        return "x86";
#else
        return "unknown";
#endif
    }

    /**
     * @brief Check SIMD capabilities
     */
    bool hasSIMDSupport() const {
#ifdef SUPPORTS_NEON
        return true;
#elif defined(SUPPORTS_AVX)
        return true;
#elif defined(SUPPORTS_SSE)
        return true;
#else
        return false;
#endif
    }

private:
    PlatformDetector() {
        LOG_INFO("Platform: ", getPlatformName());
        LOG_INFO("CPU Architecture: ", getCPUArchitecture());
        LOG_INFO("SIMD Support: ", hasSIMDSupport() ? "Yes" : "No");

        if (isRaspberryPi()) {
            LOG_INFO("Hardware: Raspberry Pi detected");
        } else if (isJetson()) {
            LOG_INFO("Hardware: NVIDIA Jetson detected");
        }

        auto backends = detectAvailableBackends();
        LOG_INFO("Available camera backends:");
        for (auto backend : backends) {
            LOG_INFO("  - ", backendToString(backend));
        }
        LOG_INFO("Recommended backend: ", backendToString(getRecommendedBackend()));
    }

    bool isLibcameraAvailable() const {
#ifdef ENABLE_LIBCAMERA
        // Check if libcamera libraries are present
        return utils::fileExists("/usr/lib/libcamera.so") ||
               utils::fileExists("/usr/local/lib/libcamera.so") ||
               utils::fileExists("/usr/lib/aarch64-linux-gnu/libcamera.so") ||
               utils::fileExists("/usr/lib/arm-linux-gnueabihf/libcamera.so");
#else
        return false;
#endif
    }

    bool checkRaspberryPiModel() const {
        std::ifstream modelFile("/sys/firmware/devicetree/base/model");
        if (!modelFile.is_open()) return false;

        std::string model;
        std::getline(modelFile, model);
        return model.find("Raspberry Pi") != std::string::npos;
    }
};

} // namespace hal
} // namespace vision360

#endif // VISION360_HAL_PLATFORM_DETECTOR_HPP
