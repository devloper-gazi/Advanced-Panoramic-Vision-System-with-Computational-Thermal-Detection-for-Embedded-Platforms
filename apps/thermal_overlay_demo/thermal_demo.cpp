/**
 * @file thermal_demo.cpp
 * @brief Thermal overlay demonstration application
 *
 * Demonstrates RGB to thermal-like conversion using HSV mapping and CLAHE.
 * Supports live camera feed or video file input.
 */

#include <hal/camera_factory.hpp>
#include <thermal/hsv_thermal.hpp>
#include <thermal/clahe_processor.hpp>
#include <core/utils.hpp>

#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <string>

using namespace vision360;

/**
 * @brief Application configuration
 */
struct AppConfig {
    std::string inputSource;        // Camera ID or video file path
    std::string outputFile;         // Output video file (optional)
    std::string mode;               // Thermal mode: "hsv", "clahe", "both"
    float claheClip;                // CLAHE clip limit
    int tileSize;                   // CLAHE tile size
    bool showSideBySide;            // Show original and thermal side by side
    bool isCamera;                  // True if input is camera, false for video
    int cameraId;                   // Camera device ID

    AppConfig()
        : inputSource("0")
        , outputFile("")
        , mode("hsv")
        , claheClip(2.5f)
        , tileSize(8)
        , showSideBySide(true)
        , isCamera(true)
        , cameraId(0)
    {}
};

/**
 * @brief Parse command line arguments
 */
AppConfig parseArgs(int argc, char** argv) {
    AppConfig config;

    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        if (arg == "--input" && i + 1 < argc) {
            config.inputSource = argv[++i];
            // Check if input is a number (camera ID) or file path
            try {
                config.cameraId = std::stoi(config.inputSource);
                config.isCamera = true;
            } catch (...) {
                config.isCamera = false;
            }
        } else if (arg == "--output" && i + 1 < argc) {
            config.outputFile = argv[++i];
        } else if (arg == "--mode" && i + 1 < argc) {
            config.mode = argv[++i];
        } else if (arg == "--clahe-clip" && i + 1 < argc) {
            config.claheClip = std::stof(argv[++i]);
        } else if (arg == "--tile-size" && i + 1 < argc) {
            config.tileSize = std::stoi(argv[++i]);
        } else if (arg == "--side-by-side") {
            config.showSideBySide = true;
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Thermal Overlay Demo\n\n"
                      << "Usage: thermal_demo [options]\n\n"
                      << "Options:\n"
                      << "  --input <source>      Input source (camera ID or video file)\n"
                      << "  --output <file>       Output video file (optional)\n"
                      << "  --mode <mode>         Thermal mode: hsv, clahe, both (default: hsv)\n"
                      << "  --clahe-clip <value>  CLAHE clip limit (default: 2.5)\n"
                      << "  --tile-size <size>    CLAHE tile size (default: 8)\n"
                      << "  --side-by-side        Show original and thermal side by side\n"
                      << "  --help, -h            Show this help message\n\n"
                      << "Examples:\n"
                      << "  thermal_demo --input 0 --mode hsv\n"
                      << "  thermal_demo --input video.mp4 --output thermal.mp4 --mode both\n";
            exit(0);
        }
    }

    return config;
}

/**
 * @brief Process frame with thermal mapping
 */
cv::Mat processThermal(
    const cv::Mat& frame,
    thermal::HSVThermalMapper& thermalMapper,
    thermal::CLAHEProcessor& clahe,
    const AppConfig& config)
{
    if (config.mode == "hsv") {
        return thermalMapper.map(frame);
    } else if (config.mode == "clahe") {
        cv::Mat enhanced = clahe.processLAB(frame);
        return enhanced;
    } else if (config.mode == "both") {
        // Apply CLAHE first, then thermal mapping
        cv::Mat enhanced = clahe.processLAB(frame);
        return thermalMapper.map(enhanced);
    }

    return frame.clone();
}

/**
 * @brief Main application
 */
