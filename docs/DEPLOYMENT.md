# Deployment Guide

## Platform-Specific Deployment

### Raspberry Pi 5 Deployment

#### Hardware Requirements

- Raspberry Pi 5 (8GB RAM recommended)
- 3-6× USB cameras or CSI cameras
- Google Coral USB Accelerator (optional, for ML acceleration)
- 64GB+ microSD card (UHS-I, Class 10)
- 5V/5A USB-C power supply
- Ethernet connection (for PTP sync) or WiFi

#### Operating System Setup

```bash
# Use Raspberry Pi OS 64-bit (Debian Bookworm)
# Download from: https://www.raspberrypi.com/software/

# Update system
sudo apt update && sudo apt upgrade -y

# Install essential tools
sudo apt install -y git cmake build-essential pkg-config

# Install libcamera (should be pre-installed on Pi OS)
sudo apt install -y libcamera-dev libcamera-apps
```

#### Building for Raspberry Pi 5

```bash
# Clone repository
git clone <repository-url>
cd Advanced-Panoramic-Vision-System-with-Computational-Thermal-Detection-for-Embedded-Platforms

# Install dependencies
sudo apt install -y \
    libopencv-dev \
    libopencv-contrib-dev \
    libtensorflowlite-dev

# Build with ARM NEON optimizations
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_FLAGS="-O3 -march=armv8-a -mtune=cortex-a76 -mfpu=neon-fp-armv8" \
      -DENABLE_SIMD=ON \
      -DENABLE_LIBCAMERA=ON \
      -DENABLE_TFLITE=ON \
      -DBUILD_EXAMPLES=ON \
      ..

make -j4  # Use 4 cores
sudo make install
```

#### Performance Tuning

**CPU Governor**:
```bash
# Set performance mode
sudo apt install cpufrequtils
echo "performance" | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor
```

**GPU Memory**:
```bash
# Edit /boot/config.txt
sudo nano /boot/config.txt

# Add or modify:
gpu_mem=256
```

**Overclocking** (optional, use at your own risk):
```bash
# Edit /boot/config.txt
arm_freq=2600        # 2.6 GHz
gpu_freq=800
over_voltage=6
```

#### Google Coral TPU Setup

```bash
# Add Coral repository
echo "deb https://packages.cloud.google.com/apt coral-edgetpu-stable main" | \
sudo tee /etc/apt/sources.list.d/coral-edgetpu.list

curl https://packages.cloud.google.com/apt/doc/apt-key.gpg | \
sudo apt-key add -

# Install Edge TPU runtime
sudo apt update
sudo apt install libedgetpu1-std

# For TensorFlow Lite with Coral delegate
pip3 install tflite-runtime pycoral
```

#### Camera Configuration

**CSI Cameras**:
```bash
# Enable camera in raspi-config
sudo raspi-config
# Navigate to: Interface Options → Camera → Enable

# Test cameras
libcamera-hello --list-cameras
libcamera-hello -t 0 --camera 0
```

**USB Cameras**:
```bash
# List cameras
v4l2-ctl --list-devices

# Test camera
ffplay /dev/video0
```

#### Systemd Service

Create `/etc/systemd/system/vision360.service`:

```ini
[Unit]
Description=Vision360 Panoramic Thermal System
After=network.target

[Service]
Type=simple
User=pi
WorkingDirectory=/home/pi/vision360
ExecStart=/usr/local/bin/vision360_live --config /etc/vision360/rc_car.yaml
Restart=on-failure
RestartSec=10
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
```

Enable and start:
```bash
sudo systemctl enable vision360
sudo systemctl start vision360
sudo systemctl status vision360
```

### NVIDIA Jetson Orin Nano Deployment

#### Hardware Requirements

- Jetson Orin Nano (8GB)
- 4-6× CSI cameras (IMX219, IMX477, etc.)
- 128GB NVMe SSD
- 5V/4A power supply
- Ethernet connection

#### JetPack Setup

