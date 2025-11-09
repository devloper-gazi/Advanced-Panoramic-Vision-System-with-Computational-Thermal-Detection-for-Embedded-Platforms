/**
 * @file tflite_detector.hpp
 * @brief TensorFlow Lite object detector
 *
 * YOLOv8-Nano implementation using TensorFlow Lite with INT8 quantization
 * Target: 16ms inference, 31 mAP accuracy on embedded platforms
 */

#ifndef VISION360_ML_TFLITE_DETECTOR_HPP
#define VISION360_ML_TFLITE_DETECTOR_HPP

#include "model_interface.hpp"

#ifdef ENABLE_TFLITE

#include <memory>

// Forward declarations
namespace tflite {
    class FlatBufferModel;
    class Interpreter;
}

namespace vision360 {
namespace ml {

/**
 * @brief TensorFlow Lite object detector
 *
 * Implements YOLOv8-Nano or other detection models using TFLite.
 * Supports INT8 quantization and hardware acceleration (Coral TPU).
 */
class TFLiteDetector : public ModelInterface {
public:
    TFLiteDetector();
    ~TFLiteDetector() override;

    // ModelInterface implementation
    ErrorCode load(
        const std::string& modelPath,
        const MLConfig& config) override;

    bool isLoaded() const override { return model_ != nullptr; }

    ErrorCode infer(
        const cv::Mat& image,
        std::vector<Detection>& detections) override;

    Resolution getInputSize() const override { return inputSize_; }
    int getNumClasses() const override { return numClasses_; }
    std::vector<std::string> getClassLabels() const override { return classLabels_; }

    InferenceBackend getBackend() const override {
        return InferenceBackend::TFLITE;
    }

    /**
     * @brief Enable Edge TPU acceleration (Google Coral)
     * @param enable True to enable TPU
     * @return ErrorCode indicating success or failure
     */
    ErrorCode setTPUAcceleration(bool enable);

    /**
     * @brief Set number of CPU threads
     * @param numThreads Number of threads (default: 4)
     */
    void setNumThreads(int numThreads);

protected:
    std::vector<Detection> postprocessOutputs(
        const float* outputs,
        int numOutputs,
        const Resolution& imageSize) override;

private:
    /**
     * @brief Decode YOLO outputs to bounding boxes
     */
    std::vector<Detection> decodeYOLOOutputs(
        const float* outputs,
        int numOutputs,
        const Resolution& imageSize);

    /**
     * @brief Apply sigmoid activation
     */
    inline float sigmoid(float x) {
        return 1.0f / (1.0f + std::exp(-x));
    }

    std::unique_ptr<tflite::FlatBufferModel> model_;
    std::unique_ptr<tflite::Interpreter> interpreter_;

    Resolution inputSize_;
    int numClasses_;
    bool useTPU_;
    int numThreads_;
    bool isQuantized_;
};

} // namespace ml
} // namespace vision360

#endif // ENABLE_TFLITE
#endif // VISION360_ML_TFLITE_DETECTOR_HPP
