//***********************************************************************************************************************
// Copyright (C) 2026 Renesas Electronics Corporation and/or its licensors.
// SPDX-License-Identifier: AGPL-3.0-only
//***********************************************************************************************************************
#include "rzv_soft_objects_detection/yolov8_obb_soft_obj_det_node.hpp"

#include <unistd.h>

#include <rclcpp/executors/multi_threaded_executor.hpp>
#include <thread>
#include <vector>

#include "renesas_model_utils_ros2/model_utils.hpp"
#include "rzv_model/utils.hpp"
#include "rzv_yolov8/yolov8_utils.hpp"

namespace rzv_soft_objects_detection
{

Yolov8OBBObjectDetection::Yolov8OBBObjectDetection(const rclcpp::NodeOptions & options)
: Node("Yolov8OBBObjectDetection", options)
{
  RCLCPP_INFO(this->get_logger(), "Node object detection started!");

  // Declare parameters with default values
  this->declare_parameter("model_path", "");
  this->declare_parameter("model_type", "yolov8m_obb_soft_objects");
  this->declare_parameter("class_names", std::vector<std::string>{});
  this->declare_parameter("confidence_threshold", 0.7f);
  this->declare_parameter("iou_threshold", 0.45f);
  this->declare_parameter("processing_queue_size", 5);
  this->declare_parameter("cpu_dfl_multi_thread", true);
  this->declare_parameter(
    "dfl_sigmoid_mode", static_cast<int>(rzv_model::DFLSigmoidMode::AfterThreshold));
  this->declare_parameter("processing_threads", 1);  // Default to 1 for sequential processing
  this->declare_parameter("image_qos_reliability", "reliable");

  RCLCPP_INFO(this->get_logger(), " Get parameters");
  // Get parameters
  std::string model_path_param = this->get_parameter("model_path").as_string();
  model_type_ = this->get_parameter("model_type").as_string();
  auto class_names_param = this->get_parameter("class_names").as_string_array();
  confidence_threshold_ = this->get_parameter("confidence_threshold").as_double();
  iou_threshold_ = this->get_parameter("iou_threshold").as_double();
  int queue_size = this->get_parameter("processing_queue_size").as_int();
  cpu_dfl_multi_thread_ = this->get_parameter("cpu_dfl_multi_thread").as_bool();
  const auto image_qos_reliability = this->get_parameter("image_qos_reliability").as_string();

  // Load model config from YAML config
  // Fallback logic: User → YAML → default value
  auto object_model = renesas_model_utils::load_v2h_model_config(
    "rzv_soft_objects_detection", model_type_, model_path_param,
    class_names_param);  // Object model
  model_path_ = object_model.model_path;
  class_names_ = object_model.class_names;

  // The DFL sigmoid mode parameter should be an integer corresponding to the enum values
  int dfl_sigmoid_mode_int = this->get_parameter("dfl_sigmoid_mode").as_int();
  if (
    dfl_sigmoid_mode_int < static_cast<int>(rzv_model::DFLSigmoidMode::InDfl) ||
    dfl_sigmoid_mode_int > static_cast<int>(rzv_model::DFLSigmoidMode::AfterThreshold)) {
    RCLCPP_WARN(
      this->get_logger(), "Invalid dfl_sigmoid_mode value %d, defaulting to AfterThreshold",
      dfl_sigmoid_mode_int);
    dfl_sigmoid_mode_ = rzv_model::DFLSigmoidMode::AfterThreshold;
  } else {
    dfl_sigmoid_mode_ = static_cast<rzv_model::DFLSigmoidMode>(dfl_sigmoid_mode_int);
  }

  // Create a mutually exclusive callback group - ensures one callback runs at a time
  callback_group_ = this->create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);

  // Configure QoS with queue depth and frame dropping policy
  auto qos_reliable_stream = rclcpp::QoS(queue_size);
  qos_reliable_stream.keep_last(queue_size);  // Only keep latest frames
  qos_reliable_stream.reliable();             // Or use best_effort() for more aggressive dropping
  qos_reliable_stream.durability_volatile();  // Don't persist old messages

