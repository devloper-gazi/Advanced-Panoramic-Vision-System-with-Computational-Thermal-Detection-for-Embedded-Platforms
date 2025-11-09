/**
 * @file hsv_thermal.hpp
 * @brief HSV-based RGB to thermal-like transformation
 *
 * Converts RGB images to thermal-like representations using HSV color space
 * transformation. Maps intensity to hue creating blue->green->yellow->red
 * color progressions similar to thermal cameras.
 */

#ifndef VISION360_THERMAL_HSV_THERMAL_HPP
#define VISION360_THERMAL_HSV_THERMAL_HPP

#include "thermal_mapper.hpp"

namespace vision360 {
namespace thermal {

/**
 * @brief HSV-based thermal mapper
 *
 * Transforms RGB images to thermal-like appearance using HSV color space.
 * Algorithm:
 * 1. Convert RGB to grayscale for intensity
 * 2. Apply optional CLAHE enhancement
 * 3. Map intensity to hue (blue=cold, red=hot)
 * 4. Set saturation and value for thermal appearance
 * 5. Convert back to RGB
 */
class HSVThermalMapper : public ThermalMapper {
public:
    /**
     * @brief Constructor
     * @param useCLAHE Apply CLAHE enhancement before mapping
     * @param invertColors Invert thermal colors (hot=blue, cold=red)
     */
    explicit HSVThermalMapper(
        bool useCLAHE = true,
        bool invertColors = false);

    /**
     * @brief Convert RGB to thermal-like image
     * @param rgb Input RGB image
     * @return Thermal-like visualization
     */
    cv::Mat map(const cv::Mat& rgb) override;

    /**
     * @brief Convert RGB to thermal with estimated temperatures
     * @param rgb Input RGB image
     * @param temperatureMap Output temperature estimation (°C)
     * @return Thermal-like visualization
     */
    cv::Mat mapWithTemperature(
        const cv::Mat& rgb,
        cv::Mat& temperatureMap) override;

    /**
     * @brief Set whether to use CLAHE enhancement
     */
    void setUseCLAHE(bool use) { useCLAHE_ = use; }

    /**
     * @brief Set color inversion
     */
    void setInvertColors(bool invert) { invertColors_ = invert; }

    /**
     * @brief Set HSV mapping parameters
     * @param hueMin Minimum hue value (0-179)
     * @param hueMax Maximum hue value (0-179)
     */
    void setHueRange(int hueMin, int hueMax) {
        hueMin_ = hueMin;
        hueMax_ = hueMax;
    }

    /**
     * @brief Set saturation for thermal colors
     * @param saturation Saturation value (0-255)
     */
    void setSaturation(int saturation) {
        saturation_ = saturation;
    }

private:
    /**
     * @brief Convert intensity to thermal hue
     * @param intensity Normalized intensity (0-255)
     * @return Hue value (0-179)
     */
    int intensityToHue(int intensity);

    /**
     * @brief Estimate temperature from intensity
     * @param intensity Normalized intensity (0-255)
     * @return Estimated temperature (°C)
     */
    float intensityToTemperature(int intensity);

    bool useCLAHE_;
    bool invertColors_;
    int hueMin_;        ///< Minimum hue (cold, typically 120 for blue)
    int hueMax_;        ///< Maximum hue (hot, typically 0 for red)
    int saturation_;    ///< Saturation for thermal colors
};

} // namespace thermal
} // namespace vision360

#endif // VISION360_THERMAL_HSV_THERMAL_HPP
