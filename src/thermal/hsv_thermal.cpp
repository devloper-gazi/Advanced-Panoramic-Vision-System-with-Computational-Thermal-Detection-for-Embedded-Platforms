/**
 * @file hsv_thermal.cpp
 * @brief HSV-based RGB to thermal-like transformation implementation
 *
 * Converts RGB images to thermal-like representations using HSV color space
 * transformation. Maps intensity to hue creating blue->green->yellow->red
 * color progressions similar to thermal cameras.
 */

#include "thermal/hsv_thermal.hpp"
#include "thermal/clahe_processor.hpp"
#include "core/utils.hpp"
#include <opencv2/imgproc.hpp>

namespace vision360 {
namespace thermal {

HSVThermalMapper::HSVThermalMapper(bool useCLAHE, bool invertColors)
    : useCLAHE_(useCLAHE)
    , invertColors_(invertColors)
    , hueMin_(120)      // Blue (cold)
    , hueMax_(0)        // Red (hot)
    , saturation_(255)  // Full saturation for vibrant colors
{
    LOG_INFO("HSVThermalMapper: Initialized with CLAHE=", useCLAHE_,
             ", invertColors=", invertColors_);

    // Set default temperature range (0-100°C)
    tempRange_ = TemperatureRange(0.0f, 100.0f);
}

cv::Mat HSVThermalMapper::map(const cv::Mat& rgb) {
    if (rgb.empty()) {
        LOG_ERROR("HSVThermalMapper: Input image is empty");
        return cv::Mat();
    }

    // Convert to grayscale to get intensity information
    cv::Mat gray;
    if (rgb.channels() == 3) {
        cv::cvtColor(rgb, gray, cv::COLOR_BGR2GRAY);
    } else if (rgb.channels() == 1) {
        gray = rgb.clone();
    } else {
        LOG_ERROR("HSVThermalMapper: Unsupported number of channels: ", rgb.channels());
        return cv::Mat();
    }

    // Apply CLAHE enhancement if enabled
    if (useCLAHE_) {
        CLAHEProcessor clahe(8, 2.5);
        gray = clahe.process(gray);
    }

    // Create HSV image
    cv::Mat hsvImage(gray.size(), CV_8UC3);

    // Map intensity to thermal colors
    for (int y = 0; y < gray.rows; ++y) {
        for (int x = 0; x < gray.cols; ++x) {
            int intensity = gray.at<uint8_t>(y, x);

            // Convert intensity to hue
            int hue = intensityToHue(intensity);

            // Set HSV values
            cv::Vec3b& hsv = hsvImage.at<cv::Vec3b>(y, x);
            hsv[0] = static_cast<uint8_t>(hue);          // Hue
            hsv[1] = static_cast<uint8_t>(saturation_);  // Saturation
            hsv[2] = static_cast<uint8_t>(intensity);    // Value (brightness)
        }
    }

    // Convert HSV to BGR for display
    cv::Mat thermalImage;
    cv::cvtColor(hsvImage, thermalImage, cv::COLOR_HSV2BGR);

    return thermalImage;
}

cv::Mat HSVThermalMapper::mapWithTemperature(
    const cv::Mat& rgb,
    cv::Mat& temperatureMap)
{
    if (rgb.empty()) {
        LOG_ERROR("HSVThermalMapper: Input image is empty");
        return cv::Mat();
    }

    // Convert to grayscale
    cv::Mat gray;
    if (rgb.channels() == 3) {
        cv::cvtColor(rgb, gray, cv::COLOR_BGR2GRAY);
    } else if (rgb.channels() == 1) {
        gray = rgb.clone();
    } else {
        LOG_ERROR("HSVThermalMapper: Unsupported number of channels: ", rgb.channels());
        return cv::Mat();
    }

    // Apply CLAHE enhancement if enabled
    if (useCLAHE_) {
        CLAHEProcessor clahe(8, 2.5);
        gray = clahe.process(gray);
    }

    // Create temperature map
    temperatureMap = cv::Mat(gray.size(), CV_32FC1);

    // Create HSV image
    cv::Mat hsvImage(gray.size(), CV_8UC3);

    // Map intensity to thermal colors and estimate temperature
    for (int y = 0; y < gray.rows; ++y) {
        for (int x = 0; x < gray.cols; ++x) {
            int intensity = gray.at<uint8_t>(y, x);

            // Convert intensity to hue
            int hue = intensityToHue(intensity);

            // Estimate temperature from intensity
            float temperature = intensityToTemperature(intensity);
            temperatureMap.at<float>(y, x) = temperature;

            // Set HSV values
            cv::Vec3b& hsv = hsvImage.at<cv::Vec3b>(y, x);
            hsv[0] = static_cast<uint8_t>(hue);          // Hue
            hsv[1] = static_cast<uint8_t>(saturation_);  // Saturation
            hsv[2] = static_cast<uint8_t>(intensity);    // Value (brightness)
        }
    }

    // Convert HSV to BGR for display
    cv::Mat thermalImage;
    cv::cvtColor(hsvImage, thermalImage, cv::COLOR_HSV2BGR);

    return thermalImage;
}

int HSVThermalMapper::intensityToHue(int intensity) {
    // Normalize intensity to 0-1 range
    float normalizedIntensity = intensity / 255.0f;

    // Map intensity to hue range
    // Low intensity (dark) = cold (blue, hue ~120)
    // High intensity (bright) = hot (red, hue ~0)

    int hue;
    if (invertColors_) {
        // Inverted: cold=red, hot=blue
        hue = static_cast<int>(hueMax_ + normalizedIntensity * (hueMin_ - hueMax_));
    } else {
        // Normal: cold=blue, hot=red
        // Map 0-255 intensity to hueMin (120, blue) -> hueMax (0, red)
        // We need to handle the wrap-around in HSV (0 and 180 are both red)
        hue = static_cast<int>(hueMin_ - normalizedIntensity * hueMin_);
    }

    // Ensure hue is in valid range [0, 179] for OpenCV
    hue = utils::clamp(hue, 0, 179);

    return hue;
}

float HSVThermalMapper::intensityToTemperature(int intensity) {
    // Map intensity linearly to temperature range
    float normalizedIntensity = intensity / 255.0f;

    // Linear mapping from intensity to temperature
    float temperature = tempRange_.minTemp +
                       normalizedIntensity * tempRange_.span();

    return temperature;
}

} // namespace thermal
} // namespace vision360
