import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    params = os.path.join(get_package_share_directory('studica_cmdvel'), 'config', 'cmdvel.yaml')
    return LaunchDescription([
        # Die VMX-HAL braucht Root, wie beim studica_control-Treiber
        Node(package='studica_cmdvel', executable='cmd_vel_node', name='cmd_vel_node',
             parameters=[params], prefix='sudo -E', output='screen'),
    ])
