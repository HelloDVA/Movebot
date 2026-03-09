#include <rclcpp/rclcpp.hpp>
//#include <espeak-ng/speak_lib.h>
#include <memory>

#include "movebot_interfaces/srv/speak_text.hpp"

class SpeakNode : public rclcpp::Node {
    public:
        using SpeakText = movebot_interfaces::srv::SpeakText;

        SpeakNode(const std::string& node_name = "speak_node");
        ~SpeakNode();

    private:
        rclcpp::Service<SpeakText>::SharedPtr speak_service_;

        // 方法
        void SpeakServiceCallback(const std::shared_ptr<SpeakText::Request> request, std::shared_ptr<SpeakText::Response> response);
};


