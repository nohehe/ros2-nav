#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

using namespace std::chrono_literals;

class VelNode : public rclcpp::Node
{
public:

    VelNode() : Node("vel_node")
    {
        publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("cmd_vel",10);
        timer_ = this->create_wall_timer(
            100ms, std::bind(&VelNode::timer_callback, this));
    }

private:
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
    
    void timer_callback()
    {
        auto vel_msg = geometry_msgs::msg::Twist();
        vel_msg.linear.x = 0.5;
        vel_msg.linear.y = 0.0;
        vel_msg.linear.z = 0.0;

        vel_msg.angular.x = 0.0;
        vel_msg.angular.y = 0.0;
        vel_msg.angular.z = 0.0;

        publisher_->publish(vel_msg);
    }
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<VelNode>());
    rclcpp::shutdown();
    return 0;
}
