#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

#include <chrono>
#include <functional>
#include <memory>

// 创建一个 Listener_Node 类，继承自 rclcpp::Node
class Listener_Node : public rclcpp::Node
{
public:
    Listener_Node() : Node("listener_node")   // 构造函数 + 初始化列表
    {
        // 订阅 /test，队列长度 10，回调 callback
        subscription_ = this->create_subscription<std_msgs::msg::String>(
            "/test", 10,
            std::bind(&Listener_Node::callback, this, std::placeholders::_1));
        RCLCPP_INFO(this->get_logger(), "订阅者节点启动成功");
    }

private:
    rclcpp::Subscription<std_msgs::msg::String>::SharedPtr subscription_;

    void callback(const std_msgs::msg::String::SharedPtr msg)
    {
        RCLCPP_INFO(this->get_logger(), "接收到的消息为:%s", msg->data.c_str());
    }
};   

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<Listener_Node>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}