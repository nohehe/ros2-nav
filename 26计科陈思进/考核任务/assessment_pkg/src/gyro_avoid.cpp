#include <cmath>
#include <memory>
#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "sensor_msgs/msg/imu.hpp"
constexpr double PI = 3.14159265358979323846;
double norm(double a) { return std::remainder(a, 2.0 * PI); }
double near(const sensor_msgs::msg::LaserScan & s, double yaw, double center)
{
  double result = 1e9;
  for (std::size_t i = 0; i < s.ranges.size(); ++i) {
    double a = norm(s.angle_min + i * s.angle_increment + yaw - center);
    double r = s.ranges[i];
    if (std::abs(a) < 0.55 && std::isfinite(r) && r > 0) {
      if (r < result) result = r;
    }
  }
  return result;
}
int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<rclcpp::Node>("gyro_avoid");
  auto pub = node->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
  double yaw = 0.0;
  sensor_msgs::msg::LaserScan scan;
  auto imu = node->create_subscription<sensor_msgs::msg::Imu>(
    "/imu/data", rclcpp::SensorDataQoS(), [&](const sensor_msgs::msg::Imu::SharedPtr m) {
      auto q = m->orientation;
      yaw = std::atan2(2 * (q.w * q.z + q.x * q.y),
                       1 - 2 * (q.y * q.y + q.z * q.z));
    });
  auto laser = node->create_subscription<sensor_msgs::msg::LaserScan>(
    "/scan", rclcpp::SensorDataQoS(),
    [&](const sensor_msgs::msg::LaserScan::SharedPtr m) {scan = *m;});

  rclcpp::Rate rate(20);
  while (rclcpp::ok()) {
    rclcpp::spin_some(node);
    double front = near(scan, yaw, 0);
    double left = near(scan, yaw, PI / 2);
    double right = near(scan, yaw, -PI / 2);
    double wx = 0.15, wy = 0, side = left >= right ? 1 : -1;
    if (front < 1.15) {wx = 0.04; wy = side * 0.22;}
    if (front < 0.45) {wx = 0; wy = (left < 0.45 && right < 0.45) ? 0 : side * 0.22;}

    geometry_msgs::msg::Twist cmd;
    cmd.linear.x = std::cos(yaw) * wx + std::sin(yaw) * wy;
    cmd.linear.y = -std::sin(yaw) * wx + std::cos(yaw) * wy;
    cmd.angular.z = 0.9;
    pub->publish(cmd);
    rate.sleep();
  }
  pub->publish(geometry_msgs::msg::Twist());
  rclcpp::shutdown();
  return 0;
}