  auto image_qos = rclcpp::QoS(queue_size);
  image_qos.keep_last(queue_size);
  if (image_qos_reliability == "best_effort") {
    image_qos.best_effort();
  } else if (image_qos_reliability == "reliable") {
    image_qos.reliable();
  } else {
    RCLCPP_WARN(
      this->get_logger(), "Unsupported image_qos_reliability '%s'; using reliable.",
      image_qos_reliability.c_str());
    image_qos.reliable();
  }
  image_qos.durability_volatile();

  auto qos_sensor_data = rclcpp::QoS(rclcpp::KeepLast(1));
  qos_sensor_data.best_effort();          // Only keep latest message
  qos_sensor_data.durability_volatile();  // Or use best_effort() for more aggressive dropping

  // Set subscription options with callback group
  rclcpp::SubscriptionOptions sub_options;
  sub_options.callback_group = callback_group_;

  // Create subscription
  image_subscription_ = this->create_subscription<sensor_msgs::msg::Image>(
    "/image_raw", image_qos,
    std::bind(&Yolov8OBBObjectDetection::process_image, this, std::placeholders::_1), sub_options);

  // Create publisher
  bbox_publisher_ =
    this->create_publisher<geometry_msgs::msg::PoseArray>("bounding_box", qos_reliable_stream);
  object_detection_publisher_ =
    this->create_publisher<std_msgs::msg::String>("soft_objects_detect", qos_sensor_data);
  diagnostic_timing_publisher_ = this->create_publisher<diagnostic_msgs::msg::DiagnosticStatus>(
    "inference_timing", qos_sensor_data);

  // Register callback for runtime updates
  param_callback_handle_ = this->add_on_set_parameters_callback(
    std::bind(&Yolov8OBBObjectDetection::on_param_change, this, std::placeholders::_1));

  // Log configuration
  RCLCPP_INFO(this->get_logger(), "ObjectDetection initialized");
  RCLCPP_INFO(this->get_logger(), "Model path: %s", model_path_.c_str());
  RCLCPP_INFO(this->get_logger(), "Model type: %s", model_type_.c_str());
  RCLCPP_INFO(this->get_logger(), "Image processing queue size: %d", queue_size);
  RCLCPP_INFO(this->get_logger(), "Confidence threshold: %.2f", confidence_threshold_);
  RCLCPP_INFO(this->get_logger(), "IoU threshold: %.2f", iou_threshold_);
  RCLCPP_INFO(this->get_logger(), "Number of classes: %zu", class_names_.size());
  RCLCPP_INFO(
    this->get_logger(), "CPU DFL multi-threading: %s",
    cpu_dfl_multi_thread_ ? "enabled" : "disabled");
  RCLCPP_INFO(this->get_logger(), "DFL Sigmoid Mode: %d", static_cast<int>(dfl_sigmoid_mode_));
  RCLCPP_INFO(
    this->get_logger(), "Subscribing to image topic: %s", image_subscription_->get_topic_name());
  RCLCPP_INFO(
    this->get_logger(), "Image subscription QoS reliability: %s", image_qos_reliability.c_str());
  RCLCPP_INFO(
    this->get_logger(), "Publishing bounding boxes to: %s", bbox_publisher_->get_topic_name());

  // Create the model based on type and load it
  obj_detect_model_ = std::make_unique<rzv_model::YOLOv8OBBModel>();
  RCLCPP_INFO(this->get_logger(), "Using YOLOV8 OBB Soft Objects model");

  // Set model parameters
  if (!class_names_.empty()) {
    obj_detect_model_->set_image_size(640);  // The current soft objects model uses 640x640 input
    obj_detect_model_->set_class_names(class_names_);
  }
  obj_detect_model_->set_confidence_threshold(confidence_threshold_);
  obj_detect_model_->set_nms_threshold(iou_threshold_);
  obj_detect_model_->set_cpu_dfl_multi_thread(cpu_dfl_multi_thread_);
  obj_detect_model_->set_dfl_sigmoid_mode(dfl_sigmoid_mode_);

