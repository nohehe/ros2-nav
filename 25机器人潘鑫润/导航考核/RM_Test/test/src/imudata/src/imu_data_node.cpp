#include <rclcpp/rclcpp.hpp>
#include <sensor_msgs/msg/imu.hpp>
#include <geometry_msgs/msg/twist.hpp>
#include <tf2/LinearMath/Quaternion.h>
#include <tf2/LinearMath/Matrix3x3.h>
#include <cmath>
#include <algorithm>
#include <chrono>

using namespace std::chrono_literals;

class ImuLock : public rclcpp::Node
{
public:
    ImuLock() : Node("imu_lock_node")  
    {
        // ---------- 参数 ----------
        this->declare_parameter<double>("target_yaw_deg", 90.0);//目标航向（度）
        this->declare_parameter<double>("kp", 1.0);
        this->declare_parameter<double>("max_angular", 1.0);
        this->declare_parameter<double>("tolerance_deg", 2.0);

        target_yaw_deg_ = this->get_parameter("target_yaw_deg").as_double();
        kp_             = this->get_parameter("kp").as_double();
        max_w_          = this->get_parameter("max_angular").as_double();
        tol_deg_        = this->get_parameter("tolerance_deg").as_double();

        // ---------- 发布 / 订阅 / 定时器 ----------
        vel_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);

        imu_sub_ = this->create_subscription<sensor_msgs::msg::Imu>(
            "/imu/data", 10,
            std::bind(&ImuLock::imu_callback, this, std::placeholders::_1));

        timer_ = this->create_wall_timer(
            50ms, std::bind(&ImuLock::control_callback, this));

        RCLCPP_INFO(this->get_logger(),
            "IMU 航向锁定已启动: 目标=%.1f°, kp=%.2f, 容差=%.1f°",
            target_yaw_deg_, kp_, tol_deg_);
    }

private:
    // ---------- 成员变量 ----------
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr vel_pub_;
    rclcpp::Subscription<sensor_msgs::msg::Imu>::SharedPtr imu_sub_;
    rclcpp::TimerBase::SharedPtr timer_;

    double target_yaw_deg_{90.0};//目标航向
    double kp_{1.0};
    double max_w_{1.0};
    double tol_deg_{2.0};

    double current_yaw_{0.0};
    double yaw_offset_{0.0};//开机零偏
    bool   offset_init_{false};
    bool   imu_ready_{false};

    // ---------- 角度归一化到 [-pi, pi] ----------
    static double normalize_angle(double a)
    {
        while (a >  M_PI) a -= 2.0 * M_PI;
        while (a < -M_PI) a += 2.0 * M_PI;
        return a;
    }

    void imu_callback(const sensor_msgs::msg::Imu::SharedPtr msg)   // 订阅 /imu/data 每来一帧就调用；msg 是该帧消息指针
    {
        if (msg->orientation_covariance[0] < 0) {                  // 检查姿态是否有效：Imu 约定协方差首元素<0 表示 orientation 字段无效
            RCLCPP_WARN_THROTTLE(this->get_logger(), *this->get_clock(), 1000,  // 每 1000ms 最多打一次警告，避免刷屏
                                "IMU 姿态数据无效");                  
            return;                                               
        }                                                         

        tf2::Quaternion q(                                         
            msg->orientation.x,                                    
            msg->orientation.y,                                   
            msg->orientation.z,                                  
            msg->orientation.w);                                  
        double roll, pitch, yaw;                                   
        tf2::Matrix3x3(q).getRPY(roll, pitch, yaw);              

        if (!offset_init_) {                                       // 是否首次收到 IMU（零偏还没初始化）
            yaw_offset_  = yaw;                                    // 把开机这一帧的 yaw 记为“零偏”，开机朝向即 0°
            offset_init_ = true;                                   // 标记已初始化，之后不再记录
        }                                                          // if 结束

        current_yaw_ = normalize_angle(yaw - yaw_offset_);         // 当前航向 = 原始 yaw − 零偏，再
        imu_ready_   = true;                                     
    }                                                             


   
    void control_callback()                                        // 由 50ms 定时器触发，不接收消息
    {
        if (!imu_ready_) return;                                   // IMU 还没有效数据 → 直接返回，不发指令，防盲动

        double target_rad = target_yaw_deg_ * M_PI / 180.0;        // 目标角度：度 → 弧度（控制统一用弧度）
        double error_rad  = normalize_angle(target_rad - current_yaw_);  // 误差 = 目标 − 当前，归一化到 [-π, π]，保证走最短路径
        double error_deg  = error_rad * 180.0 / M_PI;              // 误差：弧度 → 度，仅用于打印和容差比较

        auto vel_msg = geometry_msgs::msg::Twist();                // 构造一条 Twist 消息，初始 linear/angular 全 0

        if (std::fabs(error_deg) < tol_deg_) {                     // 到位死区：误差绝对值小于容差 → 认为已对准
            vel_msg.angular.z = 0.0;                               // 角速度置 0
            vel_pub_->publish(vel_msg);                            // 发布停止指令，持续告诉底盘别转
            return;                                                // 本周期结束，不再往下算 P 控制
        }                                                          // if 结束

        double wz = kp_ * error_rad;                               // P 控制：角速度 = kp × 误差，误差越大转越快，符号决定转向
        wz = std::clamp(wz, -max_w_, max_w_);                      // 限幅：把角速度夹在 [-max_w, max_w]，防超底盘上限

        vel_msg.angular.z = wz;                                    // 把算出的角速度填入消息
        vel_pub_->publish(vel_msg);                                // 发布速度指令到 /cmd_vel

        RCLCPP_INFO_THROTTLE(this->get_logger(), *this->get_clock(), 500,  // 每 500ms 最多打印一次状态，避免刷屏
            "当前: %.1f°, 目标: %.1f°, 误差: %.1f°, wz: %.3f rad/s", // 日志格式
            current_yaw_ * 180.0 / M_PI,                           // 当前航向：弧度 → 度，便于阅读
            target_yaw_deg_,                                       // 目标角度（度）
            error_deg,                                             // 误差（度）
            wz);                                                   // 本周期角速度
    }                                                              // control_callback 结束
};  

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<ImuLock>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}