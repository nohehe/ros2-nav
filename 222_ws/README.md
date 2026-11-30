# ROS 2 雷达避障仿真

这个示例在 Gazebo 中启动一台带激光雷达的小车和一个书架。`lidar_behavior` 节点读取 `/scan`，通过 `/cmd_vel` 控制小车直行和转向。

## 1. 编译

需要 Ubuntu 22.04、ROS 2 Humble、`colcon` 和 Gazebo Classic 的 ROS 2 插件。如果缺少仿真依赖，参照 [wpr_simulation2 的依赖安装说明](src/wpr_simulation2/README.md#使用说明)。

在 `222_ws` 根目录打开终端，执行：

```bash
source /opt/ros/humble/setup.bash
colcon build --base-paths src/wpr_simulation2 src/lidar_pkg
```

如果仿真包已经编译好，之后只修改避障代码时，可以只编译 `lidar_pkg`：

```bash
colcon build --base-paths src/lidar_pkg
```

## 2. 启动 Gazebo

在第一个终端里执行以下命令。等 Gazebo 窗口里出现小车和书架，再启动避障节点。

```bash
cd ~/222_ws
source /opt/ros/humble/setup.bash
source install/setup.bash
ros2 launch wpr_simulation2 wpb_simple.launch.py
```

如果工作区放在别的位置，把 `~/222_ws` 换成实际路径。

## 3. 启动避障节点

打开第二个终端，执行：

```bash
cd ~/222_ws
source /opt/ros/humble/setup.bash
source install/setup.bash
ros2 run lidar_pkg lidar_behavior
```

演示时只运行一个速度控制节点。先关闭 `vel_node`、键盘遥控或导航节点，避免多个节点同时向 `/cmd_vel` 发指令。

## 4. 观察效果

- 小车先以 `0.1 m/s` 向前走。它每帧检查车头前方 `±30°` 内的最近测距。
- 最近距离低于 `1.5 m` 时，小车以 `0.3 rad/s` 原地左转。超过 `1.7 m` 或前方全部是正常的无回波时，恢复直行。两条阈值之间保持上一帧的动作。
- 如需看速度指令，在第三个终端加载同样的环境后运行 `ros2 topic echo /cmd_vel`。直行时看 `linear.x`，左转时看 `angular.z`。

结束演示时，在避障终端和 Gazebo 终端分别按 `Ctrl+C`。重新启动场景即可从初始位置再演示一次。

避障源码在 [`src/lidar_pkg/src/lidar_behavior.cpp`](src/lidar_pkg/src/lidar_behavior.cpp)。
