#!/bin/bash
# Setup script for Vision360 dependencies
# Supports Ubuntu/Debian, Raspberry Pi OS, and NVIDIA Jetson

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

echo "==================================="
echo "Vision360 Dependency Setup"
echo "==================================="
echo ""

# Detect platform
detect_platform() {
    if [ -f /proc/device-tree/model ]; then
        MODEL=$(cat /proc/device-tree/model)
        if [[ $MODEL == *"Raspberry Pi"* ]]; then
            echo "raspberry_pi"
            return
        fi
    fi

    if [ -f /etc/nv_tegra_release ]; then
        echo "jetson"
        return
    fi

    if [[ $(uname -m) == "x86_64" ]]; then
        echo "x86_64"
        return
    elif [[ $(uname -m) == "aarch64" ]]; then
        echo "arm64"
        return
    fi

    echo "unknown"
}

PLATFORM=$(detect_platform)
echo "Detected platform: $PLATFORM"
echo ""

# Update system
echo "Updating system packages..."
sudo apt update
sudo apt upgrade -y

# Essential build tools
echo "Installing essential build tools..."
sudo apt install -y \
    build-essential \
    cmake \
    git \
    pkg-config \
    wget \
    curl

# OpenCV dependencies
echo "Installing OpenCV dependencies..."
sudo apt install -y \
    libopencv-dev \
    libopencv-contrib-dev \
    python3-opencv

# Check OpenCV version
if pkg-config --exists opencv4; then
    OPENCV_VERSION=$(pkg-config --modversion opencv4)
    echo "OpenCV version: $OPENCV_VERSION"
    if [[ $(echo "$OPENCV_VERSION 4.5" | awk '{print ($1 >= $2)}') -eq 1 ]]; then
        echo "✓ OpenCV version >= 4.5 (OK)"
    else
        echo "⚠ OpenCV version < 4.5 (may have issues)"
    fi
else
    echo "⚠ OpenCV not found or version < 4.0"
fi

# Platform-specific installations
case $PLATFORM in
    raspberry_pi)
        echo ""
        echo "Installing Raspberry Pi specific packages..."

        # libcamera
        sudo apt install -y \
            libcamera-dev \
            libcamera-apps \
            libcamera-tools

        # Raspberry Pi libraries
        sudo apt install -y \
            libraspberrypi-dev \
            libraspberrypi0

        # Optional: Google Coral TPU
        read -p "Install Google Coral USB Accelerator support? (y/n) " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Yy]$ ]]; then
            echo "Adding Coral repository..."
            echo "deb https://packages.cloud.google.com/apt coral-edgetpu-stable main" | \
            sudo tee /etc/apt/sources.list.d/coral-edgetpu.list
            curl https://packages.cloud.google.com/apt/doc/apt-key.gpg | sudo apt-key add -
            sudo apt update
            sudo apt install -y libedgetpu1-std
            echo "✓ Coral TPU support installed"
        fi
        ;;

    jetson)
        echo ""
        echo "Installing Jetson specific packages..."

        # Jetson should have OpenCV with CUDA from JetPack
        echo "Verifying CUDA installation..."
        if command -v nvcc &> /dev/null; then
            CUDA_VERSION=$(nvcc --version | grep "release" | awk '{print $5}' | cut -d',' -f1)
            echo "✓ CUDA version: $CUDA_VERSION"
        else
            echo "⚠ CUDA not found. Install JetPack first."
        fi

        # TensorRT (should be from JetPack)
        if ldconfig -p | grep -q libnvinfer; then
            echo "✓ TensorRT installed"
        else
            echo "⚠ TensorRT not found. Install from JetPack."
        fi
        ;;

    x86_64)
        echo ""
        echo "Installing x86_64 optimizations..."
        # Nothing specific needed for x86_64
        ;;
esac

# Optional: TensorFlow Lite
echo ""
read -p "Install TensorFlow Lite? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    if [ "$PLATFORM" = "raspberry_pi" ] || [ "$PLATFORM" = "arm64" ]; then
        echo "Installing TensorFlow Lite for ARM..."
        pip3 install --upgrade pip
        pip3 install tflite-runtime
    else
        echo "Installing TensorFlow Lite..."
        pip3 install --upgrade pip
        pip3 install tensorflow
    fi
    echo "✓ TensorFlow Lite installed"
fi

# Optional: NCNN
echo ""
read -p "Build and install NCNN? (recommended for ARM platforms) (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    echo "Building NCNN from source..."
    NCNN_DIR="/tmp/ncnn"
    rm -rf "$NCNN_DIR"
    git clone https://github.com/Tencent/ncnn.git "$NCNN_DIR"
    cd "$NCNN_DIR"
    git submodule update --init

    mkdir -p build && cd build
    cmake -DCMAKE_BUILD_TYPE=Release \
          -DNCNN_VULKAN=OFF \
          -DNCNN_BUILD_EXAMPLES=OFF \
          ..
    make -j$(nproc)
    sudo make install
    sudo ldconfig

    echo "✓ NCNN installed"
    cd "$PROJECT_ROOT"
fi

# V4L2 utilities
echo ""
echo "Installing camera utilities..."
sudo apt install -y \
    v4l-utils \
    guvcview

# Optional: PTP for synchronization
echo ""
read -p "Install PTP daemon for camera synchronization? (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    sudo apt install -y linuxptp
    echo "✓ PTP daemon installed"
fi

# Python dependencies (for tools and utilities)
echo ""
echo "Installing Python dependencies..."
pip3 install --upgrade \
    numpy \
    opencv-python \
    pyyaml \
    matplotlib

# Create necessary directories
echo ""
echo "Creating project directories..."
mkdir -p "$PROJECT_ROOT/build"
mkdir -p "$PROJECT_ROOT/models"
mkdir -p "$PROJECT_ROOT/calibrations"
mkdir -p "$PROJECT_ROOT/logs"

# Download sample models (optional)
echo ""
read -p "Download sample YOLOv8n model? (~6 MB) (y/n) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    echo "Downloading YOLOv8n INT8 model..."
    cd "$PROJECT_ROOT/models"
    # Note: Replace with actual model URL when available
    echo "Please manually download yolov8n_int8.tflite to models/ directory"
    echo "See models/README.md for instructions"
fi

# Create sample configuration
echo ""
echo "Creating sample configuration..."
if [ ! -f "$PROJECT_ROOT/config.yaml" ]; then
    case $PLATFORM in
        raspberry_pi)
            cp "$PROJECT_ROOT/configs/rc_car.yaml" "$PROJECT_ROOT/config.yaml"
            ;;
        jetson)
            cp "$PROJECT_ROOT/configs/mobile_robot.yaml" "$PROJECT_ROOT/config.yaml"
            ;;
        *)
            cp "$PROJECT_ROOT/configs/stationary.yaml" "$PROJECT_ROOT/config.yaml"
            ;;
    esac
    echo "✓ Created config.yaml (edit as needed)"
fi

echo ""
echo "==================================="
echo "Dependency Installation Complete!"
echo "==================================="
echo ""
echo "Next steps:"
echo "1. Edit config.yaml for your setup"
echo "2. Build the project:"
echo "   cd $PROJECT_ROOT"
echo "   mkdir -p build && cd build"
echo "   cmake -DCMAKE_BUILD_TYPE=Release .."
echo "   make -j\$(nproc)"
echo "3. Run calibration tool to calibrate cameras"
echo "4. Run example applications"
echo ""
echo "See README.md for detailed instructions"
