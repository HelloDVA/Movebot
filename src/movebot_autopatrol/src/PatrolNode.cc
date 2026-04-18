#include <cinttypes>
#include <cstddef>
#include <cstdio>

#include "PatrolNode.h"

PatrolNode::PatrolNode(const std::string& node_name) 
    : Node(node_name) {
    // 声明参数：告诉系统这个节点需要这三个配置项 
    // 使用方式 ros2 run my_package navigation_node --ros-args --params-file config/robot_params.yaml
    this->declare_parameter<std::vector<double>>("initial_point", {0.0, 0.0, 0.0});
    this->declare_parameter<std::vector<double>>("target_points", {0.0, 0.0, 0.0, 1.0, 1.0, 1.57});
    this->declare_parameter<std::string>("image_save_path", "");
    initial_point_ = this->get_parameter("initial_point").as_double_array();
    target_points_ = this->get_parameter("target_points").as_double_array();
    image_save_path_ = this->get_parameter("image_save_path").as_string();

    initial_pose_pub_ =  this->create_publisher<geometry_msgs::msg::PoseWithCovarianceStamped>("/initialpose", 10);
    nav_client_ = rclcpp_action::create_client<nav2_msgs::action::NavigateToPose>(this, "navigate_to_pose");
    speak_client_ = this->create_client<movebot_interfaces::srv::SpeakText>("speak_text", 5, 10);

    tf_buffer_ = std::make_shared<tf2_ros::Buffer>(this->get_clock());
    tf_listener_ = std::make_shared<tf2_ros::TransformListener>(*tf_buffer_);
    image_sub_ = this->create_subscription<sensor_msgs::msg::Image>("/camera_sensor/image_raw", 10, std::bind(&PatrolNode::ImageCallback, this, std::placeholders::_1));

    RCLCPP_INFO(this->get_logger(), "自动巡航节点初始化完成");
}

PatrolNode::~PatrolNode() {}

void PatrolNode::InitRobotPose() {
    if (initial_point_.size() < 3) {
        RCLCPP_ERROR(this->get_logger(), "initial_point 参数格式错误，需要3个数值");
        return;
    }
    
    // 确保amcl准备就绪
    rclcpp::sleep_for(std::chrono::milliseconds(1000));
    if (initial_pose_pub_->get_subscription_count() == 0) {
        RCLCPP_WARN(this->get_logger(), "amcl初始化订阅仍为启动");
        rclcpp::sleep_for(std::chrono::milliseconds(2000));
    }
    
    auto msg = geometry_msgs::msg::PoseWithCovarianceStamped();
    msg.header.frame_id = "map";
    msg.header.stamp = this->now();
    // 设置位姿
    msg.pose.pose.position.x = initial_point_[0];
    msg.pose.pose.position.y = initial_point_[1];
    msg.pose.pose.position.z = 0.0;
    tf2::Quaternion q;
    q.setRPY(0, 0, initial_point_[2]);
    msg.pose.pose.orientation = tf2::toMsg(q);
    for(int i = 0; i < 36; i++) {
            msg.pose.covariance[i] = 0.0;
    }
    // 设置位置协方差 (x, y 非常小表示高置信度)
    msg.pose.covariance[0] = 0.01;   // x-x
    msg.pose.covariance[7] = 0.01;   // y-y
    msg.pose.covariance[14] = 0.01;  // z-z
    // 设置角度协方差 (roll, pitch, yaw)
    msg.pose.covariance[21] = 0.01;  // roll-roll
    msg.pose.covariance[28] = 0.01;  // pitch-pitch
    msg.pose.covariance[35] = 0.01;  // yaw-yaw
                                     //
    initial_pose_pub_->publish(msg);
    RCLCPP_INFO(this->get_logger(), "Initial pose 设置成功");
}
        
