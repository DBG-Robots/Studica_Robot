// Nimmt cmd_vel entgegen und steuert damit die vier Motoren am Titan.
// Der Titan wird direkt über die VMX-HAL per CAN angesprochen (ohne studica_control).
// Läuft nur mit Root-Rechten, und nur ein Programm darf gleichzeitig auf die VMX zugreifen.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>

#include "geometry_msgs/msg/twist.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32_multi_array.hpp"
#include "VMXPi.h"

using namespace std::chrono_literals;

namespace {
const uint32_t kBase = 33554432 + 786432;  // Titan-CAN-Basisadresse
enum Index {
    kDisabled = 0, kEnabled = 1, kSetMotorSpeed = 2, kConfigMotor = 10, kEncoder0 = 37
};
}  // namespace

class CmdVelNode : public rclcpp::Node {
public:
    CmdVelNode() : Node("cmd_vel_node") {
        can_id_ = declare_parameter("can_id", 42);
        int freq = declare_parameter("motor_freq", 15600);
        left_ = declare_parameter("left_motors", std::vector<int64_t>{2, 3});
        right_ = declare_parameter("right_motors", std::vector<int64_t>{0, 1});
        sign_left_ = declare_parameter("invert_left", true) ? -1.0 : 1.0;
        sign_right_ = declare_parameter("invert_right", true) ? -1.0 : 1.0;
        max_linear_ = declare_parameter("max_linear", 0.5);
        track_ = declare_parameter("track_width", 0.3);
        timeout_ = declare_parameter("timeout", 0.5);

        vmx_ = std::make_unique<VMXPi>(true, 50);
        if (!vmx_->IsOpen()) throw std::runtime_error("VMX nicht verfuegbar (Root? laeuft noch der Studica-Treiber?)");
        vmx_->can.OpenReceiveStream(rx_, 0, 0, 100, &err_);
        vmx_->can.EnableReceiveStreamBlackboard(rx_, true, &err_);
        vmx_->can.FlushRxFIFO(&err_);
        vmx_->can.SetMode(VMXCAN::VMXCAN_NORMAL, &err_);

        uint8_t cfg[8] = {0, uint8_t(freq & 0xFF), uint8_t(freq >> 8), 0, 0, 0, 0, 0};
        for (int m = 0; m < 4; m++) { cfg[0] = m; send(kConfigMotor, cfg, 0); }
        std::this_thread::sleep_for(1s);  // der Titan braucht kurz, bevor er Enable annimmt
        uint8_t zero[8] = {0};
        send(kEnabled, zero, 100);        // Heartbeat alle 100 ms (macht die HAL selbst)

        sub_ = create_subscription<geometry_msgs::msg::Twist>(
            "cmd_vel", 10, std::bind(&CmdVelNode::on_twist, this, std::placeholders::_1));
        ticks_pub_ = create_publisher<std_msgs::msg::Int32MultiArray>("encoder_ticks", 10);
        last_cmd_ = now();
        send_timer_ = create_wall_timer(20ms, std::bind(&CmdVelNode::send_motors, this));
        ticks_timer_ = create_wall_timer(50ms, std::bind(&CmdVelNode::publish_ticks, this));
        RCLCPP_INFO(get_logger(), "bereit: max_linear %.2f m/s, Spurweite %.2f m, Timeout %.2f s",
                    max_linear_, track_, timeout_);
    }

    ~CmdVelNode() override {
        uint8_t zero[8] = {0};
        for (int m = 0; m < 4; m++) set_motor(m, 0.0);
        std::this_thread::sleep_for(100ms);
        for (int i = 0; i < 3; i++) { send(kDisabled, zero, 0); std::this_thread::sleep_for(30ms); }
    }

private:
    uint32_t addr(int index) const { return kBase + 64 * index + can_id_; }

    void send(int index, const uint8_t* data, int period_ms) {
        VMXCANMessage msg;
        msg.dataSize = 8;
        msg.setData(data, 8);
        msg.messageID = addr(index);
        vmx_->can.SendMessage(msg, period_ms, &err_);
    }

    // value -1..1 -> ein Frame [Motor, Duty %, inA, inB]
    void set_motor(int motor, double value) {
        value = std::clamp(value, -1.0, 1.0);
        uint8_t duty = uint8_t(std::lround(std::fabs(value) * 100.0));
        uint8_t a = 1, b = 1;  // 0 = bremsen
        if (value > 0.0) { a = 1; b = 0; }
        if (value < 0.0) { a = 0; b = 1; }
        uint8_t data[8] = {uint8_t(motor), duty, a, b, 0, 0, 0, 0};
        send(kSetMotorSpeed, data, 0);
    }

    void on_twist(const geometry_msgs::msg::Twist::SharedPtr msg) {
        double l = (msg->linear.x - msg->angular.z * track_ / 2.0) / max_linear_;
        double r = (msg->linear.x + msg->angular.z * track_ / 2.0) / max_linear_;
        double biggest = std::max(std::fabs(l), std::fabs(r));
        if (biggest > 1.0) { l /= biggest; r /= biggest; }  // Kurve bleibt erhalten
        left_cmd_ = l;
        right_cmd_ = r;
        last_cmd_ = now();
    }

    void send_motors() {
        bool stale = (now() - last_cmd_).seconds() > timeout_;
        double l = stale ? 0.0 : left_cmd_ * sign_left_;
        double r = stale ? 0.0 : right_cmd_ * sign_right_;
        for (auto m : left_) set_motor(int(m), l);
        for (auto m : right_) set_motor(int(m), r);
    }

    void publish_ticks() {
        std_msgs::msg::Int32MultiArray msg;
        for (int m = 0; m < 4; m++) {
            VMXCANTimestampedMessage frame;
            uint64_t ts;
            bool already;
            int32_t ticks = 0;
            if (vmx_->can.GetBlackboardEntry(rx_, addr(kEncoder0 + m), frame, ts, already, &err_)) {
                ticks = int32_t(frame.data[0] | frame.data[1] << 8 | frame.data[2] << 16 |
                                uint32_t(frame.data[3]) << 24);
            }
            // Vorzeichen so, dass Vorwärtsfahrt positiv zählt
            bool is_left = std::find(left_.begin(), left_.end(), m) != left_.end();
            msg.data.push_back(ticks * int32_t(is_left ? sign_left_ : sign_right_));
        }
        ticks_pub_->publish(msg);
    }

    std::unique_ptr<VMXPi> vmx_;
    VMXErrorCode err_;
    VMXCANReceiveStreamHandle rx_;
    int can_id_;
    std::vector<int64_t> left_, right_;
    double sign_left_, sign_right_, max_linear_, track_, timeout_;
    double left_cmd_ = 0.0, right_cmd_ = 0.0;
    rclcpp::Time last_cmd_;
    rclcpp::Subscription<geometry_msgs::msg::Twist>::SharedPtr sub_;
    rclcpp::Publisher<std_msgs::msg::Int32MultiArray>::SharedPtr ticks_pub_;
    rclcpp::TimerBase::SharedPtr send_timer_, ticks_timer_;
};

int main(int argc, char** argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<CmdVelNode>());
    rclcpp::shutdown();
    return 0;
}
