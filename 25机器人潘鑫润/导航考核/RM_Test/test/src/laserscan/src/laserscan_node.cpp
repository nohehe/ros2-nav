#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/laser_scan.hpp"
#include "geometry_msgs/msg/twist.hpp"

#include <cmath>
#include <limits>
#include <functional>

using namespace std::chrono_literals;

class ReserveNode : public rclcpp::Node
{
public:
    ReserveNode() : Node("reserve_node")
    {
        cmd_vel_pub_ = create_publisher<geometry_msgs::msg::Twist>("cmd_vel", 10);
        laser_sub_   = create_subscription<sensor_msgs::msg::LaserScan>(
            "scan", rclcpp::SensorDataQoS(),
            std::bind(&ReserveNode::laser_callback, this, std::placeholders::_1));
        start_time_ = now();
        timer_ = create_wall_timer(100ms, std::bind(&ReserveNode::timer_callback, this));
    }

private:
    enum class State { TURNING, AVOIDING, DONE };

    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr cmd_vel_pub_;
    rclcpp::Subscription<sensor_msgs::msg::LaserScan>::SharedPtr laser_sub_;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Time start_time_;
    sensor_msgs::msg::LaserScan::SharedPtr last_scan_;

    State state_ = State::TURNING;

    // ---- 转向参数（不给分，但必须转够 180°）----
    static constexpr double TURN_SPEED = 0.5;
    static constexpr double TURN_TIME  = (M_PI / TURN_SPEED) * 1.1;

    // ---- 后方扇区（屁股 scan，5 分）----
    static constexpr double REAR_CENTER     = M_PI;
    static constexpr double REAR_HALF_WIDTH = 0.5;

    // ---- 避障参数（10 分）----
    static constexpr double REAR_STOP   = 0.30;
    static constexpr double REAR_SLOW   = 0.80;
    static constexpr double BACK_SPEED  = 0.15;
    static constexpr double CREEP_SPEED = 0.05;
    static constexpr double AVOID_TURN  = 0.6;
    static constexpr double CLEAR_DIST  = 3.00;   // ★ 修改：0.90 → 3.00，避免 2.58m 直接判完成

    // ★ 新增：完成条件门槛
    static constexpr int    CLEAR_FRAMES    = 10;   // ★ 新增：连续清空帧数（100ms/帧 → 约 1 秒）
    static constexpr double MIN_BACKED_DIST = 0.50; // ★ 新增：至少实际倒车 0.5m 才算完成
    static constexpr double DT              = 0.10; // ★ 新增：定时器周期，用于估算倒车距离

    // ★ 新增：三个统计成员
    int    clear_count_          = 0;     // ★ 新增：连续清空帧计数
    double backed_distance_      = 0.0;   // ★ 新增：累计倒车距离
    bool   encountered_obstacle_ = false; // ★ 新增：是否曾遇到近障碍物

    double rear_min_distance(const sensor_msgs::msg::LaserScan::SharedPtr &msg, double &angle_out)
    {
        double best = std::numeric_limits<double>::infinity();
        angle_out = 0.0;
        if (!msg) return best;

        for (size_t i = 0; i < msg->ranges.size(); ++i) {
            float r = msg->ranges[i];
            if (!std::isfinite(r) || r < msg->range_min || r > msg->range_max) continue;

            double angle = msg->angle_min + static_cast<double>(i) * msg->angle_increment;
            double diff  = std::abs(angle - REAR_CENTER);
            if (diff > M_PI) diff = 2.0 * M_PI - diff;
            if (diff > REAR_HALF_WIDTH) continue;

            if (r < best) { best = r; angle_out = angle; }
        }
        return best;
    }

    void timer_callback()
    {
        geometry_msgs::msg::Twist cmd;

        // ========= 阶段 1：原地转 180° =========
        if (state_ == State::TURNING) {
            if ((now() - start_time_).seconds() < TURN_TIME) {
                cmd.angular.z = TURN_SPEED;
            } else {
                state_ = State::AVOIDING;
                RCLCPP_INFO(get_logger(), "转向完成，开始读取后方 scan 并避障");
            }
            cmd_vel_pub_->publish(cmd);
            return;
        }

        // ========= 阶段 2：避障 =========
        if (state_ == State::AVOIDING) {
            if (!last_scan_) {
                cmd_vel_pub_->publish(cmd);
                return;
            }

            double d, a;
            d = rear_min_distance(last_scan_, a);
            RCLCPP_INFO(get_logger(), "后方 d=%.3f m, a=%.3f rad, 已倒 %.2f m",
                        d, a, backed_distance_);   // ★ 修改：日志多了“已倒 x.xx m”

            // ★ 新增：统计是否遇到近障碍物
            if (std::isfinite(d) && d < REAR_SLOW) {
                encountered_obstacle_ = true;
            }

            // ★ 新增：统计连续清空帧数
            if (!std::isfinite(d) || d >= CLEAR_DIST) {
                clear_count_++;
            } else {
                clear_count_ = 0;
            }

            // ★ 新增：完成判断——连续清空 + 已倒够距离
            if (clear_count_ >= CLEAR_FRAMES && backed_distance_ > MIN_BACKED_DIST) {
                state_ = State::DONE;
                RCLCPP_INFO(get_logger(),
                            "已倒车 %.2f m 且后方连续清空，任务完成", backed_distance_);
                cmd_vel_pub_->publish(cmd);
                return;
            }

            // ---- 三档决策 ----
            if (!std::isfinite(d)) {
                // ★ 修改：原来这里直接 DONE，现在保持慢速倒车
                cmd.linear.x = -BACK_SPEED;
            } else if (d < REAR_STOP) {
                cmd.linear.x  = -CREEP_SPEED;
                cmd.angular.z = (a > REAR_CENTER) ? -AVOID_TURN : AVOID_TURN;
            } else if (d < REAR_SLOW) {
                cmd.linear.x = -BACK_SPEED * (d - REAR_STOP) / (REAR_SLOW - REAR_STOP);
            } else {
                // ★ 修改：原来这里 d >= CLEAR_DIST 直接 DONE，现在统一走正常倒车
                cmd.linear.x = -BACK_SPEED;
            }

            // ★ 新增：累计倒车距离
            if (cmd.linear.x < 0.0) {
                backed_distance_ += std::abs(cmd.linear.x) * DT;
            }

            cmd_vel_pub_->publish(cmd);
            return;
        }

        // ========= 阶段 3：完成，停车 =========
        cmd_vel_pub_->publish(cmd);
    }

    void laser_callback(const sensor_msgs::msg::LaserScan::SharedPtr msg)
    {
        last_scan_ = msg;
    }
};

int main(int argc, char *argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<ReserveNode>());
    rclcpp::shutdown();
    return 0;
}