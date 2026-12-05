#include <iostream>
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"


int main(int argc, char ** argv){
   
    rclcpp::init(argc, argv);
   
    auto node = std::make_shared<rclcpp::Node>("minimal_publisher");
   
    auto pub = node->create_publisher<std_msgs::msg::String>("/test", 10);
   
    RCLCPP_INFO(node->get_logger(), "发布者启动成功");
   
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    std::vector<std::string> texts = {
        "哈基米",
        "南北绿豆",
        "啊系噶，嗨呀库",
        "叮咚鸡",
        "欧码子里，曼波"
      };

      
      int i = 0;
    
      while (rclcpp::ok()) {
    std_msgs::msg::String msg;
    msg.data = texts[i % texts.size()];  

    pub->publish(msg);
    RCLCPP_INFO(node->get_logger(), "发布消息: '%s'", msg.data.c_str());

    i++;
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
  }

    rclcpp::shutdown();
    return 0;




}