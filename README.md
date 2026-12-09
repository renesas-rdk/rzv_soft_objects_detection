# RZV Soft Objects Detection

A ROS2 package for performing soft objects detection on the Renesas RZ/V2H platform.

This package provides a node for soft object detection using YOLOX, with visualization support through Foxglove Studio.

## Overview

This package provides a ROS2 node for:
- Soft objects detection using YOLOX (classes: `carrot`, `coke`, `egg`, `pp_cup`, `sponge`)

## Features

- YOLOX soft objects detection with DRP-AI acceleration
- Configurable detection parameters
- Support for static image and USB camera input
- Integration with Foxglove Studio for visualization
- Multi-threaded processing support

## Models

| Model folder | Input | Notes |
|--------------|-------|-------|
| `yolox_soft_objects` | 640 x 640, BGR, 0-255 | Compiled with RUHMI MPU DRP-AI3. `input_order: bgr` in `models_config.yaml` |

`yolox_soft_objects` was trained with BGR images, so it is compiled with a
BGR output of the DRP-AI pre-processing (`config.format_out = FORMAT.BGR`) and
BGR calibration images.

## Nodes

### yolox_soft_objects_detection

This node performs YOLOX-based soft objects detection on incoming image streams and publishes axis-aligned bounding box information.

#### Parameters

| Parameter Name | Data Type | Default | Description |
|----------------|-----------|---------|-------------|
| `model_type` | string | `"yolox_soft_objects"` | Name of the model folder to use |
| `processing_queue_size` | int | `5` | Size of the image processing queue |
| `processing_threads` | int | `1` | Number of executor threads |
| `confidence_threshold` | float | `0.5` | Threshold for detection confidence |
| `iou_threshold` | float | `0.45` | Threshold for IoU in NMS |

#### Subscriptions

| Topic | Type | Description |
|-------|------|-------------|
| `/image_raw` | `sensor_msgs/msg/Image` | Input image for object detection |

#### Publishers

| Topic | Type | Description |
|-------|------|-------------|
| `/bounding_box` | `geometry_msgs/msg/PoseArray` | Detection results encoded as bounding boxes |
| `/inference_timing` | `diagnostic_msgs/msg/DiagnosticStatus` | Inference time in milliseconds |

## Launch Files

### Camera-based Detection

```bash
ros2 launch rzv_soft_objects_detection camera_soft_objects_detection_yolox.launch.py
```

### Static Image Detection

```bash
ros2 launch rzv_soft_objects_detection static_soft_objects_detection_yolox.launch.py
```

## Launch File Parameters

### camera_soft_objects_detection_yolox.launch.py

| Node | Parameter | Default | Description |
|------|-----------|---------|-------------|
| v4l2_camera | video_device | `/dev/video0` | Camera device path |
| v4l2_camera | output_encoding | `yuv422_yuy2` | Image encoding format |
| v4l2_camera | image_size | `[640, 480]` | Camera resolution |
| yolox_soft_objects_detection | model_type | `yolox_soft_objects` | Detection model folder name (launch argument `model_type`) |
| yolox_soft_objects_detection | processing_queue_size | `1` | Queue size for processing |
| yolox_soft_objects_detection | confidence_threshold | `0.7` | Confidence threshold |
| yolox_soft_objects_detection | iou_threshold | `0.45` | IoU threshold for NMS |

### static_soft_objects_detection_yolox.launch.py

| Node | Parameter | Default | Description |
|------|-----------|---------|-------------|
| image_publisher | filename | `config/test_image/test.png` | Test image path |
| image_publisher | publish_rate | `1.0` | Image publishing rate in Hz |
| yolox_soft_objects_detection | model_type | `yolox_soft_objects` | Detection model folder name (launch argument `model_type`) |
| yolox_soft_objects_detection | processing_queue_size | `1` | Queue size for processing |
| yolox_soft_objects_detection | confidence_threshold | `0.7` | Confidence threshold |
| yolox_soft_objects_detection | iou_threshold | `0.45` | IoU threshold for NMS |

## Usage Examples

### Running with Custom Parameters

```bash
ros2 run rzv_soft_objects_detection yolox_soft_objects_detection --ros-args \
  -p model_type:=yolox_soft_objects \
  -p confidence_threshold:=0.5 \
  -p iou_threshold:=0.45
```

### Topic Remapping

```bash
# Remap input image topic
ros2 run rzv_soft_objects_detection yolox_soft_objects_detection --ros-args \
  --remap /image_raw:=/camera/image_raw

# Remap output bounding box topic
ros2 run rzv_soft_objects_detection yolox_soft_objects_detection --ros-args \
  --remap /bounding_box:=/detections
```

## Visualization with Foxglove

The package can be used together with `foxglove_keypoint_publisher` for bounding box visualization.

```bash
ros2 run foxglove_keypoint_publisher foxglove_keypoint_publisher_node --ros-args \
  -p config_file:=$(ros2 pkg prefix foxglove_keypoint_publisher)/share/foxglove_keypoint_publisher/config/poses/bounding_box.yaml \
  --remap /keypoint_poses:=/yolox_soft_objects_detection/bounding_box
```

## Dependencies

- ROS2
- OpenCV
- `renesas_model_utils_ros2`
- `rzv_model`
- `rzv_yolox`
- `image_publisher` (for static image input)
- `v4l2_camera` (for camera input)
- `foxglove_keypoint_publisher`
- `foxglove_bridge`
