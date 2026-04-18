### 移动机器人自动巡逻

**基于Gazebo的移动机器人巡航项目(C++17 ROS 2 Gazebo URDF ROS control Navigation 2 Docker)：**控制仿真环境中为移动机器人进行自动巡检，在通过标记点时进行语音播报与拍照。

**项目启动**：使用dockerfile安装镜像。在本机器上打开图形访问权限，创建docker容器并指定访问图形处理设备，编译运行项目，按顺序启动launch文件，1.movebot_description，2.movebot_naviagton2，3.movebot_autopatrol。



### 功能结构图

movebot_description：负责机器人的各个部件包括身体、雷达、摄像头、轮子、物理特性。负责地图构建，机器人在Gazebo环境下的仿真。

movebot_naviagton2：负责地图的加载与Navigation2的启动与配置。

movebot_interfaces：负责语音合成模块的消息构建。

movebot_autopatrol：负责自动巡逻功能的实现，包括机器人初始位置与巡逻位置的配置，Navigation2的位置初始化与异步调用导航，以及摄像头订阅实现的拍照功能与语音合成服务实现的语音播报功能。



### 需求分析

```
- 机器人搭建，包括相机，雷达，轮子，IMU惯性单元，执行器。
- 机器人仿真环境接入。
- SLAM建图。
- Navigation配置。
- 自动巡航，根据位置参数，在地图上进行巡航，到达目标点完成拍照与语音交互。
```



### 概要设计

```
机器人模块
- 基本底盘
- IMU，摄像头，雷达传感器
- 执行器，主动轮，从动轮
- Gazebo仿真插件

SLAM建图

Navigation配置

自动巡检
- 启动后，完成小车的初始化定位。
- 根据参数中的坐标开始自动巡检。
- 到达目的地之后，保存拍摄的照片，调用语音播报服务。
```



### 详细设计

##### 机器人模块

```
机器人
- 基础文件定义：base_footprint：小车投影坐标系，base_link：小车中心坐标系。
- 惯性计算宏定义：计算描述中用到的长方体，圆柱体，球体的惯性。
- ros2control宏定义：左轮与右轮的状态读取，包括角度，转速，力矩，计算里程计数据。控制轮子速度移动。
- 相机定义：定义相机，定义camera_optical_link相机坐标系，定义camera_optical_link到camera_link相机坐标系变换，定义base_link坐标系变换。
- 雷达定义：定义雷达，雷达称杆。定义雷达，雷达撑杆，机器底盘的坐标变换。
- 惯性单元定义：定义惯性单元。定义惯性单元与机器底盘的坐标变换。
- 仿真插件：包括控制仿真参数，感知仿真参数。
- 机器人集成：汇总上述设备。
```

##### 导航模块

```
SLAM建造图

Navigation导航

```

##### 自动巡检模块

```
位姿初始化
- amcl就绪检测，等待确保amcl启动。
- 从参数中获取初始位姿，构造PoseStamped信息，发布。

导航实现
- 提取导航数据：从参数中提取数据，保存到array数组中，每个为一个三元组。
- 构造导航点：根据位置信息与转角信息，构造导航点PoseStamped。
- 导航调用：检验导航客户端准备情况。设置导航目标。导航过程调用。导航结束回调函数，出发拍照与语音播报。异步非阻塞调用。

语音播报
- 服务准备：通过服务，将文字发送给转换服务器。
- 语音转换：使用espeaklinux调用接口，完成转换。
- 非阻塞异步调用：避免语音转换时阻碍导航。

拍照保存
- 获取图片：订阅相机信息，定时更新，需要时保存。
- 获取位置：获取tf变换计算结果。


```



### 测试

运行movebot_description启动仿真。

![1](https://github.com/HelloDVA/Movebot/blob/main/1.png)

运行movebot_navigation2启动Navigation2。

![2](https://github.com/HelloDVA/Movebot/blob/main/2.png)

运行movebot_autopatrol启动自动巡航。

![3](https://github.com/HelloDVA/Movebot/blob/main/3.png)

启动后的tf变换结果图

![tf](https://github.com/HelloDVA/Movebot/blob/main/tf.pdf)