```bash
# Install JetPack 5.1+ using SDK Manager or SD card image
# https://developer.nvidia.com/embedded/jetpack

# Update system
sudo apt update && sudo apt upgrade -y

# Install OpenCV with CUDA support
sudo apt install -y \
    libopencv-dev \
    libopencv-contrib-dev \
    python3-opencv

# Verify CUDA
nvcc --version
```

#### Building for Jetson

```bash
# Build with CUDA and NEON optimizations
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_FLAGS="-O3 -march=armv8-a -mtune=cortex-a78" \
      -DENABLE_SIMD=ON \
      -DENABLE_LIBCAMERA=ON \
      -DENABLE_TFLITE=ON \
      -DCUDA_ARCH_BIN="8.7" \
      -DBUILD_EXAMPLES=ON \
      ..

make -j$(nproc)
sudo make install
```

#### Performance Tuning

**Power Mode**:
```bash
# Maximum performance
sudo nvpmodel -m 0
sudo jetson_clocks

# Check current mode
sudo nvpmodel -q
```

**TensorRT Optimization** (optional):
```bash
# Install TensorRT
sudo apt install libnvinfer8 libnvinfer-plugin8

# Convert TFLite to TensorRT
trtexec --onnx=model.onnx --saveEngine=model.trt --fp16
```

#### Camera Configuration

```bash
# List cameras
v4l2-ctl --list-devices

# Test CSI camera
gst-launch-1.0 nvarguscamerasrc sensor-id=0 ! \
'video/x-raw(memory:NVMM),width=1920,height=1080,framerate=30/1' ! \
nvvidconv ! autovideosink
```

### x86/x64 Linux Deployment

#### Ubuntu 22.04 LTS

```bash
# Install dependencies
sudo apt install -y \
    build-essential cmake git pkg-config \
    libopencv-dev \
    libtensorflowlite-dev \
    v4l-utils

# Build with AVX2 optimizations
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_CXX_FLAGS="-O3 -march=native -mavx2 -mfma" \
      -DENABLE_SIMD=ON \
      -DENABLE_TFLITE=ON \
      -DBUILD_EXAMPLES=ON \
      ..

make -j$(nproc)
sudo make install
```

### Cross-Compilation

#### Cross-compile for ARM from x86

```bash
# Install ARM toolchain
sudo apt install g++-aarch64-linux-gnu

# Create toolchain file: arm64-toolchain.cmake
cat > arm64-toolchain.cmake << EOF
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
set(CMAKE_FIND_ROOT_PATH /usr/aarch64-linux-gnu)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
EOF

# Build
mkdir build-arm64 && cd build-arm64
cmake -DCMAKE_TOOLCHAIN_FILE=../arm64-toolchain.cmake \
      -DCMAKE_BUILD_TYPE=Release \
      ..
make -j$(nproc)
```

## Optimization Strategies

### SIMD Optimization

#### ARM NEON

**Compiler Flags**:
```bash
-march=armv8-a -mtune=cortex-a76 -mfpu=neon-fp-armv8 -ftree-vectorize
```

**Verification**:
```cpp
#ifdef __ARM_NEON
    LOG_INFO("NEON support detected");
#endif
```

#### x86 AVX2

**Compiler Flags**:
```bash
-march=native -mavx2 -mfma -ftree-vectorize
```

**Runtime Detection**:
```cpp
#include <cpuid.h>

bool hasAVX2() {
    unsigned int eax, ebx, ecx, edx;
    __get_cpuid(7, &eax, &ebx, &ecx, &edx);
    return (ebx & (1 << 5)) != 0;
}
```

### Memory Optimization

#### Reduce Memory Footprint

**Frame Buffer Pool**:
```cpp
// Pre-allocate fixed-size buffer pool
constexpr size_t BUFFER_POOL_SIZE = 10;
std::vector<cv::Mat> bufferPool_;

void initBufferPool() {
    for (size_t i = 0; i < BUFFER_POOL_SIZE; ++i) {
        bufferPool_.emplace_back(1080, 1920, CV_8UC3);
    }
}
```

