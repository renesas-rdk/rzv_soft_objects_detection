cmake_minimum_required(VERSION 3.8)
project(rzv_soft_objects_detection)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Find dependencies
find_package(ament_cmake REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(diagnostic_msgs REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(rzv_model REQUIRED)
find_package(rzv_yolox REQUIRED)
find_package(rzv_yolov8 REQUIRED)
find_package(renesas_model_utils_ros2 REQUIRED)
find_package(rclcpp_components REQUIRED)

# Shared include directories
set(SHARED_INCLUDE_DIRS
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# Create target for soft objects detection with YOLOX
set(TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX yolox_soft_objects_detection)
add_executable(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX}
  src/yolox_soft_obj_det_node.cpp
)

target_include_directories(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX} PUBLIC
  ${SHARED_INCLUDE_DIRS}
)

ament_target_dependencies(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX}
  ament_index_cpp
  rclcpp
  rclcpp_components
  sensor_msgs
  std_msgs
  diagnostic_msgs
  geometry_msgs
  std_srvs
  rzv_yolox
  rzv_model
  renesas_model_utils_ros2
)

install(
  TARGETS ${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX}
  EXPORT ${PROJECT_NAME}_targets
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

# Component library (shared library for composable nodes)
set(TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX_COMPONENT yolox_soft_objects_detection_component)
add_library(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX_COMPONENT} SHARED
  src/yolox_soft_obj_det_node.cpp
)
target_compile_definitions(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX_COMPONENT} PRIVATE RZV_COMPOSABLE_BUILD)
target_include_directories(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX_COMPONENT} PUBLIC
  ${SHARED_INCLUDE_DIRS}
)
ament_target_dependencies(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX_COMPONENT}
  ament_index_cpp
  rclcpp
  rclcpp_components
  sensor_msgs
  std_msgs
  diagnostic_msgs
  geometry_msgs
  std_srvs
  rzv_yolox
  rzv_model
  renesas_model_utils_ros2
)
rclcpp_components_register_nodes(${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX_COMPONENT}
  "rzv_soft_objects_detection::YoloXObjectDetection"
)

install(
  TARGETS ${TARGET_OBJ_DET_SOFT_OBJECTS_YOLOX_COMPONENT}
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

# Create target for soft objects detection
set(TARGET_OBJ_DET_SOFT_OBJECTS yolov8_soft_objects_detection)
add_executable(${TARGET_OBJ_DET_SOFT_OBJECTS}
  src/yolov8_obb_soft_obj_det_node.cpp
)

# Include directories
target_include_directories(${TARGET_OBJ_DET_SOFT_OBJECTS} PUBLIC
  ${SHARED_INCLUDE_DIRS}
)

ament_target_dependencies(${TARGET_OBJ_DET_SOFT_OBJECTS}
  ament_index_cpp
  rclcpp
  rclcpp_components
  sensor_msgs
  std_msgs
  diagnostic_msgs
  geometry_msgs
  std_srvs
  rzv_yolov8
  rzv_model
  renesas_model_utils_ros2
)

install(
  TARGETS ${TARGET_OBJ_DET_SOFT_OBJECTS}
  EXPORT ${PROJECT_NAME}_targets
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

# Component library (shared library for composable nodes)
set(TARGET_OBJ_DET_SOFT_OBJECTS_COMPONENT yolov8_soft_objects_detection_component)
add_library(${TARGET_OBJ_DET_SOFT_OBJECTS_COMPONENT} SHARED
  src/yolov8_obb_soft_obj_det_node.cpp
)
target_compile_definitions(${TARGET_OBJ_DET_SOFT_OBJECTS_COMPONENT} PRIVATE RZV_COMPOSABLE_BUILD)
target_include_directories(${TARGET_OBJ_DET_SOFT_OBJECTS_COMPONENT} PUBLIC
  ${SHARED_INCLUDE_DIRS}
)
ament_target_dependencies(${TARGET_OBJ_DET_SOFT_OBJECTS_COMPONENT}
  ament_index_cpp
  rclcpp
  rclcpp_components
  sensor_msgs
  std_msgs
  diagnostic_msgs
  geometry_msgs
  std_srvs
  rzv_yolov8
  rzv_model
  renesas_model_utils_ros2
)
rclcpp_components_register_nodes(${TARGET_OBJ_DET_SOFT_OBJECTS_COMPONENT}
  "rzv_soft_objects_detection::Yolov8OBBObjectDetection"
)

install(
  TARGETS ${TARGET_OBJ_DET_SOFT_OBJECTS_COMPONENT}
  LIBRARY DESTINATION lib
  ARCHIVE DESTINATION lib
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(
  DIRECTORY include/
  DESTINATION include/
)

install(
  DIRECTORY config
  DESTINATION share/${PROJECT_NAME}
)

install(
  DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

ament_export_include_directories(include)
ament_export_targets(${PROJECT_NAME}_targets)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  set(ament_cmake_copyright_FOUND TRUE)
  set(ament_cmake_cpplint_FOUND TRUE)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()