std::vector<std::array<double, 3>> PatrolNode::GetTargetPoints() {
    std::vector<std::array<double, 3>> points;

    if (target_points_.size() % 3 != 0) {
      RCLCPP_ERROR(this->get_logger(), "target_points 参数格式错误，需要3的倍数个数值");
      return points;
    }
    
    for (size_t i = 0; i < target_points_.size(); i += 3) {
        double x = target_points_[i];
        double y = target_points_[i + 1];
        double yaw = target_points_[i + 2];
        points.push_back({x, y, yaw});

        RCLCPP_INFO(this->get_logger(), "获取到目标点: %zu -> (%.2f, %.2f, %.2f)", 
                  i/3, x, y, yaw);
    }

    return points;
}

geometry_msgs::msg::PoseStamped PatrolNode::CreatePoseFromXYYaw(double x, double y, double yaw) {
    geometry_msgs::msg::PoseStamped pose;
    pose.header.frame_id = "map";
    pose.header.stamp = this->now();
    // Pose中的位置信息
    pose.pose.position.x = x;
    pose.pose.position.y = y;
    pose.pose.position.z = 0.0;
    // Pose中的转角信息
    tf2::Quaternion q;
    q.setRPY(0, 0, yaw);
    pose.pose.orientation = tf2::toMsg(q);

    return pose;
}

bool PatrolNode::NavToPose(double x, double y, double yaw) {
    // 确保nav客户端准备就绪 
    if (!nav_client_->wait_for_action_server()) {
        RCLCPP_ERROR(this->get_logger(), "Nav2 Action server not available!");
        return false;
    }

    nav2_msgs::action::NavigateToPose::Goal goal;
    geometry_msgs::msg::PoseStamped target_pose = CreatePoseFromXYYaw(x, y, yaw);
    goal.pose = target_pose;

    auto send_goal_options = rclcpp_action::Client<nav2_msgs::action::NavigateToPose>::SendGoalOptions();
    // response, feedback, result, callback
    send_goal_options.goal_response_callback = [this](const rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::SharedPtr & goal_handle) {
        if (!goal_handle) {
            RCLCPP_ERROR(this->get_logger(), "导航目标被服务器拒绝");
        } else {
            RCLCPP_INFO(this->get_logger(), "导航目标被接受，等待结果...");
        }
    };
    send_goal_options.feedback_callback = [this](rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::SharedPtr, const std::shared_ptr<const nav2_msgs::action::NavigateToPose::Feedback> feedback) {
            RCLCPP_INFO(this->get_logger(), "导航反馈: 剩余距离 %.2f", feedback->distance_remaining);
    };
    send_goal_options.result_callback = [this, x, y](const rclcpp_action::ClientGoalHandle<nav2_msgs::action::NavigateToPose>::WrappedResult & result) {
        char text_buf[256];
        switch (result.code) {
            case rclcpp_action::ResultCode::SUCCEEDED:
                RCLCPP_INFO(this->get_logger(), "导航成功！");
                snprintf(text_buf, sizeof(text_buf), "已经到达目标点%.2f,%.2f,准备记录图像", x, y);
                this->Speak(text_buf);
                this->RecordImage();
                this->Speak("记录图像完成");
                break;
            case rclcpp_action::ResultCode::ABORTED:
                RCLCPP_ERROR(this->get_logger(), "导航被中止");
                snprintf(text_buf, sizeof(text_buf), "导航中止");
                this->Speak(text_buf);
                break;
            case rclcpp_action::ResultCode::CANCELED:
                RCLCPP_WARN(this->get_logger(), "导航被取消");
                break;
            default:
                RCLCPP_ERROR(this->get_logger(), "未知结果代码");
                break;
        }
    };

    auto future_goal_handle = nav_client_->async_send_goal(goal, send_goal_options);

    RCLCPP_INFO(this->get_logger(), "导航目标已发出，等待服务器响应...");
    return true;
}

