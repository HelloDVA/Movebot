#include "rclcpp/rclcpp.hpp"
#include "rclcpp_action/rclcpp_action.hpp"
#include "nav2_msgs/action/navigate_to_pose.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"
#include "geometry_msgs/msg/transform_stamped.hpp"
#include "tf2_ros/buffer.h"
#include "tf2_ros/transform_listener.h"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"
#include "tf2/LinearMath/Quaternion.h"
#include "opencv2/opencv.hpp"
#include "cv_bridge/cv_bridge.h"
#include "sensor_msgs/msg/image.hpp"

#include <array>
#include <string>
#include <vector>

#include "movebot_interfaces/srv/speak_text.hpp"

class PatrolNode : public rclcpp::Node{
    public:
        PatrolNode(const std::string& node_name = "patrol_node");
        ~PatrolNode();

        void InitRobotPose();
        std::vector<std::array<double, 3>> GetTargetPoints();
        geometry_msgs::msg::PoseStamped CreatePoseFromXYYaw(double x, double y, double yaw);
        //bool NavToPose(const geometry_msgs::msg::PoseStamped& target_pose);
        bool NavToPose(double x, double y, double yaw);
        void Speak(const std::string& text);
        void RecordImage();

    private:
        rclcpp::Publisher<geometry_msgs::msg::PoseWithCovarianceStamped>::SharedPtr initial_pose_pub_;
        rclcpp_action::Client<nav2_msgs::action::NavigateToPose>::SharedPtr nav_client_;
        rclcpp::Client<movebot_interfaces::srv::SpeakText>::SharedPtr speak_client_;
        rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr image_sub_;
        // 机器人位置与目标位置
        std::vector<double> initial_point_; 
        std::vector<double> target_points_; 
        // 机器人导航坐标变换
        std::shared_ptr<tf2_ros::Buffer> tf_buffer_;
        std::shared_ptr<tf2_ros::TransformListener> tf_listener_;
        // 拍照功能
        sensor_msgs::msg::Image::SharedPtr latest_image_;
        cv_bridge::CvImagePtr cv_ptr_;
        std::string image_save_path_;
    
        // 方法
        std::shared_ptr<geometry_msgs::msg::TransformStamped> GetCurrentPose();
        void ImageCallback(sensor_msgs::msg::Image::SharedPtr msg);
};   