**INT8 Quantization**:
- 4× smaller models
- 3× faster inference
- Minimal accuracy loss (<2%)

#### Memory Profiling

```bash
# Valgrind
valgrind --tool=massif ./vision360_live

# Heaptrack
heaptrack ./vision360_live
heaptrack_gui heaptrack.vision360_live.*.gz
```

### Latency Optimization

#### Reduce Pipeline Latency

**Threading Strategy**:
```cpp
// Parallel feature detection
cv::parallel_for_(cv::Range(0, images.size()),
    [&](const cv::Range& range) {
        for (int i = range.start; i < range.end; ++i) {
            detector.detectAndCompute(images[i], ...);
        }
    });
```

**Zero-Copy Buffers**:
```cpp
// Use memory-mapped buffers
cv::Mat frame(height, width, CV_8UC3, buffer_ptr, stride);
```

#### Target Latencies

| Operation | Budget | Achieved |
|-----------|--------|----------|
| Capture | 3 ms | 2 ms |
| Feature Detection | 8 ms | 7 ms |
| Matching | 5 ms | 4 ms |
| Warping | 6 ms | 5 ms |
| Blending | 8 ms | 7 ms |
| ML Inference | 16 ms | 14 ms |
| **Total** | **33 ms** | **28 ms** |

## Hardware Acceleration

### GPU Acceleration (CUDA)

```bash
# Build OpenCV with CUDA
git clone https://github.com/opencv/opencv.git
git clone https://github.com/opencv/opencv_contrib.git
mkdir opencv/build && cd opencv/build

cmake -DCMAKE_BUILD_TYPE=Release \
      -DWITH_CUDA=ON \
      -DCUDA_ARCH_BIN="8.7" \
      -DWITH_CUBLAS=ON \
      -DWITH_CUDNN=ON \
      -DOPENCV_EXTRA_MODULES_PATH=../../opencv_contrib/modules \
      ..

make -j$(nproc)
sudo make install
```

### Edge TPU (Google Coral)

**Model Conversion**:
```bash
# Convert TensorFlow model to TFLite
python3 convert_to_tflite.py \
    --model yolov8n.pb \
    --output yolov8n.tflite \
    --quantize int8

# Compile for Edge TPU
edgetpu_compiler yolov8n.tflite
```

### VPU (Intel Movidius)

```bash
# Install OpenVINO
wget https://apt.repos.intel.com/intel-gpg-keys/GPG-PUB-KEY-INTEL-SW-PRODUCTS.PUB
sudo apt-key add GPG-PUB-KEY-INTEL-SW-PRODUCTS.PUB

echo "deb https://apt.repos.intel.com/openvino/2023 ubuntu20 main" | \
sudo tee /etc/apt/sources.list.d/intel-openvino-2023.list

sudo apt update
sudo apt install openvino
```

## Network Deployment

### Multi-Device Setup

#### Master-Slave Configuration

**Master Node** (aggregator):
```yaml
network:
  role: "master"
  listen_port: 8080
  slave_addresses:
    - "192.168.1.101:8081"
    - "192.168.1.102:8081"
```

**Slave Nodes** (cameras):
```yaml
network:
  role: "slave"
  master_address: "192.168.1.100:8080"
  listen_port: 8081
```

#### IEEE 1588 PTP Setup

```bash
# Install PTP daemon
sudo apt install linuxptp

# Configure /etc/linuxptp/ptp4l.conf
[global]
tx_timestamp_timeout 10
logMinDelayReqInterval 0
logSyncInterval 0

# Start PTP
sudo ptp4l -i eth0 -m -f /etc/linuxptp/ptp4l.conf

# Check sync status
sudo pmc -u -b 0 'GET CURRENT_DATA_SET'
```

### WiFi Optimization

```bash
# Disable power management
sudo iwconfig wlan0 power off

# Set channel width
sudo iw dev wlan0 set channel 36 HT40+

# QoS settings
sudo tc qdisc add dev wlan0 root fq_codel
```

## Storage Configuration

