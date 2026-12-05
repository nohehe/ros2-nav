from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(package='assessment_pkg', executable='test_pub', output='screen'),
        Node(package='assessment_pkg', executable='test_sub', output='screen'),
    ])