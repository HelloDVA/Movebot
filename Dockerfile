# 使用 Ubuntu 22.04 作为基础镜像
FROM ubuntu:22.04

# 避免安装时卡在时区选择
ENV DEBIAN_FRONTEND=noninteractive
ENV TZ=Asia/Shanghai

# 安装基础工具和 ROS 2
RUN apt update && apt upgrade -y && \
    apt install -y \
        curl \
        wget \
        git \
        vim \
        nano \
        python3-pip \
        python3-venv \
        software-properties-common \
        lsb-release \
        && \

    # 添加 ROS 2 源
    add-apt-repository universe && \
    curl -sSL https://raw.githubusercontent.com/ros/rosdistro/master/ros.key -o /usr/share/keyrings/ros-archive-keyring.gpg && \
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/usr/share/keyrings/ros-archive-keyring.gpg] http://packages.ros.org/ros2/ubuntu $(lsb_release -cs) main" | tee /etc/apt/sources.list.d/ros2.list > /dev/null && \
    apt update && \

    # 安装 ROS 2 Humble 基础包
    apt install -y \
        ros-humble-ros-base \
        python3-argcomplete \
        && \

    # 安装 colcon（使用拆分包方式）
    apt install -y \
        python3-colcon-core \
        python3-colcon-cmake \
        python3-colcon-ros \
        python3-colcon-bash \
        python3-colcon-argcomplete \
        && \

    # 安装项目特定依赖
    apt install -y \
        ros-humble-xacro \
        ros-humble-robot-state-publisher \
        ros-humble-joint-state-publisher \
        ros-humble-gazebo-ros-pkgs \
        ros-humble-ros2-control \
        ros-humble-ros2-controllers \
        ros-humble-tf-transformations \
        ros-humble-slam-toolbox \
        ros-humble-navigation2 \ 
        ros-humble-nav2-bringup \
        ros-humble-rviz2 \
        ros-humble-teleop-twist-keyboard \
        espeak-ng \
        && \

    # 安装 Python 包
    pip3 install espeakng transforms3d && \

    # 清理缓存
    apt clean && \
    rm -rf /var/lib/apt/lists/*

# 自动 source ROS 2 环境
RUN echo "source /opt/ros/humble/setup.bash" >> ~/.bashrc

# 设置工作目录
WORKDIR /workspace

# 容器启动时运行 bash
CMD ["/bin/bash"]
