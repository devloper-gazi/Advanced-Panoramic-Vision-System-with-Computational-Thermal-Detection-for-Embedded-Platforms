# ML Models Directory

This directory contains machine learning models for object detection and thermal estimation.

## Required Models

### Object Detection

#### YOLOv8-Nano (TensorFlow Lite INT8)

**Download**:
```bash
# Download pre-quantized YOLOv8n model
wget https://github.com/ultralytics/assets/releases/download/v0.0.0/yolov8n_int8.tflite

# Or convert from PyTorch
pip install ultralytics
yolo export model=yolov8n.pt format=tflite int8=True
```

**Specifications**:
- Input size: 640×640
- Quantization: INT8
- Size: ~6 MB (quantized) vs ~24 MB (FP32)
- Inference time: 14-16ms on Raspberry Pi 5
- mAP: 31% on COCO val2017

**File**: `yolov8n_int8.tflite`

#### YOLOv8-Nano (NCNN)

**Download**:
```bash
# Convert from ONNX to NCNN
pip install onnx-simplifier
python3 -m onnxsim yolov8n.onnx yolov8n_sim.onnx

# Use NCNN tools
./onnx2ncnn yolov8n_sim.onnx yolov8n_ncnn.param yolov8n_ncnn.bin
./ncnnoptimize yolov8n_ncnn.param yolov8n_ncnn.bin yolov8n_opt.param yolov8n_opt.bin
```

**Files**:
- `yolov8n_ncnn.param` - Model architecture
- `yolov8n_ncnn.bin` - Model weights

#### Edge TPU (Google Coral)

**Compile for Edge TPU**:
```bash
# Install Edge TPU compiler
curl https://packages.cloud.google.com/apt/doc/apt-key.gpg | sudo apt-key add -
echo "deb https://packages.cloud.google.com/apt coral-edgetpu-stable main" | \
sudo tee /etc/apt/sources.list.d/coral-edgetpu.list
sudo apt update
sudo apt install edgetpu-compiler

# Compile model
edgetpu_compiler yolov8n_int8.tflite
```

**Output**: `yolov8n_int8_edgetpu.tflite`

### Class Labels

**Download COCO labels**:
```bash
wget https://raw.githubusercontent.com/amikelive/coco-labels/master/coco-labels-2014_2017.txt \
     -O coco_labels.txt
```

**Format** (one class per line):
```
person
bicycle
car
motorcycle
...
```

**File**: `coco_labels.txt`

## Optional Models

### Thermal Estimation

#### Cross-Spectral Transformation Network

**Download**:
```bash
# RGB to thermal transformation model
wget https://example.com/models/rgb2thermal_int8.tflite
```

**Specifications**:
- Input: 256×256 RGB
- Output: 256×256 single-channel (temperature map)
- Accuracy: ±3-5°C

**File**: `rgb2thermal_int8.tflite`

### Image Enhancement

#### Zero-DCE++ (Low-Light Enhancement)

**Download**:
```bash
wget https://example.com/models/zero_dce_plus.tflite
```

**File**: `zero_dce_plus.tflite`

#### AOD-Net (Dehazing)

**Download**:
```bash
wget https://example.com/models/aod_net.tflite
```

**File**: `aod_net.tflite`

## Model Directory Structure

```
models/
├── README.md                           # This file
├── yolov8n_int8.tflite                 # YOLOv8-Nano TFLite
├── yolov8n_int8_edgetpu.tflite         # Edge TPU version
├── yolov8n_ncnn.param                  # NCNN parameter file
├── yolov8n_ncnn.bin                    # NCNN weight file
├── coco_labels.txt                     # COCO class labels
├── rgb2thermal_int8.tflite             # Thermal estimation (optional)
├── zero_dce_plus.tflite                # Low-light enhancement (optional)
└── aod_net.tflite                      # Dehazing (optional)
```

## Model Conversion Guide

### PyTorch → TensorFlow Lite

