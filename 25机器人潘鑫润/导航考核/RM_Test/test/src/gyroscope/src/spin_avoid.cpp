#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"

#include <chrono>
#include <limits>
#include <cmath>

using namespace std::chrono_literals;

class GyroSpinAvoidNode : public rclcpp::Node
{
public:
    GyroSpinAvoidNode() : Node("gyro_spin_avoid_node")
    {
        // 参数，方便launch调参
        this->declare_parameter<double>("linear_speed", 0.20);
        this->declare_parameter<double>("spin_angular", 1.0);
        this->declare_parameter<double>("safe_distance", 0.70);

        linear_speed_ = this->get_parameter("linear_speed").as_double();
        spin_angular_ = this->get_parameter("spin_angular").as_double();
        safe_dist_    = this->get_parameter("safe_distance").as_double();

        vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

        scan_sub_ = this->create_subscription<sensor_msgs::msg::LaserScan>(
            "/scan",
            rclcpp::QoS(rclcpp::SystemDefaultsQoS()),
            std::bind(&GyroSpinAvoidNode::scan_callback, this, std::placeholders::_1)
        );

        timer_ = this->create_wall_timer(
            100ms, std::bind(&GyroSpinAvoidNode::timer_callback, this));

        RCLCPP_INFO(this->get_logger(), "【压轴题】小陀螺避障节点启动");
    }

private:
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr vel_pub_;
    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr scan_sub_;
    rclcpp::TimerBase::SharedPtr timer_;

    double linear_speed_{0.2};
    double spin_angular_{1.0};
    double safe_dist_{0.7};
    double front_min_dist_{std::numeric_limits<double>::infinity()};

    void scan_callback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
    {
        // 只看前方 ±45°扇区检测障碍物，不用全部激光，减少噪声
        front_min_dist_ = std::numeric_limits<double>::infinity();
        if(!msg) return;

        size_t total = msg->ranges.size();
        double angle_min = msg->angle_min;
        double angle_inc = msg->angle_increment;

        for(size_t i = 0; i < total; i++)
        {
            float r = msg->ranges[i];
            if(!std::isfinite(r)) continue;
            if(r < msg->range_min || r > msg->range_max) continue;

            double ang = angle_min + static_cast<double>(i)*angle_inc;
            // 筛选前方 -45° ~ +45°
            if( ang > -M_PI/4.0 && ang < M_PI/4.0 )
            {
                if(static_cast<double>(r) < front_min_dist_)
                {
                    front_min_dist_ = static_cast<double>(r);
                }
            }
        }
    }

    void timer_callback()
    {
        geometry_msgs::msg::Twist cmd;

        if( front_min_dist_ > safe_dist_ )
        {
            // ========== 小陀螺模式：前进 + 同时自转 ==========
            cmd.linear.x  = linear_speed_;
            cmd.angular.z = spin_angular_;
            RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 800,
                "小陀螺运行｜前向最小距离:%.2fm, vx:%.2f, wz:%.2f",
                front_min_dist_, cmd.linear.x, cmd.angular.z);
        }
        else
        {
            // ========== 检测障碍物：停止前进，原地旋转避障 ==========
            cmd.linear.x  = 0.0;
            cmd.angular.z = 1.2;
            RCLCPP_WARN_THROTTLE(get_logger(), *get_clock(), 800,
                "检测障碍物！原地旋转避障，距离：%.2f m", front_min_dist_);
        }
        vel_pub_->publish(cmd);
    }
};

int main(int argc, char ** argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<GyroSpinAvoidNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}
