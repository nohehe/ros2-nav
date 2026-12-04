#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// 创建一个 Talker_Node 类，继承自 rclcpp::Node
class Talker_Node : public rclcpp::Node
{
public:
    Talker_Node() : Node("talker_node")   // 构造函数 + 初始化列表
    {
        publisher_ = this->create_publisher<std_msgs::msg::String>("/test", 10);  // 发布者，主题 /test，队列 10
        RCLCPP_INFO(this->get_logger(), "发布者节点启动成功");
        rclcpp::sleep_for(std::chrono::seconds(2));   // 延时 2 秒

        timer_ = this->create_wall_timer(
            std::chrono::milliseconds(500),
            std::bind(&Talker_Node::timer_callback, this));   // 500ms 定时器

        msg_list_ = {
            "哈基米",
            "南北绿豆",
            "啊系噶，嗨呀库",
            "叮咚鸡",
            "欧码子里，曼波"
        };
    }

private:
    rclcpp::Publisher<std_msgs::msg::String>::SharedPtr publisher_;  
    rclcpp::TimerBase::SharedPtr timer_;                              
    std::vector<std::string> msg_list_;                               
    size_t msg_index_ = 0;                                            // 当前消息索引

    void timer_callback()
    {
        auto msg = std::make_shared<std_msgs::msg::String>();
        msg->data = msg_list_[msg_index_];
        publisher_->publish(*msg);
        RCLCPP_INFO(this->get_logger(), "发布的消息为:%s", msg->data.c_str());
        msg_index_ = (msg_index_ + 1) % msg_list_.size();
    }
};   

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<Talker_Node>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}