#include <cmath>
#include <memory>
#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/imu.hpp"

constexpr double PI = 3.14159265358979323846;
double current_yaw = 0.0;
bool imu_ready = false;

double norm(double a) { return std::remainder(a, 2.0 * PI); }
double clamp(double v, double lo, double hi) {
  return v < lo ? lo : (v > hi ? hi : v);
}

void imu_callback(const sensor_msgs::msg::Imu::SharedPtr msg)
{
  auto q = msg->orientation;
  current_yaw = std::atan2(2 * (q.w * q.z + q.x * q.y),
                           1 - 2 * (q.y * q.y + q.z * q.z));
  imu_ready = true;
}

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("heading_lock");
  auto pub = node->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
  auto imu = node->create_subscription<sensor_msgs::msg::Imu>(
    "/imu/data", rclcpp::SensorDataQoS(), imu_callback);

  const double target = 90.0 * PI / 180.0;
  const double kp = 1.5, ki = 0.15, kd = 0.05;
  double integral = 0.0, previous_error = 0.0;
  rclcpp::Rate rate(20);

  while (rclcpp::ok()) {
    rclcpp::spin_some(node);

    if (!imu_ready) {
      pub->publish(geometry_msgs::msg::Twist());
      rate.sleep();
      continue;
    }

    double error = norm(target - current_yaw);

    integral = clamp(integral + error * 0.05, -0.5, 0.5);
    double derivative = norm(error - previous_error) / 0.05;

    double angular_z = clamp(
      kp * error + ki * integral + kd * derivative,
      -0.8, 0.8);

    geometry_msgs::msg::Twist cmd;
    cmd.angular.z = angular_z;
    pub->publish(cmd);
    previous_error = error;

    RCLCPP_INFO_THROTTLE(
      node->get_logger(), *node->get_clock(), 500,
      "当前: %.2f 目标: %.2f 误差: %.2f 输出: %.2f",
      current_yaw, target, error, angular_z);

    rate.sleep();
  }

  pub->publish(geometry_msgs::msg::Twist());
  rclcpp::shutdown();
  return 0;
}