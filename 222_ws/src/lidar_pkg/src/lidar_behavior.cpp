#include <algorithm>
#include <cmath>
#include <limits>
#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "geometry_msgs/msg/twist.hpp"
class lidar_behavior : public rclcpp::Node
{
public:
    lidar_behavior() : Node("lidar_behavior")
    {
        scan_sub = this->create_subscription<sensor_msgs::msg::LaserScan>(
            "/scan", 10,
            std::bind(&lidar_behavior::lidarCallback, this, std::placeholders::_1));

        vel_pub = this->create_publisher<geometry_msgs::msg::Twist>(
            "/cmd_vel", 10);
    }

private:
    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr scan_sub;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr vel_pub;
    bool turning = false;

    void lidarCallback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
    {
        constexpr float front_half_angle = 0.523599f; // 30度，雷达角度单位为弧度
        constexpr float start_turn_distance = 1.5f;
        constexpr float resume_forward_distance = 1.7f;
        constexpr float no_return = std::numeric_limits<float>::infinity();
        bool has_front_reading = false;
        float nearest_distance = no_return;

        for (std::size_t i = 0; i < msg->ranges.size(); ++i)
        {
            const float angle = msg->angle_min + i * msg->angle_increment;
            if (std::abs(angle) > front_half_angle)
            {
                continue;
            }

            const float distance = msg->ranges[i];

            if (distance == no_return)
            {
                has_front_reading = true;
                continue;
            }
            if (!std::isfinite(distance) || distance < msg->range_min ||
                distance > msg->range_max)
            {
                continue;
            }

            has_front_reading = true;
            nearest_distance = std::min(nearest_distance, distance);
        }

        geometry_msgs::msg::Twist vel_msg;
        if (!has_front_reading)
        {
            vel_pub->publish(vel_msg);
            return;
        }

        if (nearest_distance < start_turn_distance)
        {
            turning = true;
        }
        else if (nearest_distance > resume_forward_distance)
        {
            turning = false;
        }

        if (turning)
        {
            vel_msg.angular.z = 0.3;
        }
        else
        {
            vel_msg.linear.x = 0.1;
        }
        vel_pub->publish(vel_msg);
    }
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<lidar_behavior>());
    rclcpp::shutdown();
    return 0;
}
