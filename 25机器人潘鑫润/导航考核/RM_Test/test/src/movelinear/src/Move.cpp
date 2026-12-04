#include "rclcpp/rclcpp.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include "nav_msgs/msg/odometry.hpp"

#include <functional>
#include <cmath>
#include <vector>
#include <chrono>
using namespace std::chrono_literals;

class Move:public rclcpp::Node
{
public:
    Move():Node("move_node")
    {
        publisher_=this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel",10);
        timer_=this->create_wall_timer(50ms,std::bind(&Move::time_callback,this));
        odom_sub_=this->create_subscription<nav_msgs::msg::Odometry>("/odom",10,std::bind(&Move::odom_callback,this,std::placeholders::_1));
    }

private:
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Subscription<nav_msgs::msg::Odometry>::SharedPtr odom_sub_;

    bool is_stopping_{false};//是否正在停车缓冲
    rclcpp::Time stop_begin_time_;//停车开始时间
    double stop_elapsed_{0.0};//停车已持续时间（秒）
    bool finish_{false};//是否完成所有动作
    bool odom_ready_{false};//里程计是否准备好
    bool started_{false};//当前动作是否已开始
    int current_action_index_{0};//当前动作索引
    double start_x_{0.0},start_y_{0.0},start_yaw_{0.0};//起始位置和朝向
    double current_x_{0.0},current_y_{0.0},current_yaw_{0.0};//当前位姿
    double last_yaw_{0.0};//上一次的朝向
    double sum_angle_{0.0};//累计角度增量

    enum class State{FORWARD,BACKWARD,MOVE_LEFT,MOVE_RIGHT,ROTATE_CCW,ROTATE_CW};//6种状态
    struct Action{State state;double target;};
    std::vector<Action> actions_={
        {State::FORWARD,1.0},
        {State::BACKWARD,1.0},
        {State::MOVE_LEFT,1.0},
        {State::MOVE_RIGHT,1.0},
        {State::ROTATE_CCW,2.0*M_PI},
        {State::ROTATE_CW,2.0*M_PI}
    };

    void move(double linear_x,double linear_y,double angular_z)//发布命令速度旋转
    {
        geometry_msgs::msg::Twist msg;
        msg.linear.x=linear_x;
        msg.linear.y=linear_y;
        msg.angular.z=angular_z;
        publisher_->publish(msg);
    }

    bool dist_done(double target)//判断是否达到目标距离
    {
        double dx=current_x_-start_x_;
        double dy=current_y_-start_y_;
        double dist=std::sqrt(dx*dx+dy*dy);
        return dist>=target;
    }
    
    bool angle_done(double target)//判断是否达到目标角度
    {
        return std::fabs(sum_angle_)>=target;
    }

    double normalize_angle(double a)//归一化角度到[-pi,pi]
    {
        while(a>M_PI) a-=2*M_PI;
        while(a<-M_PI) a+=2*M_PI;
        return a;
    }

    void time_callback()
    {
        if(!odom_ready_) return;//如果里程计未准备好，直接返回
        if(finish_){ move(0.0,0.0,0.0); return; }//如果所有动作完成，停止移动
        if(current_action_index_>= (int)actions_.size()){ finish_=true;move(0.0,0.0,0.0);return; }//如果动作索引超出范围，标记完成

        //停车缓冲逻辑
        if(is_stopping_)
        {
            stop_elapsed_=(this->now()-stop_begin_time_).seconds();
            if(stop_elapsed_>=0.5)//停车缓冲时间为0.5秒
            {
                is_stopping_=false;
                current_action_index_++;
                started_=false;
            }
            else
            {
                move(0.0,0.0,0.0);
                return;
            }
        }

        //当前动作第一周期：记录起点、清累计角
        if(!started_)
        {
            start_x_=current_x_;
            start_y_=current_y_;
            start_yaw_=current_yaw_;
            last_yaw_=current_yaw_;
            sum_angle_=0.0;
            started_=true;
        }

        //每周期累计角度增量（处理±π跳变）
        sum_angle_+=normalize_angle(current_yaw_-last_yaw_);
        last_yaw_=current_yaw_;//更新上一次的朝向

        bool done=false;

        Action current_action = actions_[current_action_index_];
        switch(current_action.state)
        {
            case State::FORWARD:
                move(0.2,0.0,0.0);
                done=dist_done(current_action.target);
                break;
            case State::BACKWARD:
                move(-0.2,0.0,0.0);
                done=dist_done(current_action.target);
                break;
            case State::MOVE_LEFT:
                move(0.0,0.2,0.0);
                done=dist_done(current_action.target);
                break;
            case State::MOVE_RIGHT:
                move(0.0,-0.2,0.0);
                done=dist_done(current_action.target);
                break;
            case State::ROTATE_CCW:
                move(0.0,0.0,1.57);
                done=angle_done(current_action.target);
                break;
            case State::ROTATE_CW:
                move(0.0,0.0,-1.57);
                done=angle_done(current_action.target);
                break;
        }

        if (done)//如果当前动作完成
        {
            move(0.0, 0.0, 0.0);       // 完成瞬间立即停车，不等下一周期
            is_stopping_ = true;        // 设置停车缓冲标记
            stop_begin_time_ = this->now();// 记录停车开始时间
            stop_elapsed_ = 0.0;        // 重置停车已持续时间
        }
    }

    void odom_callback(const nav_msgs::msg::Odometry::SharedPtr msg)
    {
        current_x_=msg->pose.pose.position.x;
        current_y_=msg->pose.pose.position.y;
        double qx=msg->pose.pose.orientation.x;
        double qy=msg->pose.pose.orientation.y;
        double qz=msg->pose.pose.orientation.z;
        double qw=msg->pose.pose.orientation.w;
        current_yaw_=std::atan2(2.0*(qw*qz+qx*qy),1.0-2.0*(qy*qy+qz*qz));
        odom_ready_=true;
    }
};


int main(int argc,char*argv[])
{
    rclcpp::init(argc,argv);
    auto node=std::make_shared<Move>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}