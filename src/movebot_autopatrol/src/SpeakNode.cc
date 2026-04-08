#include <chrono>

#include "SpeakNode.h"

SpeakNode::SpeakNode(const std::string& node_name, int max_retries, int retry_interval) 
    : rclcpp::Node(node_name), 
      max_retries_(max_retries),
      retry_interval_(retry_interval) {
    // 初始化espeak
    espeak_Initialize(AUDIO_OUTPUT_PLAYBACK, 500, nullptr, 0);
    espeak_SetVoiceByName("zh");
    espeak_SetParameter(espeakRATE, 160, 0);

    speak_service_ = create_service<SpeakText>("speak_text", [this](const std::shared_ptr<SpeakText::Request> request, const std::shared_ptr<SpeakText::Response> response) {
            this->SpeakServiceCallback(request, response);
    }); 

    RCLCPP_INFO(this->get_logger(), "Speaker服务初始化成功");
}

SpeakNode::~SpeakNode() {
    // 关闭espeak调用
    espeak_Cancel();
    espeak_Terminate();
}

void SpeakNode::SpeakServiceCallback(const std::shared_ptr<SpeakText::Request> request, std::shared_ptr<SpeakText::Response> response) {
    RCLCPP_INFO(this->get_logger(), "收到语音请求: [%s]", request->text.c_str());
    
    bool speak_success = false;
    int retries = max_retries_;
    // 启动定时器
    while (!speak_success && retries > 0) {
        espeak_ERROR err = espeak_Synth(request->text.c_str(), text.length() + 1, 0, POS_CHARACTER, 0, espeakCHARS_AUTO | espeakENDPAUSE, nullptr, nullptr);
        if (err == EE_OK) {
            RCLCPP_INFO(this->get_logger(), "语音合成完成");
            speak_success = true;
        } else {
            RCLCPP_INFO(this->get_logger(), "语音合成失败,错误码%s剩余尝试次数%d", err, retries - 1);
            retries--;
        }
        
        if (retries > 0) {
            std::this_thread::sleep_for(std::chrono::microseconds(retry_interval_));
        }
    }

    if (speak_success) {
        // 等待播放完成
        while (espeak_IsPlaying()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        response->result = true;
        RCLCPP_INFO(this->get_logger(), "语音播放完成");
    } else {
        response->result = false;
        RCLCPP_INFO(this->get_logger(), "语音播放失败");
    }
    
}

int main(int argc, char* argv[]) {
    rclcpp::init(argc, argv); 
    auto speak_service = std::make_shared<SpeakNode>();
    rclcpp::spin(speak_service);
    rclcpp::shutdown();
    return 0;
}
