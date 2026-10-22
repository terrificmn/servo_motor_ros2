import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription
from launch.launch_description_sources import AnyLaunchDescriptionSource, PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration


def generate_launch_description():
    # Declare arguments for rosbridge (optional overrides)
    port_arg = DeclareLaunchArgument(
        'port',
        default_value='9090',
        description='Port for rosbridge_websocket'
    )
    address_arg = DeclareLaunchArgument(
        'address',
        default_value='',
        description='Bind address for rosbridge_websocket (empty = all interfaces)'
    )
    delay_arg = DeclareLaunchArgument(
        'retry_startup_delay',
        default_value='5.0',
        description='Delay between rosbridge startup retries'
    )

    bridge_respawn_arg = DeclareLaunchArgument(
        'respawn', default_value='true', description='Respawn rosbridge node on exit'
    )

    bridge_respawn_delay_arg = DeclareLaunchArgument(
        'respawn_delay', default_value='2.0', description='Delay before respawning'
    )

    camera_respawn_arg = DeclareLaunchArgument(
        'camera_respawn', default_value='true', description='Respawn camera node on exit'
    )

    camera_respawn_delay_arg = DeclareLaunchArgument(
        'camera_respawn_delay', default_value='1.0', description='Delay before respawning camera node'
    )

    servo_respawn_arg = DeclareLaunchArgument(
        'servo_respawn', default_value='true', description='Respawn pan-tilt node on exit'
    )

    servo_respawn_delay_arg = DeclareLaunchArgument(
        'servo_respawn_delay', default_value='2.0', description='Delay before respawning pan-tilt node'
    )

    # --- rosbridge_server: rosbridge_websocket_launch.xml ---
    # Equivalent to: ros2 launch rosbridge_server rosbridge_websocket_launch.xml
    rosbridge_share = get_package_share_directory('rosbridge_server')
    # Jazzy/humble uses rosbridge_websocket_launch.xml, some forks use rosbridge_websocket.xml
    candidate_paths = [
        os.path.join(rosbridge_share, 'launch', 'rosbridge_websocket_launch.xml'),
        os.path.join(rosbridge_share, 'launch', 'rosbridge_websocket.xml'),
    ]
    rosbridge_launch_path = next((p for p in candidate_paths if os.path.exists(p)), candidate_paths[0])
    rosbridge_launch = IncludeLaunchDescription(
        AnyLaunchDescriptionSource(rosbridge_launch_path),
        launch_arguments={
            'port': LaunchConfiguration('port'),
            'address': LaunchConfiguration('address'),
            'retry_startup_delay': LaunchConfiguration('retry_startup_delay'),
            'respawn': LaunchConfiguration('respawn'),
            'respawn_delay': LaunchConfiguration('respawn_delay'),
        }.items(),
    )

    # --- camera_pub_cpp_ros2: camera_launch.py ---
    camera_share = get_package_share_directory('camera_pub_cpp_ros2')
    camera_launch_path = os.path.join(camera_share, 'launch', 'camera_launch.py')
    camera_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(camera_launch_path),
        launch_arguments={
            'respawn': LaunchConfiguration('camera_respawn'),
            'respawn_delay': LaunchConfiguration('camera_respawn_delay'),
        }.items(),
    )

    # --- servo_motor_ros2: pan_tilt_servo.launch.py (self) ---
    servo_share = get_package_share_directory('servo_motor_ros2')
    servo_launch_path = os.path.join(servo_share, 'launch', 'pan_tilt_servo.launch.py')
    servo_launch = IncludeLaunchDescription(
        PythonLaunchDescriptionSource(servo_launch_path),
        launch_arguments={
            'respawn': LaunchConfiguration('servo_respawn'),
            'respawn_delay': LaunchConfiguration('servo_respawn_delay'),
        }.items(),
    )

    return LaunchDescription([
        port_arg,
        address_arg,
        delay_arg,
        bridge_respawn_arg,
        bridge_respawn_delay_arg,
        camera_respawn_arg,
        camera_respawn_delay_arg,
        servo_respawn_arg,
        servo_respawn_delay_arg,
        rosbridge_launch,
        camera_launch,
        servo_launch,
    ])
