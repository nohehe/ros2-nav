#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"

int main(int argc, char ** argv){

rclcpp::init(argc, argv);
auto node = std::make_shared<rclcpp::Node>("motion_sequence");
auto pub = node->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

 geometry_msgs::msg::Twist vel_msg;
vel_msg.linear.x = 0.1;
vel_msg.linear.y = 0;
vel_msg.linear.z = 0;
vel_msg.angular.x = 0;
vel_msg.angular.y = 0;
vel_msg.angular.z = 0;

rclcpp::Rate r(30);
auto move_for = [&](double x, double y, double z, int count) {
    vel_msg.linear.x = x;
    vel_msg.linear.y = y;
    vel_msg.linear.z = 0.0;

    vel_msg.angular.x = 0.0;
    vel_msg.angular.y = 0.0;
    vel_msg.angular.z = z;

    for (int i = 0; i < count && rclcpp::ok(); ++i) {
      pub->publish(vel_msg);
      r.sleep();
    }
  };

  
  const int move_steps = 3 * 30;

  
  constexpr double pi = 3.14;
  const double turn_seconds = 2.0 * pi / 0.8;
  const int turn_steps = static_cast<int>(turn_seconds * 30.0);

  
  move_for(0.1, 0.0, 0.0, move_steps);   
  move_for(-0.2, 0.0, 0.0, move_steps);  

  
  move_for(0.0, 0.1, 0.0, move_steps);   
  move_for(0.0, -0.2, 0.0, move_steps);  

  
  move_for(0.0, 0.0, 0.8, turn_steps);   
  move_for(0.0, 0.0, -0.8, turn_steps);  

  
  move_for(0.0, 0.0, 0.0, 10);

  rclcpp::shutdown();
  return 0;
}








