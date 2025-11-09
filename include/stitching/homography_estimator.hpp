/**
 * @file homography_estimator.hpp
 * @brief Homography estimation using RANSAC and DLT
 *
 * Estimates homography transformations between overlapping camera views
 * using Direct Linear Transformation (DLT) with RANSAC for robust estimation.
 * Target: <3.5 pixels reprojection error.
 */

#ifndef VISION360_STITCHING_HOMOGRAPHY_ESTIMATOR_HPP
#define VISION360_STITCHING_HOMOGRAPHY_ESTIMATOR_HPP

#include "core/types.hpp"
#include "feature_detector.hpp"
#include <opencv2/calib3d.hpp>

namespace vision360 {
namespace stitching {

/**
 * @brief Homography estimation result
 */
struct HomographyResult {
    cv::Mat homography;                 ///< 3x3 homography matrix
    std::vector<uchar> inlierMask;      ///< RANSAC inlier mask
    int numInliers;                     ///< Number of inlier matches
    double reprojectionError;           ///< RMS reprojection error (pixels)
    bool isValid;                       ///< Whether estimation succeeded

    HomographyResult()
        : numInliers(0)
        , reprojectionError(std::numeric_limits<double>::max())
        , isValid(false)
    {}

    /**
     * @brief Check if meets quality threshold (<3.5px error)
     */
    bool meetsQualityTarget() const {
        return isValid && reprojectionError < 3.5;
    }
};

/**
 * @brief Homography estimator using RANSAC and DLT
 *
 * Estimates homography transformations between image pairs for stitching.
 * Uses OpenCV's RANSAC implementation with configurable thresholds.
 */
class HomographyEstimator {
public:
    /**
     * @brief Constructor
     * @param ransacThreshold RANSAC reprojection threshold (pixels)
     * @param confidence RANSAC confidence level (0-1)
     * @param maxIters Maximum RANSAC iterations
     */
    explicit HomographyEstimator(
        float ransacThreshold = 3.5f,
        double confidence = 0.995,
        int maxIters = 2000);

    /**
     * @brief Estimate homography from feature matches
     * @param matches Feature matches between images
     * @return Homography estimation result
     */
    HomographyResult estimate(const FeatureMatches& matches);

    /**
     * @brief Estimate homography from point correspondences
     * @param srcPoints Points in source image
     * @param dstPoints Corresponding points in destination image
     * @return Homography estimation result
     */
    HomographyResult estimate(
        const std::vector<cv::Point2f>& srcPoints,
        const std::vector<cv::Point2f>& dstPoints);

    /**
     * @brief Calculate reprojection error
     * @param srcPoints Source points
     * @param dstPoints Destination points
     * @param homography Homography matrix
     * @return RMS reprojection error in pixels
     */
    double calculateReprojectionError(
        const std::vector<cv::Point2f>& srcPoints,
        const std::vector<cv::Point2f>& dstPoints,
        const cv::Mat& homography);

    /**
     * @brief Warp point using homography
     * @param point Input point
     * @param homography Homography matrix
     * @return Warped point
     */
    cv::Point2f warpPoint(
        const cv::Point2f& point,
        const cv::Mat& homography);

    /**
     * @brief Warp multiple points using homography
     * @param points Input points
     * @param homography Homography matrix
     * @return Warped points
     */
    std::vector<cv::Point2f> warpPoints(
        const std::vector<cv::Point2f>& points,
        const cv::Mat& homography);

    /**
     * @brief Compute corners of warped image
     * @param imageSize Original image size
     * @param homography Homography matrix
     * @return Four corner points after transformation
     */
    std::vector<cv::Point2f> computeWarpedCorners(
        const cv::Size& imageSize,
        const cv::Mat& homography);

    /**
     * @brief Compute bounding box of warped image
     * @param imageSize Original image size
     * @param homography Homography matrix
     * @return Bounding rectangle
     */
    cv::Rect computeWarpedBounds(
        const cv::Size& imageSize,
        const cv::Mat& homography);

    /**
     * @brief Set RANSAC parameters
     */
    void setRansacThreshold(float threshold) { ransacThreshold_ = threshold; }
    void setConfidence(double confidence) { confidence_ = confidence; }
    void setMaxIterations(int maxIters) { maxIters_ = maxIters; }

    /**
     * @brief Get RANSAC parameters
     */
    float getRansacThreshold() const { return ransacThreshold_; }
    double getConfidence() const { return confidence_; }
    int getMaxIterations() const { return maxIters_; }

private:
    float ransacThreshold_;     ///< RANSAC inlier threshold (pixels)
    double confidence_;         ///< RANSAC confidence level
    int maxIters_;              ///< Maximum RANSAC iterations
};

} // namespace stitching
} // namespace vision360

#endif // VISION360_STITCHING_HOMOGRAPHY_ESTIMATOR_HPP