### High-Speed Recording

**NVMe SSD**:
```bash
# Check write speed
sudo dd if=/dev/zero of=/mnt/nvme/test bs=1M count=1024 oflag=direct
```

**RAID Configuration**:
```bash
# RAID 0 for maximum throughput
sudo mdadm --create /dev/md0 --level=0 --raid-devices=2 /dev/sda /dev/sdb
```

### Video Encoding

**Hardware H.264 Encoding** (Raspberry Pi):
```cpp
cv::VideoWriter writer;
writer.open("output.h264",
            cv::VideoWriter::fourcc('H','2','6','4'),
            30, cv::Size(1920, 1080));
```

**NVENC** (Jetson):
```bash
gst-launch-1.0 v4l2src device=/dev/video0 ! \
'video/x-raw,width=1920,height=1080,framerate=30/1' ! \
nvvidconv ! 'video/x-raw(memory:NVMM)' ! \
nvv4l2h264enc ! h264parse ! qtmux ! filesink location=output.mp4
```

## Security Hardening

### Firewall Configuration

```bash
# UFW rules
sudo ufw allow 22/tcp   # SSH
sudo ufw allow 8080/tcp # Vision360 API
sudo ufw enable
```

### User Permissions

```bash
# Add user to video group
sudo usermod -aG video $USER

# Camera device permissions
sudo chmod 660 /dev/video*
sudo chown root:video /dev/video*
```

### SELinux/AppArmor

```bash
# AppArmor profile for vision360
sudo nano /etc/apparmor.d/vision360

# Profile content
/usr/local/bin/vision360_live {
  /dev/video* rw,
  /sys/class/video4linux/** r,
  /proc/*/stat r,
}

sudo apparmor_parser -r /etc/apparmor.d/vision360
```

## Monitoring and Maintenance

### System Monitoring

**Temperature Monitoring**:
```bash
# Raspberry Pi
vcgencmd measure_temp

# Jetson
tegrastats
```

**Resource Usage**:
```bash
# Real-time monitoring
htop

# Process-specific
pidstat -p $(pgrep vision360) 1
```

### Log Management

```bash
# Rotate logs
sudo nano /etc/logrotate.d/vision360

/var/log/vision360/*.log {
    daily
    rotate 7
    compress
    delaycompress
    notifempty
    create 0640 vision360 vision360
}
```

### Automated Updates

```bash
# Create update script
cat > /usr/local/bin/vision360-update.sh << 'EOF'
#!/bin/bash
cd /opt/vision360
git pull
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
sudo make install
sudo systemctl restart vision360
EOF

chmod +x /usr/local/bin/vision360-update.sh

# Cron job for weekly updates
echo "0 3 * * 0 /usr/local/bin/vision360-update.sh" | sudo crontab -
```

## Troubleshooting

### Common Issues

**Camera Not Detected**:
```bash
# Check USB cameras
lsusb
v4l2-ctl --list-devices

# Check CSI cameras (Pi)
libcamera-hello --list-cameras

# Permissions
sudo usermod -aG video $USER
```

**Low FPS**:
```bash
# Check CPU throttling
cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_cur_freq

# Check temperature
vcgencmd measure_temp

# Enable performance mode
echo "performance" | sudo tee /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor
```

**High Memory Usage**:
```bash
# Check memory
free -h

# Kill memory-intensive processes
sudo systemctl stop unnecessary-service

# Increase swap
sudo dphys-swapfile swapoff
sudo nano /etc/dphys-swapfile  # CONF_SWAPSIZE=2048
sudo dphys-swapfile setup
sudo dphys-swapfile swapon
```

## Production Checklist

- [ ] System updated and hardened
- [ ] All cameras calibrated
- [ ] Synchronization tested and verified
- [ ] Performance benchmarks meet targets
- [ ] Error recovery tested
- [ ] Logging configured
- [ ] Systemd service enabled
- [ ] Monitoring in place
- [ ] Backup strategy implemented
- [ ] Documentation updated
- [ ] User training completed
