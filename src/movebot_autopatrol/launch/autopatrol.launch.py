import os
import launch
import launch_ros
from ament_index_python.packages import get_package_share_directory
from launch.launch_description_sources import PythonLaunchDescriptionSource

def generate_launch_description():
    # 获取与拼接默认路径
    autopatrol_robot_dir = get_package_share_directory('movebot_autopatrol')
    patrol_config_path = os.path.join(autopatrol_robot_dir, 'config', 'patrol_config.yaml')

    patrol_node = launch_ros.actions.Node(
        package='movebot_autopatrol',
        executable='patrol_node',
        parameters=[patrol_config_path]
    )

    speak_node = launch_ros.actions.Node(
        package='movebot_autopatrol',
        executable='speak_node',
    )

    return launch.LaunchDescription([
        speak_node,
        patrol_node,
    ])
