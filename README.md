## 移动机器人自动巡逻

**基于Gazebo的移动机器人巡航项目(C++17 ROS 2 Gazebo URDF ROS control Navigation 2 Docker)：**控制仿真环境中为移动机器人进行自动巡检，在通过标记点时进行语音播报与拍照。

**项目启动**：使用dockerfile安装镜像。在本机器上打开图形访问权限，创建docker容器并指定访问图形处理设备，编译运行项目，按顺序启动launch文件，1.movebot_description，2.movebot_naviagton2，3.movebot_autopatrol。

## 功能结构图

movebot_description：负责机器人的各个部件包括身体、雷达、摄像头、轮子、物理特性。负责地图构建，机器人在Gazebo环境下的仿真。

movebot_naviagton2：负责地图的加载与Navigation2的启动与配置。

movebot_interfaces：负责语音合成模块的消息构建。

movebot_autopatrol：负责自动巡逻功能的实现，包括机器人初始位置与巡逻位置的配置，Navigation2的位置初始化与异步调用导航，以及摄像头订阅实现的拍照功能与语音合成服务实现的语音播报功能。

## 测试

运行movebot_description启动仿真。

![1](https://github.com/HelloDVA/Movebot/blob/main/1.png)

运行movebot_navigation2启动Navigation2。

![2](https://github.com/HelloDVA/Movebot/blob/main/2.png)

运行movebot_autopatrol启动自动巡航。

![3](https://github.com/HelloDVA/Movebot/blob/main/3.png)

启动后的tf变换结果图

![tf](https://github.com/HelloDVA/Movebot/blob/main/tf.pdf)
