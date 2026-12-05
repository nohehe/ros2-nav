from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    return LaunchDescription([
        Node(package='assessment_pkg', executable='reverse_avoid', output='screen'),
    ])