  // Load the model
  if (!obj_detect_model_->load(model_path_)) {
    RCLCPP_ERROR(
      this->get_logger(), "Failed to load Using YOLOV8 OBB Soft Objects model model from %s",
      model_path_.c_str());
  } else {
    RCLCPP_INFO(this->get_logger(), "YOLOv8 OBB Soft Objects Model loaded successfully");
  }
}

Yolov8OBBObjectDetection::~Yolov8OBBObjectDetection()
{
  RCLCPP_INFO(this->get_logger(), "Cleaning up resources...");
  image_subscription_.reset();
  bbox_publisher_.reset();
  obj_detect_model_.reset();
  object_detection_publisher_.reset();
  diagnostic_timing_publisher_.reset();
  param_callback_handle_.reset();
}

rcl_interfaces::msg::SetParametersResult Yolov8OBBObjectDetection::on_param_change(
  const std::vector<rclcpp::Parameter> & params)
{
  for (const auto & param : params) {
    if (param.get_name() == "cpu_dfl_multi_thread") {
      cpu_dfl_multi_thread_ = param.as_bool();
      obj_detect_model_->set_cpu_dfl_multi_thread(cpu_dfl_multi_thread_);
    } else if (param.get_name() == "dfl_sigmoid_mode") {
      // Make sure the value is valid
      int mode_int = param.as_int();
      if (
        mode_int < static_cast<int>(rzv_model::DFLSigmoidMode::InDfl) ||
        mode_int > static_cast<int>(rzv_model::DFLSigmoidMode::AfterThreshold)) {
        // Inform the valid values
        RCLCPP_WARN(
          this->get_logger(), "Invalid dfl_sigmoid_mode value %d, must be between %d and %d",
          mode_int, static_cast<int>(rzv_model::DFLSigmoidMode::InDfl),
          static_cast<int>(rzv_model::DFLSigmoidMode::AfterThreshold));
        continue;
      }
      dfl_sigmoid_mode_ = static_cast<rzv_model::DFLSigmoidMode>(param.as_int());
      obj_detect_model_->set_dfl_sigmoid_mode(dfl_sigmoid_mode_);
    }
  }

  rcl_interfaces::msg::SetParametersResult result;
  result.successful = true;
  return result;
}

