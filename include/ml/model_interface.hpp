/**
 * @file model_interface.hpp
 * @brief Abstract interface for ML inference engines
 *
 * Provides unified API for object detection across TensorFlow Lite,
 * NCNN, and other inference frameworks.
 */

#ifndef VISION360_ML_MODEL_INTERFACE_HPP
#define VISION360_ML_MODEL_INTERFACE_HPP

#include "core/types.hpp"
#include <opencv2/core.hpp>
#include <vector>
#include <string>

namespace vision360 {
namespace ml {

/**
 * @brief ML inference backend type
 */
enum class InferenceBackend {
    TFLITE,         ///< TensorFlow Lite
    NCNN,           ///< NCNN (Tencent)
    ONNX,           ///< ONNX Runtime
    OPENCV_DNN      ///< OpenCV DNN module
};

/**
 * @brief Abstract ML model interface
 *
 * Base class for object detection and classification models.
 * Implementations handle framework-specific details.
 */
class ModelInterface {
public:
    virtual ~ModelInterface() = default;

    /**
     * @brief Load model from file
     * @param modelPath Path to model file
     * @param config ML configuration
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode load(
        const std::string& modelPath,
        const MLConfig& config) = 0;

    /**
     * @brief Check if model is loaded
     */
    virtual bool isLoaded() const = 0;

    /**
     * @brief Run inference on image
     * @param image Input image
     * @param detections Output detections
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode infer(
        const cv::Mat& image,
        std::vector<Detection>& detections) = 0;

    /**
     * @brief Run inference with timing information
     * @param image Input image
     * @param detections Output detections
     * @param inferenceTime Output inference time (ms)
     * @return ErrorCode indicating success or failure
     */
    virtual ErrorCode inferWithTiming(
        const cv::Mat& image,
        std::vector<Detection>& detections,
        double& inferenceTime);

    /**
     * @brief Get model input size
     */
    virtual Resolution getInputSize() const = 0;

    /**
     * @brief Get number of classes
     */
    virtual int getNumClasses() const = 0;

    /**
     * @brief Get class labels
     */
    virtual std::vector<std::string> getClassLabels() const = 0;

    /**
     * @brief Set confidence threshold
     */
    virtual void setConfidenceThreshold(float threshold) {
        confidenceThreshold_ = threshold;
    }

    /**
     * @brief Set NMS threshold
     */
    virtual void setNMSThreshold(float threshold) {
        nmsThreshold_ = threshold;
    }

    /**
     * @brief Get inference backend type
     */
    virtual InferenceBackend getBackend() const = 0;

    /**
     * @brief Get backend name as string
     */
    std::string getBackendName() const {
        switch (getBackend()) {
            case InferenceBackend::TFLITE: return "TensorFlow Lite";
            case InferenceBackend::NCNN: return "NCNN";
            case InferenceBackend::ONNX: return "ONNX Runtime";
            case InferenceBackend::OPENCV_DNN: return "OpenCV DNN";
            default: return "Unknown";
        }
    }

    /**
     * @brief Get performance statistics
     */
    struct InferenceStats {
        double avgInferenceTime;    ///< Average inference time (ms)
        double minInferenceTime;    ///< Minimum inference time (ms)
        double maxInferenceTime;    ///< Maximum inference time (ms)
        int totalInferences;        ///< Total number of inferences
        int totalDetections;        ///< Total objects detected
    };

    virtual InferenceStats getStats() const { return stats_; }

protected:
    float confidenceThreshold_ = 0.5f;
    float nmsThreshold_ = 0.45f;
    InferenceStats stats_;
    std::vector<std::string> classLabels_;

    /**
     * @brief Update inference statistics
     */
    void updateStats(double inferenceTime, int numDetections) {
        stats_.totalInferences++;
        stats_.totalDetections += numDetections;

        if (stats_.totalInferences == 1) {
            stats_.avgInferenceTime = inferenceTime;
            stats_.minInferenceTime = inferenceTime;
            stats_.maxInferenceTime = inferenceTime;
        } else {
            // Running average
            stats_.avgInferenceTime =
                (stats_.avgInferenceTime * (stats_.totalInferences - 1) + inferenceTime)
                / stats_.totalInferences;
            stats_.minInferenceTime = std::min(stats_.minInferenceTime, inferenceTime);
            stats_.maxInferenceTime = std::max(stats_.maxInferenceTime, inferenceTime);
        }
    }

    /**
     * @brief Load class labels from file
     */
    ErrorCode loadLabels(const std::string& labelsPath);

    /**
     * @brief Preprocess image for model input
     */
    virtual cv::Mat preprocessImage(const cv::Mat& image, const Resolution& inputSize);

    /**
     * @brief Postprocess raw model outputs to detections
     */
    virtual std::vector<Detection> postprocessOutputs(
        const float* outputs,
        int numOutputs,
        const Resolution& imageSize) = 0;
};

} // namespace ml
} // namespace vision360

#endif // VISION360_ML_MODEL_INTERFACE_HPP
