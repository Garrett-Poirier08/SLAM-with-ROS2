cmake_minimum_required(VERSION 3.8)
project(my_slam_cpp)

# Default to C++17
if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -O3)
endif()

# 1. Find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(nav_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)

# 2. Declare C++ executables
add_executable(mapping_node
  src/mapping_node.cpp
  src/Grid2D.cpp
)

target_include_directories(mapping_node PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# 3. Link ROS 2 libraries
ament_target_dependencies(mapping_node
  rclcpp
  sensor_msgs
  nav_msgs
  geometry_msgs
  tf2
  tf2_ros
)

# Note: src/lidar_publisher_node.cpp requires the Slamtec SDK headers/sources.
# Prefer launching the existing sllidar_ros2 package (`ros2 launch sllidar_ros2 sllidar_s2_launch.py`),
# which already includes angle compensation for the RPLIDAR S2.

# 4. Install executables so `ros2 run my_slam_cpp mapping_node` finds them
install(TARGETS
  mapping_node
  DESTINATION lib/${PROJECT_NAME}
)

# 5. Install launch and config directories (optional, if present in your package)
install(DIRECTORY
  launch
  config
  DESTINATION share/${PROJECT_NAME}
  OPTIONAL
)

ament_package()
