/**
 * @file zhang_calibrator.hpp
 * @brief Zhang's camera calibration method implementation
 *
 * Implements Zhang's calibration method using planar checkerboard patterns
 * to determine intrinsic parameters (focal length, principal point) and
 * distortion coefficients. Target: <0.5 pixels reprojection error.
 */

#ifndef VISION360_CALIBRATION_ZHANG_CALIBRATOR_HPP
#define VISION360_CALIBRATION_ZHANG_CALIBRATOR_HPP

#include "core/types.hpp"
#include <opencv2/calib3d.hpp>
#include <opencv2/imgproc.hpp>

namespace vision360 {
namespace calibration {

/**
 * @brief Calibration pattern type
 */
enum class PatternType {
    CHECKERBOARD,       ///< Checkerboard pattern
    CIRCLES_GRID,       ///< Symmetric circles grid
    ASYMMETRIC_CIRCLES  ///< Asymmetric circles grid
};

/**
 * @brief Calibration pattern configuration
 */
struct CalibrationPattern {
    PatternType type;           ///< Pattern type
    cv::Size boardSize;         ///< Number of inner corners (width × height)
    float squareSize;           ///< Physical size of square/circle (mm)

    CalibrationPattern()
        : type(PatternType::CHECKERBOARD)
        , boardSize(9, 6)
        , squareSize(25.0f)
    {}

    CalibrationPattern(PatternType t, cv::Size size, float sqSize)
        : type(t)
        , boardSize(size)
        , squareSize(sqSize)
    {}
};

/**
 * @brief Calibration result with statistics
 */
struct CalibrationResult {
    CameraCalibration calibration;      ///< Calibration parameters
    int numImagesUsed;                  ///< Number of images used
    int numCornersDetected;             ///< Total corners detected
    double avgReprojectionError;        ///< Average reprojection error
    std::vector<double> perViewErrors;  ///< Per-view reprojection errors
    bool success;                       ///< Calibration succeeded

    CalibrationResult()
        : numImagesUsed(0)
        , numCornersDetected(0)
        , avgReprojectionError(0.0)
        , success(false)
    {}

    /**
     * @brief Check if meets quality threshold (<0.5px)
     */
    bool meetsQualityTarget() const {
        return success && avgReprojectionError < 0.5;
    }
};

/**
 * @brief Zhang's camera calibration method
 *
 * Calibrates camera intrinsics and distortion using multiple views
 * of a planar calibration pattern (typically checkerboard).
 */
class ZhangCalibrator {
public:
    /**
     * @brief Constructor
     * @param pattern Calibration pattern configuration
     */
    explicit ZhangCalibrator(const CalibrationPattern& pattern);

    /**
     * @brief Add calibration image
     * @param image Input image
     * @param corners Output detected corners (optional)
     * @return True if pattern was detected successfully
     */
    bool addImage(const cv::Mat& image, std::vector<cv::Point2f>* corners = nullptr);

    /**
     * @brief Calibrate camera from collected images
     * @param imageSize Size of calibration images
     * @return Calibration result
     */
    CalibrationResult calibrate(const cv::Size& imageSize);

    /**
     * @brief Detect calibration pattern in image
     * @param image Input image
     * @param corners Output detected corners
     * @return True if pattern was detected
     */
    bool detectPattern(
        const cv::Mat& image,
        std::vector<cv::Point2f>& corners);

    /**
     * @brief Draw detected corners on image
     * @param image Input image
     * @param corners Detected corners
     * @param patternFound Whether pattern was found
     * @return Image with drawn corners
     */
    cv::Mat drawCorners(
        const cv::Mat& image,
        const std::vector<cv::Point2f>& corners,
        bool patternFound);

    /**
     * @brief Undistort image using calibration
     * @param image Input distorted image
     * @param calibration Camera calibration
     * @return Undistorted image
     */
    static cv::Mat undistortImage(
        const cv::Mat& image,
        const CameraCalibration& calibration);

    /**
     * @brief Save calibration to file
     * @param filename Output filename (YAML format)
     * @param calibration Calibration parameters
     * @return True if saved successfully
     */
    static bool saveCalibration(
        const std::string& filename,
        const CameraCalibration& calibration);

    /**
     * @brief Load calibration from file
     * @param filename Input filename (YAML format)
     * @param calibration Output calibration parameters
     * @return True if loaded successfully
     */
    static bool loadCalibration(
        const std::string& filename,
        CameraCalibration& calibration);

    /**
     * @brief Get number of collected images
     */
    size_t getNumImages() const { return imagePoints_.size(); }

    /**
     * @brief Clear collected calibration data
     */
    void clear();

    /**
     * @brief Set calibration flags
     */
    void setFlags(int flags) { calibrationFlags_ = flags; }

    /**
     * @brief Enable/disable subpixel corner refinement
     */
    void setSubpixelRefinement(bool enable) { useSubpixel_ = enable; }

private:
    /**
     * @brief Generate 3D object points for pattern
     */
    std::vector<cv::Point3f> generateObjectPoints();

    /**
     * @brief Refine corner locations to subpixel accuracy
     */
    void refineCorners(
        const cv::Mat& image,
        std::vector<cv::Point2f>& corners);

    CalibrationPattern pattern_;
    std::vector<std::vector<cv::Point2f>> imagePoints_;     ///< 2D image points
    std::vector<std::vector<cv::Point3f>> objectPoints_;    ///< 3D object points

    int calibrationFlags_;
    bool useSubpixel_;
};

} // namespace calibration
} // namespace vision360

#endif // VISION360_CALIBRATION_ZHANG_CALIBRATOR_HPP