```python
from ultralytics import YOLO

# Load PyTorch model
model = YOLO('yolov8n.pt')

# Export to TFLite with INT8 quantization
model.export(
    format='tflite',
    int8=True,
    imgsz=640,
    data='coco128.yaml'  # Representative dataset for quantization
)
```

### TensorFlow → TensorFlow Lite

```python
import tensorflow as tf

# Load saved model
converter = tf.lite.TFLiteConverter.from_saved_model('model_saved')

# INT8 quantization
def representative_dataset():
    for _ in range(100):
        yield [np.random.rand(1, 640, 640, 3).astype(np.float32)]

converter.optimizations = [tf.lite.Optimize.DEFAULT]
converter.representative_dataset = representative_dataset
converter.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
converter.inference_input_type = tf.uint8
converter.inference_output_type = tf.uint8

tflite_model = converter.convert()
with open('model_int8.tflite', 'wb') as f:
    f.write(tflite_model)
```

### ONNX → NCNN

```bash
# Simplify ONNX
python3 -m onnxsim input.onnx output.onnx

# Convert to NCNN
./onnx2ncnn output.onnx model.param model.bin

# Optimize for target platform
./ncnnoptimize model.param model.bin model_opt.param model_opt.bin 65536
```

## Performance Benchmarks

### Raspberry Pi 5 (4GB)

| Model | Backend | Quantization | Size | Inference Time | mAP |
|-------|---------|--------------|------|----------------|-----|
| YOLOv8n | TFLite | FP32 | 24 MB | 45 ms | 31.2% |
| YOLOv8n | TFLite | INT8 | 6 MB | 14 ms | 30.8% |
| YOLOv8n | TFLite+Coral | INT8 | 6 MB | 8 ms | 30.8% |
| YOLOv8n | NCNN | FP16 | 12 MB | 18 ms | 31.0% |

### NVIDIA Jetson Orin Nano

| Model | Backend | Quantization | Size | Inference Time | mAP |
|-------|---------|--------------|------|----------------|-----|
| YOLOv8n | TFLite | FP32 | 24 MB | 12 ms | 31.2% |
| YOLOv8n | TFLite | INT8 | 6 MB | 4 ms | 30.8% |
| YOLOv8n | TensorRT | FP16 | 12 MB | 3 ms | 31.1% |

## Training Custom Models

### Fine-tuning YOLOv8

```python
from ultralytics import YOLO

# Load pre-trained model
model = YOLO('yolov8n.pt')

# Train on custom dataset
results = model.train(
    data='custom_data.yaml',
    epochs=100,
    imgsz=640,
    batch=16,
    device=0  # GPU
)

# Export for deployment
model.export(format='tflite', int8=True)
```

### Custom Dataset Format (YOLO)

```yaml
# custom_data.yaml
train: /path/to/train/images
val: /path/to/val/images

nc: 3  # number of classes
names: ['class1', 'class2', 'class3']
```

## License Notes

- COCO dataset and labels: [CC BY 4.0](https://cocodataset.org/#termsofuse)
- YOLOv8: [AGPL-3.0](https://github.com/ultralytics/ultralytics/blob/main/LICENSE)
- Check individual model licenses before commercial use

## Troubleshooting

### Model Loading Errors

**TFLite**:
```
Error: Didn't find op for builtin opcode 'CUSTOM'
```
Solution: Ensure TFLite runtime supports all operators in model

**NCNN**:
```
Error: layer not registered
```
Solution: Rebuild NCNN with required layers enabled

### Edge TPU Compilation Errors

```
Edge TPU Compiler version X.X.X
Model not compilable for Edge TPU
```
Solution: Ensure all operations are supported by Edge TPU. Use `edgetpu_compiler --show_operations` to check.

## Contact

For model-specific issues, refer to the respective framework documentation:
- TensorFlow Lite: https://www.tensorflow.org/lite
- NCNN: https://github.com/Tencent/ncnn
- Edge TPU: https://coral.ai/docs/
