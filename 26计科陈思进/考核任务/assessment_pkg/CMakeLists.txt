cmake_minimum_required(VERSION 3.8)
project(assessment_pkg)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)

add_executable(test_pub src/test_pub.cpp)
ament_target_dependencies(test_pub rclcpp std_msgs)

add_executable(test_sub src/test_sub.cpp)
ament_target_dependencies(test_sub rclcpp std_msgs)

add_executable(motion_sequence src/motion_sequence.cpp)
ament_target_dependencies(motion_sequence rclcpp geometry_msgs)

add_executable(reverse_avoid src/reverse_avoid.cpp)
ament_target_dependencies(reverse_avoid rclcpp geometry_msgs sensor_msgs)

add_executable(heading_lock src/heading_lock.cpp)
ament_target_dependencies(heading_lock rclcpp geometry_msgs sensor_msgs)

add_executable(gyro_avoid src/gyro_avoid.cpp)
ament_target_dependencies(gyro_avoid rclcpp geometry_msgs sensor_msgs)

install(TARGETS
  test_pub test_sub motion_sequence reverse_avoid heading_lock gyro_avoid
  DESTINATION lib/${PROJECT_NAME})

install(DIRECTORY launch DESTINATION share/${PROJECT_NAME})

ament_package()