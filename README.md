# RZV Soft Objects Detection

A ROS2 package for performing soft objects detection on the Renesas RZ/V2H platform.

This package provides nodes for soft object detection using YOLOv8-OBB on both static images and camera input, with visualization support through Foxglove Studio.

## Overview

This package provides ROS2 nodes for:
- Soft objects detection using YOLOv8-OBB

## Features

- YOLOv8-OBB soft objects detection
- Configurable detection parameters
- Support for static image and RealSense camera input
- Integration with Foxglove Studio for visualization
- Multi-threaded processing support

## Nodes

### yolov8_soft_objects_detection

This node performs soft objects detection on incoming image streams and publishes bounding box information.

#### Parameters

| Parameter Name | Data Type | Default | Description |
|----------------|-----------|---------|-------------|
| `model_type` | string | `"yolov8m_obb_soft_objects"` | Name of the model folder to use |
| `processing_queue_size` | int | `1` | Size of the image processing queue |
| `confidence_threshold` | float | `0.7` | Threshold for detection confidence |
| `iou_threshold` | float | `0.45` | Threshold for IoU in NMS |

#### Subscriptions

| Topic | Type | Description |
|-------|------|-------------|
| `/image_raw` | `sensor_msgs/msg/Image` | Input image for object detection |

#### Publishers

| Topic | Type | Description |
|-------|------|-------------|
| `/bounding_box` | `geometry_msgs/msg/PoseArray` | Detection results as oriented bounding boxes |
| `/inference_timing` | `diagnostic_msgs/msg/DiagnosticStatus` | Inference time in milliseconds |

## Launch Files

### Camera-based Detection

```bash
ros2 launch rzv_soft_objects_detection camera_soft_objects_detection_yolov8_obb.launch.py
```

Launch with a specific model:

```bash
ros2 launch rzv_soft_objects_detection camera_soft_objects_detection_yolov8_obb.launch.py model_type:=yolov8m_obb_soft_objects
```

### Static Image Detection

```bash
ros2 launch rzv_soft_objects_detection static_soft_objects_detection_yolov8_obb.launch.py
```

## Launch File Parameters

### camera_soft_objects_detection_yolov8_obb.launch.py

| Node | Parameter | Default | Description |
|------|-----------|---------|-------------|
| yolov8_soft_objects_detection | model_type | `yolov8m_obb_soft_objects` | Detection model folder name |
| yolov8_soft_objects_detection | processing_queue_size | `1` | Queue size for processing |
| yolov8_soft_objects_detection | confidence_threshold | `0.7` | Confidence threshold |
| yolov8_soft_objects_detection | iou_threshold | `0.45` | IoU threshold for NMS |

### static_soft_objects_detection_yolov8_obb.launch.py

| Node | Parameter | Default | Description |
|------|-----------|---------|-------------|
| image_publisher | filename | `config/test_image/test.jpg` | Test image path |
| image_publisher | publish_rate | `1.0` | Image publishing rate in Hz |
| yolov8_soft_objects_detection | model_type | `yolov8m_obb_soft_objects` | Detection model folder name |
| yolov8_soft_objects_detection | processing_queue_size | `1` | Queue size for processing |
| yolov8_soft_objects_detection | confidence_threshold | `0.7` | Confidence threshold |
| yolov8_soft_objects_detection | iou_threshold | `0.45` | IoU threshold for NMS |

## Usage Examples

### Running with Custom Parameters

```bash
ros2 run rzv_soft_objects_detection yolov8_soft_objects_detection --ros-args \
  -p model_type:=yolov8m_obb_soft_objects \
  -p confidence_threshold:=0.6 \
  -p iou_threshold:=0.4
```

### Topic Remapping

```bash
# Remap input image topic
ros2 run rzv_soft_objects_detection yolov8_soft_objects_detection --ros-args \
  --remap /image_raw:=/camera/image_raw

# Remap output bounding box topic
ros2 run rzv_soft_objects_detection yolov8_soft_objects_detection --ros-args \
  --remap /bounding_box:=/detections
```

### Launch File Customization

```bash
# Launch with custom model
ros2 launch rzv_soft_objects_detection camera_soft_objects_detection_yolov8_obb.launch.py \
  model_type:=yolov8m_obb_soft_objects

# Launch static image detection
ros2 launch rzv_soft_objects_detection static_soft_objects_detection_yolov8_obb.launch.py
```

## Visualization with Foxglove

The package can be used together with `foxglove_keypoint_publisher` for bounding box visualization.

```bash
ros2 run foxglove_keypoint_publisher foxglove_keypoint_publisher_node --ros-args \
  -p config_file:=$(ros2 pkg prefix foxglove_keypoint_publisher)/share/foxglove_keypoint_publisher/config/poses/bounding_box.yaml \
  --remap /keypoint_poses:=/yolov8_soft_objects_detection/bounding_box
```

## Dependencies

- ROS2
- OpenCV
- `rzv_model_utils_ros2`
- `rzv_model`
- `rzv_yolov8`
- `image_publisher` (for static image input)
- `realsense2_camera` (for camera input)
- `foxglove_keypoint_publisher`
- `foxglove_bridge`