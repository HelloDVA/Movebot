cmake_minimum_required(VERSION 3.8)
project(movebot_autopatrol)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# 查找依赖包
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(nav2_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(tf2 REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_geometry_msgs REQUIRED)
find_package(cv_bridge REQUIRED)
find_package(OpenCV REQUIRED)
find_package(movebot_interfaces REQUIRED)
# find_package(PkgConfig REQUIRED)
# pkg_check_modules(ESPEAK_NG REQUIRED espeak-ng)

# 包含目录
include_directories(include)

# 创建可执行文件
add_executable(patrol_node src/PatrolNode.cc)

# 链接库
ament_target_dependencies(
    patrol_node
    rclcpp
    rclcpp_action
    nav2_msgs
    geometry_msgs
    sensor_msgs
    tf2
    tf2_ros
    tf2_geometry_msgs
    cv_bridge
    OpenCV
    movebot_interfaces
)

add_executable(speak_node src/SpeakNode.cc)

ament_target_dependencies(
    speak_node
    rclcpp
    movebot_interfaces
)

# 安装目标
install(TARGETS
    patrol_node
    speak_node
    DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY launch config
  DESTINATION share/${PROJECT_NAME}
)

ament_package()
