#ifndef PAN_TILT_CONTROLLER_HPP
#define PAN_TILT_CONTROLLER_HPP

#include <memory>
#include <mutex>
#include <chrono>
#include <algorithm>
#include <thread>
#include <atomic>

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <std_msgs/msg/int16.hpp>
#include <std_msgs/msg/int16_multi_array.hpp>
#include <std_cout/std_cout.hpp>
#include <pan_tilt_interfaces/action/pan_tilt.hpp>

#include "servo_motor_ros2/servo/servo_gpio.hpp"
#include "servo_motor_ros2/settings/servo_params.hpp"

using PanTilt = pan_tilt_interfaces::action::PanTilt;

class PanTiltController : public rclcpp::Node {
public:
    PanTiltController();

    // Action server callbacks
    rclcpp_action::GoalResponse handleGoal(
        const rclcpp_action::GoalUUID &,
        std::shared_ptr<const PanTilt::Goal> goal);
    rclcpp_action::CancelResponse handleCancel(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>>);
    void handleAccepted(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle);
    void executeLoop(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle);
    void writeServoPwm(double pan_deg, double tilt_deg);

    // Legacy controller callbacks — pasted from ServoController including comments
    void servoControlCb(const std_msgs::msg::Int16MultiArray & msg);
    void cameraStatusCb(const std_msgs::msg::Int16 & cam_msg);

private:
    int angleToPwm(double angle_deg, double min_deg, double max_deg);

    // Action server
    rclcpp_action::Server<PanTilt>::SharedPtr action_server_;
    std::mutex action_mutex_;
    std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> active_goal_;
    rclcpp::Time last_goal_time_;

    // Servo hardware
    ServoGpio servoGpioHorizontal;
    ServoGpio servoGpioVertical;
    std::mutex servo_mutex_;

    // Params — owns pan/tilt state + limits (moved from PanTiltActionServer)
    std::unique_ptr<ServoParams> servo_params_;

    // Legacy subscriptions
    rclcpp::Subscription<std_msgs::msg::Int16MultiArray>::SharedPtr sub_servo_controll;
    rclcpp::Subscription<std_msgs::msg::Int16>::SharedPtr sub_cam_status;
    rclcpp::Publisher<std_msgs::msg::Int16>::SharedPtr pub_cam_trigger;

    // Callback groups for MultiThreadedExecutor
    rclcpp::CallbackGroup::SharedPtr cbg_subs_;
    rclcpp::CallbackGroup::SharedPtr cbg_action_;

    std::atomic<bool> camera_on_flag {false};
    std::atomic<bool> camera_off_flag {false};

    StdCout m_sc;
};

#endif // PAN_TILT_CONTROLLER_HPP
