#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"


void callback(const std_msgs::msg::String::SharedPtr msg)
{
  RCLCPP_INFO(rclcpp::get_logger("test_subscriber"),
              "收到消息: '%s'", msg->data.c_str());
}

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);

  
  auto node = std::make_shared<rclcpp::Node>("test_subscriber");

  
  auto sub = node->create_subscription<std_msgs::msg::String>(
    "/test", 10, callback);

  
  rclcpp::spin(node);

  rclcpp::shutdown();
  return 0;
}