/**
 * @file thermal_mapper.hpp
 * @brief RGB to thermal-like image transformation
 *
 * Base interface for converting standard RGB camera images to thermal-like
 * representations using various techniques (HSV mapping, ML-based transformation, etc.)
 */

#ifndef VISION360_THERMAL_THERMAL_MAPPER_HPP
#define VISION360_THERMAL_THERMAL_MAPPER_HPP

#include "core/types.hpp"
#include <opencv2/core.hpp>

namespace vision360 {
namespace thermal {

/**
 * @brief Thermal colormap types
 */
enum class ThermalColormap {
    IRONBOW,        ///< Iron/rainbow colormap (blue->red)
    JET,            ///< Jet colormap
    HOT,            ///< Hot colormap (black->white through red/yellow)
    ARCTIC,         ///< Arctic colormap (white->blue)
    CUSTOM          ///< Custom colormap
};

/**
 * @brief Temperature range for mapping
 */
struct TemperatureRange {
    float minTemp;      ///< Minimum temperature (°C)
    float maxTemp;      ///< Maximum temperature (°C)

    TemperatureRange() : minTemp(0.0f), maxTemp(100.0f) {}
    TemperatureRange(float min, float max) : minTemp(min), maxTemp(max) {}

    float span() const { return maxTemp - minTemp; }
};

/**
 * @brief Abstract thermal mapper interface
 *
 * Base class for RGB-to-thermal transformation algorithms.
 * Implementations provide different mapping strategies.
 */
class ThermalMapper {
public:
    virtual ~ThermalMapper() = default;

    /**
     * @brief Convert RGB image to thermal-like representation
     * @param rgb Input RGB image
     * @return Thermal-like image (colorized)
     */
    virtual cv::Mat map(const cv::Mat& rgb) = 0;

    /**
     * @brief Convert RGB to thermal with temperature estimation
     * @param rgb Input RGB image
     * @param temperatureMap Output temperature map (single-channel float, °C)
     * @return Thermal-like image (colorized)
     */
    virtual cv::Mat mapWithTemperature(
        const cv::Mat& rgb,
        cv::Mat& temperatureMap) = 0;

    /**
     * @brief Set temperature range for visualization
     */
    virtual void setTemperatureRange(const TemperatureRange& range) {
        tempRange_ = range;
    }

    /**
     * @brief Get current temperature range
     */
    const TemperatureRange& getTemperatureRange() const {
        return tempRange_;
    }

    /**
     * @brief Set thermal colormap
     */
    virtual void setColormap(ThermalColormap colormap) {
        colormap_ = colormap;
    }

    /**
     * @brief Get current colormap
     */
    ThermalColormap getColormap() const {
        return colormap_;
    }

    /**
     * @brief Apply colormap to temperature values
     * @param temperatureMap Single-channel temperature map
     * @return Colorized thermal image
     */
    virtual cv::Mat applyColormap(const cv::Mat& temperatureMap);

protected:
    TemperatureRange tempRange_;
    ThermalColormap colormap_ = ThermalColormap::IRONBOW;

    /**
     * @brief Normalize temperature to 0-255 range
     */
    cv::Mat normalizeTemperature(const cv::Mat& temperatureMap);

    /**
     * @brief Create custom colormap
     */
    cv::Mat createCustomColormap();
};

} // namespace thermal
} // namespace vision360

#endif // VISION360_THERMAL_THERMAL_MAPPER_HPP