void Yolov8OBBObjectDetection::process_image(const sensor_msgs::msg::Image::SharedPtr msg)
{
  // Quick check - don't process if model not loaded
  if (!obj_detect_model_ || !obj_detect_model_->is_loaded()) {
    RCLCPP_WARN_THROTTLE(
      this->get_logger(), *this->get_clock(), 5000, "Model not loaded, skipping processing");
    return;
  }

  // Log that we received an image (throttled)
  RCLCPP_INFO_THROTTLE(
    this->get_logger(), *this->get_clock(), 1000, "Received image: %dx%d, encoding: %s", msg->width,
    msg->height, msg->encoding.c_str());

  RCLCPP_DEBUG(this->get_logger(), "Processing image in executor thread");

  // Convert the image to YUV422 (YUY2) format which is what our model expects
  cv::Mat image;

  try {
    if (msg->encoding == "bgr8") {
      // Convert BGR to YUV422 (yuv422_yuy2)
      cv::Mat bgr_image(
        msg->height, msg->width, CV_8UC3, const_cast<unsigned char *>(msg->data.data()));
      image = rzv_model::Utils::bgr_to_yuv422(bgr_image, rzv_model::YUV422Format::YUYV);
    } else if (msg->encoding == "rgb8") {
      // Convert RGB to BGR first, then BGR to YUV422 (yuv422_yuy2)
      cv::Mat rgb_image(
        msg->height, msg->width, CV_8UC3, const_cast<unsigned char *>(msg->data.data()));
      cv::Mat bgr_image;
      cv::cvtColor(rgb_image, bgr_image, cv::COLOR_RGB2BGR);
      image = rzv_model::Utils::bgr_to_yuv422(bgr_image, rzv_model::YUV422Format::YUYV);
    } else if (msg->encoding == "rgba8") {
      // Convert RGBA to YUV422 (yuv422_yuy2)
      cv::Mat rgba_image(
        msg->height, msg->width, CV_8UC4, const_cast<unsigned char *>(msg->data.data()));
      image = rzv_model::Utils::rgba_to_yuv422(rgba_image, rzv_model::YUV422Format::YUYV);
    } else if (msg->encoding == "yuv422" || msg->encoding == "yuv422_yuy2") {
      // Already in YUV422_YUY2 format, just create a view (zero-copy)
      image =
        cv::Mat(msg->height, msg->width, CV_8UC2, const_cast<unsigned char *>(msg->data.data()));
    } else {
      RCLCPP_ERROR(this->get_logger(), "Unsupported image encoding: %s", msg->encoding.c_str());
      return;
    }

    // Run object detection model
    bool has_valid_detections = false;
    auto object_detection_name = std::make_unique<std_msgs::msg::String>();
    auto object_image_input = rzv_model::ModelInput{image, cv::Rect(0, 0, image.cols, image.rows)};
    auto result = obj_detect_model_->run<rzv_model::YOLOv8OBBDetectionResult>(object_image_input);

    if (result) {
      // Collect all valid object detections as bounding boxes (encoded into a PoseArray)
      auto bbox_array = std::make_unique<geometry_msgs::msg::PoseArray>();
      bbox_array->header.stamp = msg->header.stamp;
      bbox_array->header.frame_id = "camera_frame";

      for (const auto & detection : result->detections) {
        if (detection.is_valid) {
          // Log detection info

          RCLCPP_INFO_THROTTLE(
            this->get_logger(), *this->get_clock(), 1000,
            "Detected %s at: %2f, %2f, %2f, %2f, with angle %2f, with score %0.2f",
            detection.class_name.c_str(), detection.obbox.center.x, detection.obbox.center.y,
            detection.obbox.size.width, detection.obbox.size.height, detection.obbox.angle,
            detection.confidence);

          has_valid_detections = true;
          object_detection_name->data = detection.class_name.c_str();

          // Add this object's bounding box with class label and confidence
          renesas_model_utils::UtilsROS::encode_oriented_bounding_box_to_poses(
            *bbox_array, detection.obbox, detection.class_name, detection.class_id,
            detection.confidence);
        }
      }

      if (!has_valid_detections) {
        RCLCPP_DEBUG(this->get_logger(), "No valid detections; publishing empty bounding box");
      }

      bbox_publisher_->publish(std::move(bbox_array));

      if (has_valid_detections) {
        object_detection_publisher_->publish(std::move(object_detection_name));
      }

      // Publish diagnostic timing information
      auto diagnostic_msg = renesas_model_utils::UtilsROS::encode_inference_timing_diagnostic(
        "YOLOv8 OBB Timming", result->preprocess_ms, result->inference_ms, result->postprocess_ms);

      diagnostic_timing_publisher_->publish(std::move(diagnostic_msg));
    }
  } catch (const std::exception & e) {
    RCLCPP_ERROR(this->get_logger(), "Error processing image: %s", e.what());
  }

  RCLCPP_DEBUG(this->get_logger(), "Finished processing image");
}

}  // namespace rzv_soft_objects_detection

#include <rclcpp_components/register_node_macro.hpp>
RCLCPP_COMPONENTS_REGISTER_NODE(rzv_soft_objects_detection::Yolov8OBBObjectDetection)

#ifndef RZV_COMPOSABLE_BUILD
int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);

  // Create node first to access parameters
  auto node = std::make_shared<rzv_soft_objects_detection::Yolov8OBBObjectDetection>();

  // Get processing threads from parameter
  int thread_count = node->get_parameter("processing_threads").as_int();

  // Create multi-threaded executor with configured threads
  // Using 1 thread ensures sequential processing similar to original code
  rclcpp::executors::MultiThreadedExecutor executor(rclcpp::ExecutorOptions(), thread_count);

  executor.add_node(node);
  executor.spin();

  rclcpp::shutdown();
  return 0;
}
#endif  // RZV_COMPOSABLE_BUILD
