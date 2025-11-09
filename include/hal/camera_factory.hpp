/**
 * @file camera_factory.hpp
 * @brief Factory pattern for camera backend instantiation
 *
 * Provides runtime creation of appropriate camera backend based on
 * platform detection and user preferences.
 */

#ifndef VISION360_HAL_CAMERA_FACTORY_HPP
#define VISION360_HAL_CAMERA_FACTORY_HPP

#include "camera_interface.hpp"
#include "platform_detector.hpp"
#include <memory>
#include <map>
#include <functional>

namespace vision360 {
namespace hal {

/**
 * @brief Camera factory using factory pattern
 *
 * Creates appropriate camera backend implementation based on
 * platform and requested backend type.
 */
class CameraFactory {
public:
    using CameraCreator = std::function<std::unique_ptr<CameraInterface>()>;

    /**
     * @brief Get singleton instance
     */
    static CameraFactory& getInstance() {
        static CameraFactory instance;
        return instance;
    }

    /**
     * @brief Create camera with specified backend
     * @param backendName Backend name ("libcamera", "v4l2", "opencv", etc.)
     * @param deviceId Camera device ID
     * @return Unique pointer to camera interface
     */
    std::unique_ptr<CameraInterface> createCamera(
        const std::string& backendName,
        int deviceId = 0)
    {
        BackendType backend = detector_.stringToBackend(backendName);

        // Fall back to recommended backend if requested not available
        if (!detector_.isBackendAvailable(backend)) {
            LOG_WARNING("Backend '", backendName, "' not available, using recommended");
            backend = detector_.getRecommendedBackend();
        }

        auto camera = createCameraByBackend(backend);
        if (camera) {
            camera->setCameraId(deviceId);
            LOG_INFO("Created camera backend: ", detector_.backendToString(backend));
        } else {
            LOG_ERROR("Failed to create camera backend: ", backendName);
        }

        return camera;
    }

    /**
     * @brief Create camera with default backend for platform
     * @param deviceId Camera device ID
     * @return Unique pointer to camera interface
     */
    std::unique_ptr<CameraInterface> createCamera(int deviceId = 0) {
        BackendType backend = detector_.getRecommendedBackend();
        auto camera = createCameraByBackend(backend);
        if (camera) {
            camera->setCameraId(deviceId);
            LOG_INFO("Created camera backend: ", detector_.backendToString(backend));
        }
        return camera;
    }

    /**
     * @brief Register custom camera backend
     * @param name Backend name
     * @param creator Factory function to create backend instance
     */
    void registerBackend(const std::string& name, CameraCreator creator) {
        customBackends_[name] = creator;
        LOG_INFO("Registered custom camera backend: ", name);
    }

    /**
     * @brief Get list of available backends
     */
    std::vector<std::string> getAvailableBackends() const {
        std::vector<std::string> backends;
        auto detectedBackends = detector_.detectAvailableBackends();

        for (auto backend : detectedBackends) {
            backends.push_back(detector_.backendToString(backend));
        }

        for (const auto& [name, _] : customBackends_) {
            backends.push_back(name);
        }

        return backends;
    }

    /**
     * @brief Get platform detector
     */
    const PlatformDetector& getPlatformDetector() const {
        return detector_;
    }

private:
    CameraFactory() : detector_(PlatformDetector::getInstance()) {}

    /**
     * @brief Create camera by backend type
     */
    std::unique_ptr<CameraInterface> createCameraByBackend(BackendType backend);

    PlatformDetector& detector_;
    std::map<std::string, CameraCreator> customBackends_;
};

} // namespace hal
} // namespace vision360

#endif // VISION360_HAL_CAMERA_FACTORY_HPP
