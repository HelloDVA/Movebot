
#include "SpeakNode.h"

SpeakNode::SpeakNode(const std::string& node_name) 
    : rclcpp::Node(node_name) {
    // 初始化espeak
    /* espeak_Initialize(AUDIO_OUTPUT_PLAYBACK, 500, nullptr, 0); */
    /* espeak_SetVoiceByName("zh"); */
    /* espeak_SetParameter(espeakRATE, 160, 0); */

    speak_service_ = create_service<SpeakText>("speak_text", [this](const std::shared_ptr<SpeakText::Request> request, const std::shared_ptr<SpeakText::Response> response) {
            this->SpeakServiceCallback(request, response);
    }); 

    RCLCPP_INFO(this->get_logger(), "Speaker服务初始化成功");
}

SpeakNode::~SpeakNode() {
    // 关闭espeak调用
    /* espeak_Cancel(); */
    /* espeak_Terminate(); */
}

void SpeakNode::SpeakServiceCallback(const std::shared_ptr<SpeakText::Request> request, std::shared_ptr<SpeakText::Response> response) {
    RCLCPP_INFO(this->get_logger(), "收到语音请求: [%s]", request->text.c_str());

    /* espeak_Synth(request->text.c_str(), text.length() + 1, 0, POS_CHARACTER, 0, */ 
    /*              espeakCHARS_AUTO | espeakENDPAUSE, nullptr, nullptr); */
    /* while (espeak_IsPlaying()) { */
    /*     std::this_thread::sleep_for(std::chrono::milliseconds(10)); */
    /* } */

    response->result = true;
    RCLCPP_INFO(this->get_logger(), "语音播放完成");
}

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv); 
    auto speak_service = std::make_shared<SpeakNode>();
    rclcpp::spin(speak_service);
    rclcpp::shutdown();
    return 0;
}
