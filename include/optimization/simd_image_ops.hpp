/**
 * @file simd_image_ops.hpp
 * @brief SIMD-optimized image processing operations
 *
 * Provides SIMD-accelerated implementations of common image operations:
 * - Color space conversion (RGB/BGR/YUV)
 * - Gaussian blur and filtering
 * - Image scaling and warping
 * Target: 30-48% speedup on NEON, 2-4x on AVX2
 */

#ifndef VISION360_OPTIMIZATION_SIMD_IMAGE_OPS_HPP
#define VISION360_OPTIMIZATION_SIMD_IMAGE_OPS_HPP

#include "simd_utils.hpp"
#include <opencv2/core.hpp>

namespace vision360 {
namespace simd {

/**
 * @brief SIMD-optimized BGR to RGB conversion
 * @param src Source BGR image
 * @param dst Destination RGB image
 */
void convertBGRtoRGB_SIMD(const cv::Mat& src, cv::Mat& dst);

/**
 * @brief SIMD-optimized BGR to grayscale conversion
 * @param src Source BGR image
 * @param dst Destination grayscale image
 *
 * Uses standard weights: Y = 0.299*R + 0.587*G + 0.114*B
 */
void convertBGRtoGray_SIMD(const cv::Mat& src, cv::Mat& dst);

/**
 * @brief SIMD-optimized RGB to HSV conversion
 * @param src Source RGB image
 * @param dst Destination HSV image
 */
void convertRGBtoHSV_SIMD(const cv::Mat& src, cv::Mat& dst);

/**
 * @brief SIMD-optimized horizontal Gaussian blur
 * @param src Source image
 * @param dst Destination image
 * @param kernel Gaussian kernel (1D, horizontal)
 */
void gaussianBlurHorizontal_SIMD(
    const cv::Mat& src,
    cv::Mat& dst,
    const std::vector<float>& kernel);

/**
 * @brief SIMD-optimized vertical Gaussian blur
 * @param src Source image
 * @param dst Destination image
 * @param kernel Gaussian kernel (1D, vertical)
 */
void gaussianBlurVertical_SIMD(
    const cv::Mat& src,
    cv::Mat& dst,
    const std::vector<float>& kernel);

/**
 * @brief SIMD-optimized separable Gaussian blur
 * @param src Source image
 * @param dst Destination image
 * @param sigma Gaussian sigma
 */
void gaussianBlur_SIMD(
    const cv::Mat& src,
    cv::Mat& dst,
    float sigma);

/**
 * @brief SIMD-optimized image addition
 * @param src1 First source image
 * @param src2 Second source image
 * @param dst Destination image (src1 + src2)
 */
void add_SIMD(
    const cv::Mat& src1,
    const cv::Mat& src2,
    cv::Mat& dst);

/**
 * @brief SIMD-optimized weighted image addition
 * @param src1 First source image
 * @param alpha Weight for src1
 * @param src2 Second source image
 * @param beta Weight for src2
 * @param dst Destination image (alpha*src1 + beta*src2)
 */
void addWeighted_SIMD(
    const cv::Mat& src1,
    float alpha,
    const cv::Mat& src2,
    float beta,
    cv::Mat& dst);

/**
 * @brief SIMD-optimized scalar multiplication
 * @param src Source image
 * @param scalar Multiplication factor
 * @param dst Destination image
 */
void multiply_SIMD(
    const cv::Mat& src,
    float scalar,
    cv::Mat& dst);

/**
 * @brief SIMD-optimized image normalization
 * @param src Source image
 * @param dst Destination image (normalized to [0, 1])
 */
void normalize_SIMD(const cv::Mat& src, cv::Mat& dst);

/**
 * @brief SIMD-optimized histogram computation
 * @param src Source grayscale image
 * @param histogram Output histogram (256 bins)
 */
void computeHistogram_SIMD(
    const cv::Mat& src,
    std::vector<int>& histogram);

/**
 * @brief SIMD-optimized integral image computation
 * @param src Source image
 * @param integral Output integral image
 */
void computeIntegralImage_SIMD(
    const cv::Mat& src,
    cv::Mat& integral);

/**
 * @brief SIMD-optimized bilinear interpolation
 * @param src Source image
 * @param x X coordinate (float)
 * @param y Y coordinate (float)
 * @return Interpolated pixel value
 */
cv::Vec3b bilinearInterpolate_SIMD(
    const cv::Mat& src,
    float x,
    float y);

/**
 * @brief SIMD-optimized image resize (nearest neighbor)
 * @param src Source image
 * @param dst Destination image
 * @param dsize Destination size
 */
void resizeNearestNeighbor_SIMD(
    const cv::Mat& src,
    cv::Mat& dst,
    const cv::Size& dsize);

/**
 * @brief SIMD-optimized saturation adjustment
 * @param src Source BGR image
 * @param dst Destination BGR image
 * @param saturationScale Saturation scaling factor
 */
void adjustSaturation_SIMD(
    const cv::Mat& src,
    cv::Mat& dst,
    float saturationScale);

/**
 * @brief SIMD-optimized brightness adjustment
 * @param src Source image
 * @param dst Destination image
 * @param brightness Brightness offset (-255 to 255)
 */
void adjustBrightness_SIMD(
    const cv::Mat& src,
    cv::Mat& dst,
    int brightness);

/**
 * @brief SIMD-optimized contrast adjustment
 * @param src Source image
 * @param dst Destination image
 * @param contrast Contrast factor (1.0 = no change)
 */
void adjustContrast_SIMD(
    const cv::Mat& src,
    cv::Mat& dst,
    float contrast);

/**
 * @brief Image processing dispatcher with SIMD fallback
 *
 * Automatically selects SIMD or scalar implementation based on
 * availability and data alignment.
 */
class ImageProcessor {
public:
    ImageProcessor();

    /**
     * @brief Convert color space with automatic SIMD selection
     */
    void convertColor(
        const cv::Mat& src,
        cv::Mat& dst,
        int code);  // cv::COLOR_BGR2RGB, etc.

    /**
     * @brief Gaussian blur with automatic SIMD selection
     */
    void gaussianBlur(
        const cv::Mat& src,
        cv::Mat& dst,
        float sigma);

    /**
     * @brief Check if SIMD is being used
     */
    bool usingSIMD() const { return useSIMD_; }

    /**
     * @brief Force enable/disable SIMD
     */
    void setSIMDEnabled(bool enabled) { useSIMD_ = enabled && isSIMDAvailable(); }

private:
    bool useSIMD_;
};

} // namespace simd
} // namespace vision360

#endif // VISION360_OPTIMIZATION_SIMD_IMAGE_OPS_HPP