void PatrolNode::Speak(const std::string& text) {
    // 确保语音服务就绪
    while (!speak_client_->wait_for_service(std::chrono::seconds(1))) {
        RCLCPP_INFO(this->get_logger(), "语音合成服务未上线，等待中...");
    }

    auto request = std::make_shared<movebot_interfaces::srv::SpeakText::Request>();
    request->text = text;
    auto future_result = speak_client_->async_send_request(request, [this, text](){
        auto response = future_result.get();
        if (response->result) {
            RCLCPP_INFO(this->get_logger(), "语音合成成功:[%s]", text.c_str());
        } else {
            RCLCPP_INFO(this->get_logger(), "语音合成失败:[%s]", text.c_str());
        }
    });    
}

void PatrolNode::ImageCallback(sensor_msgs::msg::Image::SharedPtr msg) {
    latest_image_ = msg; 
}
        
void PatrolNode::RecordImage() {
    // 系统记录的图片可用检测
    if (!latest_image_) {
        RCLCPP_WARN(this->get_logger(), "没有可用的图像");
        return;
    } 
    
    // 处理获取位置时时的错误
    try {
        auto pose = GetCurrentPose();
        if (!pose) {
            RCLCPP_WARN(this->get_logger(), "无法获取当前位姿，跳过图像保存");
            return;
        }
        
        cv_ptr_ = cv_bridge::toCvCopy(latest_image_);
        // 文件名称拼接
        std::stringstream ss;
        ss << image_save_path_
        << "image_"
        << pose->transform.translation.x 
        << "_"
        << pose->transform.translation.y
        << ".png";
        cv::imwrite(ss.str(), cv_ptr_->image);

        RCLCPP_INFO(this->get_logger(), "图像已保存");
    } catch (const std::exception& e) {
        RCLCPP_ERROR(this->get_logger(), "保存图像失败: %s", e.what());
    }
}

std::shared_ptr<geometry_msgs::msg::TransformStamped> PatrolNode::GetCurrentPose() {
    auto transform = std::make_shared<geometry_msgs::msg::TransformStamped>();
    try {
        *transform = tf_buffer_->lookupTransform("map", "base_footprint", tf2::TimePointZero, tf2::durationFromSec(1.0));
        // 提取欧拉角用于日志
        tf2::Quaternion q(
            transform->transform.rotation.x,
            transform->transform.rotation.y,
            transform->transform.rotation.z,
            transform->transform.rotation.w
        );
        tf2::Matrix3x3 m(q);
        double roll, pitch, yaw;
        m.getRPY(roll, pitch, yaw);

        RCLCPP_INFO(this->get_logger(), 
                  "平移: (%.2f, %.2f, %.2f), 欧拉角: (%.2f, %.2f, %.2f)",
                  transform->transform.translation.x,
                  transform->transform.translation.y,
                  transform->transform.translation.z,
                  roll, pitch, yaw);

        return transform;
    } catch (const tf2::TransformException& e) {
        RCLCPP_WARN(this->get_logger(), "无法获取坐标变换: %s", e.what());
        return nullptr;
    }
}

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv);
    auto patrol_node = std::make_shared<PatrolNode>();
    patrol_node->Speak("正在初始化位置");
    patrol_node->InitRobotPose();
    patrol_node->Speak("位置初始化完成");

    while (rclcpp::ok()) {
        auto points = patrol_node->GetTargetPoints();
        for (const auto& point : points) {
            double x = point[0]; 
            double y = point[1];
            double yaw = point[2];
            auto target_pose = patrol_node->CreatePoseFromXYYaw(x, y, yaw);
            
            // 语音转换临时缓冲区
            char text_buf[256];
            snprintf(text_buf, sizeof(text_buf), "准备前往目标点%.2f,%.2f", x, y);
            patrol_node->Speak(text_buf);
            if (patrol_node->NavToPose(target_pose)) {
                // Navigating. The robot can do other things.
            } else {

            }

            // 到达失败处理
            rclcpp::sleep_for(std::chrono::milliseconds(2000));
        }
    }

    rclcpp::shutdown();
    return 0;
}

