# ***********************************************************************************************************************
#  Copyright (C) 2026 Renesas Electronics Corporation and/or its licensors.
#  SPDX-License-Identifier: GPL-3.0-only
# ***********************************************************************************************************************

import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node
from launch.actions import IncludeLaunchDescription, DeclareLaunchArgument, SetEnvironmentVariable
from launch.launch_description_sources import FrontendLaunchDescriptionSource, PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration

def generate_launch_description():
    # Set TVM_NUM_THREADS environment variable to optimize performance
    set_tvm_threads = SetEnvironmentVariable('TVM_NUM_THREADS', '3')

    model_type_arg = DeclareLaunchArgument(
        'model_type',
        default_value='yolov8m_obb_soft_objects',
        description='Name of the soft objects detection model folder'
    )
    
    # Create camera node using v4l2_camera
    # Puplishes images via default /image_raw topic
    camera_node = Node(
        package='v4l2_camera',
        executable='v4l2_camera_node',
        name='v4l2_camera',
        parameters=[{
            'video_device': '/dev/video0',
            'output_encoding': 'yuv422_yuy2',
            'image_size': [640, 480] # make sure to set the correct image size
        }]
    )

    # Create soft objects detection node
    yolov8_soft_objects_detection_node = Node(
        package='rzv_soft_objects_detection',
        executable='yolov8_soft_objects_detection',
        name='yolov8_soft_objects_detection',
        parameters=[{
            'model_type': LaunchConfiguration('model_type'),
            'processing_queue_size': 1,
            'confidence_threshold': 0.7,
            'iou_threshold': 0.45,
        }],
        remappings=[
            # subscribe to image raw topic
            ('/image_raw', '/image_raw'),
            # publish bounding box topic
            ('/bounding_box', '/yolov8_soft_objects_detection/bounding_box'),
            # publish inference timing topic
            ('/inference_timing', '/yolov8_soft_objects_detection/inference_timing'),
        ],
        output='screen',
        arguments=['--ros-args', '--log-level', 'INFO']
    )

    # Add foxglove keypoint publisher node for bounding box visualization
    pkg_dir = get_package_share_directory('foxglove_keypoint_publisher')
    pose_config_path = os.path.join(pkg_dir, 'config/poses/bounding_box.yaml')
    foxglove_bbox_publisher_node = Node(
        package='foxglove_keypoint_publisher',
        executable='foxglove_keypoint_publisher_node',
        name='foxglove_bbox_publisher_node',
        parameters=[{
            'config_file': pose_config_path,
        }],
        remappings=[
            # subscribe to bounding box topic
            ('/keypoint_poses', '/yolov8_soft_objects_detection/bounding_box'),
            # publish visualization topic
            ('/keypoint_visualization', '/bbox_visualization')
        ],
        output='screen'
    )

    # Add inference timing overlay node — displays pre/inference/post times as a Foxglove text overlay
    inference_timing_overlay_node = Node(
        package='foxglove_keypoint_publisher',
        executable='inference_timing_overlay_node',
        name='inference_timing_overlay_node',
        remappings=[
            # subscribe to inference timing topic
            ('/inference_timing',
             '/yolov8_soft_objects_detection/inference_timing'),
            # publish overlay annotations
            ('/inference_timing_visualization', '/inference_timing_visualization'),
        ],
        output='screen'
    )

    # Foxglove bridge for visualization in Foxglove Studio
    foxglove_bridge_launch = IncludeLaunchDescription(
        FrontendLaunchDescriptionSource(
            os.path.join(get_package_share_directory('foxglove_bridge'), 'launch', 'foxglove_bridge_launch.xml')
        )
    )

    # Create and return launch description
    return LaunchDescription([
        set_tvm_threads,
        model_type_arg,
        camera_node,
        yolov8_soft_objects_detection_node,
        foxglove_bbox_publisher_node,
        inference_timing_overlay_node,
        foxglove_bridge_launch
    ])