int main(int argc, char** argv) {
    // Parse arguments
    AppConfig config = parseArgs(argc, argv);

    LOG_INFO("Thermal Overlay Demo");
    LOG_INFO("Input: ", config.inputSource);
    LOG_INFO("Mode: ", config.mode);
    LOG_INFO("CLAHE clip: ", config.claheClip);

    // Create thermal mapper and CLAHE processor
    thermal::HSVThermalMapper thermalMapper(true, false);
    thermal::CLAHEProcessor clahe(config.tileSize, config.claheClip);

    // Open input source
    cv::VideoCapture capture;

    if (config.isCamera) {
        LOG_INFO("Opening camera ", config.cameraId);
        capture.open(config.cameraId);
    } else {
        LOG_INFO("Opening video file: ", config.inputSource);
        capture.open(config.inputSource);
    }

    if (!capture.isOpened()) {
        LOG_ERROR("Failed to open input source: ", config.inputSource);
        return -1;
    }

    // Get input properties
    int frameWidth = static_cast<int>(capture.get(cv::CAP_PROP_FRAME_WIDTH));
    int frameHeight = static_cast<int>(capture.get(cv::CAP_PROP_FRAME_HEIGHT));
    double fps = capture.get(cv::CAP_PROP_FPS);
    if (fps == 0) fps = 30.0;  // Default for cameras

    LOG_INFO("Input resolution: ", frameWidth, "x", frameHeight);
    LOG_INFO("Input FPS: ", fps);

    // Create video writer if output specified
    cv::VideoWriter writer;
    if (!config.outputFile.empty()) {
        int outputWidth = config.showSideBySide ? frameWidth * 2 : frameWidth;
        int fourcc = cv::VideoWriter::fourcc('m', 'p', '4', 'v');

        writer.open(config.outputFile, fourcc, fps,
                    cv::Size(outputWidth, frameHeight));

        if (!writer.isOpened()) {
            LOG_WARNING("Failed to open output file: ", config.outputFile);
        } else {
            LOG_INFO("Recording to: ", config.outputFile);
        }
    }

    // Create windows
    cv::namedWindow("Thermal Overlay Demo", cv::WINDOW_NORMAL);

    // FPS counter
    utils::FPSCounter fpsCounter;
    cv::Mat frame, thermalFrame, displayFrame;

    LOG_INFO("Press 'q' to quit, 's' to toggle side-by-side view");

    while (true) {
        // Capture frame
        if (!capture.read(frame)) {
            LOG_INFO("End of video stream");
            break;
        }

        // Process thermal
        thermalFrame = processThermal(frame, thermalMapper, clahe, config);

        // Create display frame
        if (config.showSideBySide) {
            displayFrame = cv::Mat(frame.rows, frame.cols * 2, frame.type());
            frame.copyTo(displayFrame(cv::Rect(0, 0, frame.cols, frame.rows)));
            thermalFrame.copyTo(displayFrame(cv::Rect(frame.cols, 0,
                                                       frame.cols, frame.rows)));

            // Add labels
            cv::putText(displayFrame, "Original", cv::Point(10, 30),
                        cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(255, 255, 255), 2);
            cv::putText(displayFrame, "Thermal", cv::Point(frame.cols + 10, 30),
                        cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(255, 255, 255), 2);
        } else {
            displayFrame = thermalFrame;
        }

        // Update FPS
        fpsCounter.tick();

        // Add FPS overlay
        std::stringstream fpsText;
        fpsText << "FPS: " << std::fixed << std::setprecision(1) << fpsCounter.getFPS();
        cv::putText(displayFrame, fpsText.str(), cv::Point(10, displayFrame.rows - 10),
                    cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(0, 255, 0), 2);

        // Display
        cv::imshow("Thermal Overlay Demo", displayFrame);

        // Write to output
        if (writer.isOpened()) {
            writer.write(displayFrame);
        }

        // Handle keyboard input
        int key = cv::waitKey(1);
        if (key == 'q' || key == 27) {  // 'q' or ESC
            break;
        } else if (key == 's') {
            config.showSideBySide = !config.showSideBySide;
        }
    }

    // Cleanup
    capture.release();
    if (writer.isOpened()) {
        writer.release();
    }
    cv::destroyAllWindows();

    LOG_INFO("Average FPS: ", fpsCounter.getFPS());
    LOG_INFO("Total frames: ", fpsCounter.getFrameCount());

    return 0;
}
