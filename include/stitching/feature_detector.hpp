/**
 * @file feature_detector.hpp
 * @brief Feature detection and matching for panorama stitching
 *
 * Implements ORB feature detection with 500-2000 keypoints per image
 * and FLANN-based matching for computational efficiency on embedded platforms.
 */

#ifndef VISION360_STITCHING_FEATURE_DETECTOR_HPP
#define VISION360_STITCHING_FEATURE_DETECTOR_HPP

#include "core/types.hpp"
#include <opencv2/features2d.hpp>
#include <opencv2/calib3d.hpp>
#include <vector>

namespace vision360 {
namespace stitching {

/**
 * @brief Feature matches between two images
 */
struct FeatureMatches {
    std::vector<cv::Point2f> srcPoints;     ///< Matched points in source image
    std::vector<cv::Point2f> dstPoints;     ///< Matched points in destination image
    std::vector<cv::DMatch> matches;        ///< OpenCV match objects
    int numInliers;                         ///< Number of RANSAC inliers
    double confidence;                      ///< Match confidence [0-1]

    FeatureMatches() : numInliers(0), confidence(0.0) {}

    bool isValid() const {
        return srcPoints.size() >= 4 && numInliers >= 4;
    }
};

/**
 * @brief ORB-based feature detector for real-time stitching
 *
 * Detects and matches features using ORB (Oriented FAST and Rotated BRIEF)
 * for computational efficiency. Uses FLANN matcher with LSH for fast matching.
 */
class FeatureDetector {
public:
    /**
     * @brief Constructor
     * @param numFeatures Number of ORB features to detect (500-2000)
     * @param matchRatio Lowe's ratio test threshold (typically 0.7)
     */
    explicit FeatureDetector(
        int numFeatures = 1000,
        float matchRatio = 0.7f);

    /**
     * @brief Detect keypoints and compute descriptors
     * @param image Input image
     * @param keypoints Output keypoints
     * @param descriptors Output descriptors
     */
    void detectAndCompute(
        const cv::Mat& image,
        std::vector<cv::KeyPoint>& keypoints,
        cv::Mat& descriptors);

    /**
     * @brief Match features between two images
     * @param descriptors1 Descriptors from first image
     * @param descriptors2 Descriptors from second image
     * @param matches Output matches
     */
    void matchFeatures(
        const cv::Mat& descriptors1,
        const cv::Mat& descriptors2,
        std::vector<cv::DMatch>& matches);

    /**
     * @brief Detect and match features between two images
     * @param image1 First image
     * @param image2 Second image
     * @return Feature matches with RANSAC filtering
     */
    FeatureMatches detectAndMatch(
        const cv::Mat& image1,
        const cv::Mat& image2);

    /**
     * @brief Filter matches using Lowe's ratio test
     * @param knnMatches KNN matches (k=2)
     * @param goodMatches Output filtered matches
     */
    void filterMatchesRatioTest(
        const std::vector<std::vector<cv::DMatch>>& knnMatches,
        std::vector<cv::DMatch>& goodMatches);

    /**
     * @brief Extract point correspondences from matches
     * @param keypoints1 Keypoints from first image
     * @param keypoints2 Keypoints from second image
     * @param matches Matches between images
     * @param points1 Output points from first image
     * @param points2 Output points from second image
     */
    void extractMatchedPoints(
        const std::vector<cv::KeyPoint>& keypoints1,
        const std::vector<cv::KeyPoint>& keypoints2,
        const std::vector<cv::DMatch>& matches,
        std::vector<cv::Point2f>& points1,
        std::vector<cv::Point2f>& points2);

    /**
     * @brief Visualize matches between two images
     * @param image1 First image
     * @param image2 Second image
     * @param matches Feature matches
     * @return Visualization image
     */
    cv::Mat visualizeMatches(
        const cv::Mat& image1,
        const cv::Mat& image2,
        const FeatureMatches& matches);

    /**
     * @brief Set number of features to detect
     */
    void setNumFeatures(int numFeatures);

    /**
     * @brief Set Lowe's ratio test threshold
     */
    void setMatchRatio(float ratio);

    /**
     * @brief Get feature detector statistics
     */
    struct Stats {
        int totalFeaturesDetected;
        int totalMatches;
        int inlierMatches;
        double matchingTime;
        double detectionTime;
    };

    Stats getStats() const { return stats_; }

private:
    cv::Ptr<cv::ORB> detector_;
    cv::Ptr<cv::DescriptorMatcher> matcher_;

    int numFeatures_;
    float matchRatio_;
    Stats stats_;
};

} // namespace stitching
} // namespace vision360

#endif // VISION360_STITCHING_FEATURE_DETECTOR_HPP
