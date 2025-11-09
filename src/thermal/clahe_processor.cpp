/**
 * @file clahe_processor.cpp
 * @brief CLAHE (Contrast Limited Adaptive Histogram Equalization) processor implementation
 *
 * Implements CLAHE for local contrast enhancement with 8x8 tile grids
 * and clip limits of 2.0-3.0 for optimal thermal-like visualization.
 */

#include "thermal/clahe_processor.hpp"
#include "core/utils.hpp"
#include <opencv2/imgproc.hpp>

namespace vision360 {
namespace thermal {

CLAHEProcessor::CLAHEProcessor(int tileSize, double clipLimit)
    : tileSize_(tileSize)
    , clipLimit_(clipLimit)
{
    LOG_INFO("CLAHEProcessor: Initialized with tileSize=", tileSize_,
             ", clipLimit=", clipLimit_);

    updateCLAHE();
}

cv::Mat CLAHEProcessor::process(const cv::Mat& image) {
    if (image.empty()) {
        LOG_ERROR("CLAHEProcessor: Input image is empty");
        return cv::Mat();
    }

    // Ensure we have a grayscale image
    cv::Mat gray;
    if (image.channels() == 3) {
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    } else if (image.channels() == 1) {
        gray = image.clone();
    } else {
        LOG_ERROR("CLAHEProcessor: Unsupported number of channels: ", image.channels());
        return cv::Mat();
    }

    // Apply CLAHE
    cv::Mat enhanced;
    clahe_->apply(gray, enhanced);

    return enhanced;
}

cv::Mat CLAHEProcessor::processColor(const cv::Mat& image) {
    if (image.empty()) {
        LOG_ERROR("CLAHEProcessor: Input image is empty");
        return cv::Mat();
    }

    if (image.channels() != 3) {
        LOG_ERROR("CLAHEProcessor: Expected 3-channel color image, got ",
                 image.channels(), " channels");
        return cv::Mat();
    }

    // Split into channels
    std::vector<cv::Mat> channels;
    cv::split(image, channels);

    // Apply CLAHE to each channel independently
    for (size_t i = 0; i < channels.size(); ++i) {
        clahe_->apply(channels[i], channels[i]);
    }

    // Merge channels back
    cv::Mat enhanced;
    cv::merge(channels, enhanced);

    return enhanced;
}

cv::Mat CLAHEProcessor::processLAB(const cv::Mat& image) {
    if (image.empty()) {
        LOG_ERROR("CLAHEProcessor: Input image is empty");
        return cv::Mat();
    }

    if (image.channels() != 3) {
        LOG_ERROR("CLAHEProcessor: Expected 3-channel BGR image, got ",
                 image.channels(), " channels");
        return cv::Mat();
    }

    // Convert BGR to LAB color space
    cv::Mat lab;
    cv::cvtColor(image, lab, cv::COLOR_BGR2Lab);

    // Split LAB channels
    std::vector<cv::Mat> labChannels;
    cv::split(lab, labChannels);

    // Apply CLAHE only to L (luminance) channel
    clahe_->apply(labChannels[0], labChannels[0]);

    // Merge channels back
    cv::Mat labEnhanced;
    cv::merge(labChannels, labEnhanced);

    // Convert back to BGR
    cv::Mat enhanced;
    cv::cvtColor(labEnhanced, enhanced, cv::COLOR_Lab2BGR);

    return enhanced;
}

void CLAHEProcessor::setTileSize(int tileSize) {
    if (tileSize < 1) {
        LOG_WARNING("CLAHEProcessor: Invalid tile size ", tileSize,
                   ", must be >= 1. Using 1.");
        tileSize = 1;
    }

    if (tileSize_ != tileSize) {
        tileSize_ = tileSize;
        updateCLAHE();
        LOG_INFO("CLAHEProcessor: Tile size set to ", tileSize_);
    }
}

void CLAHEProcessor::setClipLimit(double clipLimit) {
    if (clipLimit <= 0.0) {
        LOG_WARNING("CLAHEProcessor: Invalid clip limit ", clipLimit,
                   ", must be > 0. Using 1.0.");
        clipLimit = 1.0;
    }

    if (clipLimit_ != clipLimit) {
        clipLimit_ = clipLimit;
        updateCLAHE();
        LOG_INFO("CLAHEProcessor: Clip limit set to ", clipLimit_);
    }
}

cv::Mat CLAHEProcessor::processAdaptive(const cv::Mat& image) {
    if (image.empty()) {
        LOG_ERROR("CLAHEProcessor: Input image is empty");
        return cv::Mat();
    }

    // Ensure we have a grayscale image
    cv::Mat gray;
    if (image.channels() == 3) {
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    } else if (image.channels() == 1) {
        gray = image.clone();
    } else {
        LOG_ERROR("CLAHEProcessor: Unsupported number of channels: ", image.channels());
        return cv::Mat();
    }

    // Estimate optimal clip limit based on image statistics
    double optimalClipLimit = estimateOptimalClipLimit(gray);

    // Temporarily create CLAHE with optimal parameters
    cv::Ptr<cv::CLAHE> adaptiveClahe = cv::createCLAHE();
    adaptiveClahe->setClipLimit(optimalClipLimit);
    adaptiveClahe->setTilesGridSize(cv::Size(tileSize_, tileSize_));

    // Apply CLAHE
    cv::Mat enhanced;
    adaptiveClahe->apply(gray, enhanced);

    LOG_DEBUG("CLAHEProcessor: Applied adaptive CLAHE with clip limit ",
             optimalClipLimit);

    return enhanced;
}

void CLAHEProcessor::updateCLAHE() {
    // Create CLAHE object with current parameters
    clahe_ = cv::createCLAHE();
    clahe_->setClipLimit(clipLimit_);
    clahe_->setTilesGridSize(cv::Size(tileSize_, tileSize_));

    LOG_DEBUG("CLAHEProcessor: Updated CLAHE object with tileSize=",
             tileSize_, ", clipLimit=", clipLimit_);
}

double CLAHEProcessor::estimateOptimalClipLimit(const cv::Mat& image) {
    // Calculate image statistics
    cv::Scalar mean, stddev;
    cv::meanStdDev(image, mean, stddev);

    double meanValue = mean[0];
    double stdValue = stddev[0];

    // Normalize standard deviation to 0-1 range (assuming max std ~128)
    double normalizedStd = std::min(stdValue / 128.0, 1.0);

    // Calculate optimal clip limit based on contrast
    // Low contrast (low std) -> higher clip limit (more enhancement)
    // High contrast (high std) -> lower clip limit (less enhancement)
    double optimalClipLimit = 1.5 + (1.0 - normalizedStd) * 2.5;

    // Clamp to reasonable range [1.5, 4.0]
    optimalClipLimit = utils::clamp(optimalClipLimit, 1.5, 4.0);

    LOG_DEBUG("CLAHEProcessor: Image mean=", meanValue,
             ", std=", stdValue,
             ", optimal clip limit=", optimalClipLimit);

    return optimalClipLimit;
}

} // namespace thermal
} // namespace vision360
