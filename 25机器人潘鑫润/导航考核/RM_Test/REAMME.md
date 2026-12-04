──  gyroscope                   #小陀螺
│   ├── CMakeLists.txt
│   ├── include
│   │   └── gyroscope
│   ├── LICENSE
│   ├── package.xml
│   └── src
│       └── spin_avoid.cpp
├── imudata                     #imu航向锁定
│   ├── CMakeLists.txt
│   ├── include
│   │   └── imudata
│   ├── LICENSE
│   ├── package.xml
│   └── src
│       └── imu_data_node.cpp
├── laserscan                   #订阅/scan数据
│   ├── CMakeLists.txt
│   ├── include
│   │   └── laserscan
│   ├── LICENSE
│   ├── package.xml
│   └── src
│       └── laserscan_node.cpp
├── movelinear                  #完成6个动作
│   ├── CMakeLists.txt
│   ├── include
│   │   └── movelinear
│   ├── package.xml
│   └── src
│       └── Move.cpp
├── talker_listener             #发布与订阅
│   ├── CMakeLists.txt
│   ├── launch
│   │   └── Talker_Listener.launch.py
│   ├── package.xml
│   └── src
│       ├── listener_node.cpp
│       └── talker_node.cpp

===============================================test1===========================================
cd ~/ros2/RM_Test/test
colcon build
source install/setup.bash
ros2 launch talker_listener Talker_Listener.launch.py


===============================================test2===========================================
#新开终端加载环境
cd ~/ros2/RM_Test/test
source /opt/ros/humble/setup.bash
source install/setup.bash
ros2 launch wpr_simulation2 wpb_simple.launch.py

#在ros2 launch talker_listener Talker_Listener.launch.py的终端中
clear
ros2 run movelinear Move_node

#可以新开系统终端查看
ros2 topic echo /odom --field pose.pose
ros2 topic echo /cmd_vel
===============================================test3===========================================
ros2 run laserscan laserscan_node


===============================================test4===========================================
ros2 run imudata imu_data_node


===============================================test5==========================================
ros2 run gyroscope spin_avoid_node

