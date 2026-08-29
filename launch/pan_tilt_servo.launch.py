import os
from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch_ros.actions import Node

def generate_launch_description():
    package_name = 'servo_motor_ros2'
    package_share_dir = get_package_share_directory(package_name)
    
    # YAML configuration file
    yaml_config_path = os.path.join(package_share_dir, 'params', 'config.yaml')

    # Create the node execution action passing the parameters file
    pan_tilt_node = Node(
        package=package_name,
        executable='servo_motor_ros2_node',
        name='pan_tilt_controller', ## IMPORANT -> the same node name rclcpp::Node is initialized 
        output='screen',
        parameters=[yaml_config_path] ## it automatically binds a YAML config
    )

    return LaunchDescription([
        pan_tilt_node
    ])