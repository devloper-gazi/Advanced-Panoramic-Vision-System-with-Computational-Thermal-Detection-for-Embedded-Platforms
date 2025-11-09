/**
 * @file clahe_processor.hpp
 * @brief CLAHE (Contrast Limited Adaptive Histogram Equalization) processor
 *
 * Implements CLAHE for local contrast enhancement with 8x8 tile grids
 * and clip limits of 2.0-3.0 for optimal thermal-like visualization.
 */

#ifndef VISION360_THERMAL_CLAHE_PROCESSOR_HPP
#define VISION360_THERMAL_CLAHE_PROCESSOR_HPP

#include "core/types.hpp"
#include <opencv2/imgproc.hpp>

namespace vision360 {
namespace thermal {

/**
 * @brief CLAHE processor for adaptive contrast enhancement
 *
 * Applies Contrast Limited Adaptive Histogram Equalization to enhance
 * local contrast while preventing over-amplification of noise.
 * Optimal for thermal imaging and low-light enhancement.
 */
class CLAHEProcessor {
public:
    /**
     * @brief Constructor
     * @param tileSize Tile grid size (typically 8 for 8x8 tiles)
     * @param clipLimit Contrast limit (2.0-3.0 recommended)
     */
    explicit CLAHEProcessor(
        int tileSize = 8,
        double clipLimit = 2.5);

    /**
     * @brief Apply CLAHE to grayscale image
     * @param image Input grayscale image
     * @return Enhanced image
     */
    cv::Mat process(const cv::Mat& image);

    /**
     * @brief Apply CLAHE to color image (per channel)
     * @param image Input color image (BGR)
     * @return Enhanced color image
     */
    cv::Mat processColor(const cv::Mat& image);

    /**
     * @brief Apply CLAHE in LAB color space (L channel only)
     * @param image Input BGR image
     * @return Enhanced BGR image
     */
    cv::Mat processLAB(const cv::Mat& image);

    /**
     * @brief Set tile grid size
     * @param tileSize Tile size (e.g., 8 for 8x8)
     */
    void setTileSize(int tileSize);

    /**
     * @brief Set contrast clip limit
     * @param clipLimit Clip limit (typically 2.0-3.0)
     */
    void setClipLimit(double clipLimit);

    /**
     * @brief Get current tile size
     */
    int getTileSize() const { return tileSize_; }

    /**
     * @brief Get current clip limit
     */
    double getClipLimit() const { return clipLimit_; }

    /**
     * @brief Apply adaptive enhancement based on image statistics
     * @param image Input image
     * @return Enhanced image with auto-tuned parameters
     */
    cv::Mat processAdaptive(const cv::Mat& image);

private:
    /**
     * @brief Recreate CLAHE object with current parameters
     */
    void updateCLAHE();

    /**
     * @brief Analyze image to determine optimal clip limit
     * @param image Input image
     * @return Recommended clip limit
     */
    double estimateOptimalClipLimit(const cv::Mat& image);

    int tileSize_;
    double clipLimit_;
    cv::Ptr<cv::CLAHE> clahe_;
};

} // namespace thermal
} // namespace vision360

#endif // VISION360_THERMAL_CLAHE_PROCESSOR_HPP
