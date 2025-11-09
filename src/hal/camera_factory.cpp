/**
 * @file camera_factory.cpp
 * @brief Factory pattern for camera backend instantiation implementation
 *
 * Provides runtime creation of appropriate camera backend based on
 * platform detection and user preferences.
 */

#include "hal/camera_factory.hpp"
#include "hal/opencv_backend.hpp"

// Include platform-specific backends based on compile-time flags
#ifdef ENABLE_LIBCAMERA
#include "hal/libcamera_backend.hpp"
#endif

namespace vision360 {
namespace hal {

std::unique_ptr<CameraInterface> CameraFactory::createCameraByBackend(BackendType backend) {
    LOG_DEBUG("CameraFactory: Creating camera with backend type ",
             detector_.backendToString(backend));

    // Check for custom backends first
    std::string backendName = detector_.backendToString(backend);
    auto it = customBackends_.find(backendName);
    if (it != customBackends_.end()) {
        LOG_INFO("CameraFactory: Using custom backend: ", backendName);
        return it->second();
    }

    // Create platform-specific backend
    switch (backend) {
#ifdef ENABLE_LIBCAMERA
        case BackendType::LIBCAMERA:
            LOG_INFO("CameraFactory: Creating libcamera backend");
            return std::make_unique<LibcameraBackend>();
#endif

        case BackendType::V4L2:
            LOG_WARNING("CameraFactory: V4L2 backend not yet implemented, falling back to OpenCV");
            return std::make_unique<OpenCVBackend>();

        case BackendType::OPENCV:
            LOG_INFO("CameraFactory: Creating OpenCV backend");
            return std::make_unique<OpenCVBackend>();

        case BackendType::OPENPNP:
            LOG_WARNING("CameraFactory: OpenPnP backend not yet implemented, falling back to OpenCV");
            return std::make_unique<OpenCVBackend>();

        case BackendType::DIRECTSHOW:
            LOG_WARNING("CameraFactory: DirectShow backend not yet implemented, falling back to OpenCV");
            return std::make_unique<OpenCVBackend>();

        case BackendType::AVFOUNDATION:
            LOG_WARNING("CameraFactory: AVFoundation backend not yet implemented, falling back to OpenCV");
            return std::make_unique<OpenCVBackend>();

        default:
            LOG_ERROR("CameraFactory: Unknown backend type, falling back to OpenCV");
            return std::make_unique<OpenCVBackend>();
    }
}

} // namespace hal
} // namespace vision360
