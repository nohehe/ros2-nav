#include <chrono>
#include <thread>
#include <cmath>
#include <limits>
#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"

using namespace std::chrono_literals;


sensor_msgs::msg::LaserScan::SharedPtr latest_scan;

void scan_callback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
{
  latest_scan = msg;
}

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("reverse_avoid");
  auto pub = node->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
  auto sub = node->create_subscription<sensor_msgs::msg::LaserScan>(
    "/scan", 10, scan_callback);

  
  RCLCPP_INFO(node->get_logger(), "原地旋转 180 度");
  geometry_msgs::msg::Twist turn;
  turn.angular.z = 0.5;
  auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(6.28);
  while (std::chrono::steady_clock::now() < end && rclcpp::ok()) {
    pub->publish(turn);
    rclcpp::spin_some(node);
    std::this_thread::sleep_for(50ms);
  }
  pub->publish(geometry_msgs::msg::Twist());  

  RCLCPP_INFO(node->get_logger(), "开始倒车避障");
  while (rclcpp::ok()) {
    rclcpp::spin_some(node); 

    if (!latest_scan) {
      std::this_thread::sleep_for(100ms);
      continue;
    }

    
    double rear_min = 999.0;
    for (size_t i = 0; i < latest_scan->ranges.size(); i++) {
      double angle = latest_scan->angle_min + i * latest_scan->angle_increment;
      if (std::abs(angle) > M_PI * 150.0 / 180.0) {  // 后方 ±30 度范围
        double r = latest_scan->ranges[i];
        if (std::isfinite(r) && r > 0.1 && r < rear_min) {
          rear_min = r;
        }
      }
    }

    geometry_msgs::msg::Twist cmd;
    if (rear_min < 1.0) {
      RCLCPP_INFO(node->get_logger(), "后方 %.2f m，转向避让", rear_min);
      cmd.linear.x = 0.0;
      cmd.angular.z = 0.8;
    } else {
      RCLCPP_INFO(node->get_logger(), "后方 %.2f m，继续倒车", rear_min);
      cmd.linear.x = -0.15;
      cmd.angular.z = 0.0;
    }
    pub->publish(cmd);

    std::this_thread::sleep_for(100ms);
  }

  rclcpp::shutdown();
  return 0;
}
