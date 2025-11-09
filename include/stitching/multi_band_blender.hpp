/**
 * @file multi_band_blender.hpp
 * @brief Multi-band blending using Laplacian pyramids
 *
 * Implements seamless image blending using Laplacian pyramid decomposition
 * for smooth transitions between overlapping camera views in panoramas.
 */

#ifndef VISION360_STITCHING_MULTI_BAND_BLENDER_HPP
#define VISION360_STITCHING_MULTI_BAND_BLENDER_HPP

#include "core/types.hpp"
#include "homography_estimator.hpp"
#include <opencv2/imgproc.hpp>
#include <vector>

namespace vision360 {
namespace stitching {

/**
 * @brief Multi-band blending configuration
 */
struct BlendConfig {
    int numBands;               ///< Number of pyramid levels (typically 4-6)
    bool useSeamMasks;          ///< Use seam-finding for optimal blending
    float blendStrength;        ///< Blending strength (0-1)
    bool compensateExposure;    ///< Apply exposure compensation

    BlendConfig()
        : numBands(5)
        , useSeamMasks(true)
        , blendStrength(1.0f)
        , compensateExposure(true)
    {}
};

/**
 * @brief Multi-band blender using Laplacian pyramids
 *
 * Creates seamless panoramas by blending images in frequency domain
 * using Laplacian pyramid decomposition. Reduces visible seams and
 * exposure differences between cameras.
 */
class MultiBandBlender {
public:
    /**
     * @brief Constructor
     * @param config Blending configuration
     */
    explicit MultiBandBlender(const BlendConfig& config = BlendConfig());

    /**
     * @brief Blend two images using homography
     * @param image1 First image
     * @param image2 Second image
     * @param homography Homography from image1 to image2
     * @return Blended panorama
     */
    cv::Mat blend(
        const cv::Mat& image1,
        const cv::Mat& image2,
        const cv::Mat& homography);

    /**
     * @brief Blend multiple images into panorama
     * @param images Input images
     * @param homographies Homographies for each image pair
     * @return Blended panorama
     */
    cv::Mat blendMultiple(
        const std::vector<cv::Mat>& images,
        const std::vector<cv::Mat>& homographies);

    /**
     * @brief Create Laplacian pyramid
     * @param image Input image
     * @param levels Number of pyramid levels
     * @return Laplacian pyramid (vector of levels)
     */
    std::vector<cv::Mat> buildLaplacianPyramid(
        const cv::Mat& image,
        int levels);

    /**
     * @brief Create Gaussian pyramid
     * @param image Input image
     * @param levels Number of pyramid levels
     * @return Gaussian pyramid (vector of levels)
     */
    std::vector<cv::Mat> buildGaussianPyramid(
        const cv::Mat& image,
        int levels);

    /**
     * @brief Reconstruct image from Laplacian pyramid
     * @param pyramid Laplacian pyramid
     * @return Reconstructed image
     */
    cv::Mat reconstructFromPyramid(
        const std::vector<cv::Mat>& pyramid);

    /**
     * @brief Apply exposure compensation
     * @param images Input images
     * @return Exposure-compensated images
     */
    std::vector<cv::Mat> compensateExposure(
        const std::vector<cv::Mat>& images);

    /**
     * @brief Find optimal seam between overlapping regions
     * @param image1 First image
     * @param image2 Second image
     * @param overlapRegion Region of overlap
     * @return Seam mask
     */
    cv::Mat findSeam(
        const cv::Mat& image1,
        const cv::Mat& image2,
        const cv::Rect& overlapRegion);

    /**
     * @brief Create blend mask for smooth transition
     * @param size Image size
     * @param overlapRegion Region of overlap
     * @return Blend mask (0-1 float)
     */
    cv::Mat createBlendMask(
        const cv::Size& size,
        const cv::Rect& overlapRegion);

    /**
     * @brief Set blending configuration
     */
    void setConfig(const BlendConfig& config) { config_ = config; }

    /**
     * @brief Get current configuration
     */
    const BlendConfig& getConfig() const { return config_; }

private:
    /**
     * @brief Blend two Laplacian pyramids
     */
    std::vector<cv::Mat> blendPyramids(
        const std::vector<cv::Mat>& pyramid1,
        const std::vector<cv::Mat>& pyramid2,
        const std::vector<cv::Mat>& maskPyramid);

    /**
     * @brief Compute optimal panorama canvas size
     */
    cv::Size computeCanvasSize(
        const std::vector<cv::Mat>& images,
        const std::vector<cv::Mat>& homographies);

    /**
     * @brief Warp image to panorama canvas
     */
    cv::Mat warpToCanvas(
        const cv::Mat& image,
        const cv::Mat& homography,
        const cv::Size& canvasSize);

    BlendConfig config_;
};

} // namespace stitching
} // namespace vision360

#endif // VISION360_STITCHING_MULTI_BAND_BLENDER_HPP
