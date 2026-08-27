#ifndef PAN_TILT_ACTION_SERVER_HPP
#define PAN_TILT_ACTION_SERVER_HPP

#include <memory>
#include <mutex>
#include <chrono>
#include <algorithm>

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <pan_tilt_interfaces/action/pan_tilt.hpp>
#include "servo_motor_ros2/settings/servo_params.hpp"

using PanTilt = pan_tilt_interfaces::action::PanTilt;

class PanTiltActionServer : public rclcpp::Node {
public:
    PanTiltActionServer();

    rclcpp_action::GoalResponse handleGoal(
        const rclcpp_action::GoalUUID &,
        std::shared_ptr<const PanTilt::Goal> goal);

    rclcpp_action::CancelResponse handleCancel(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>>);

    void handleAccepted(
        const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle);
    void executeLoop(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle);

    void writeServoPwm(double pan_deg, double tilt_deg);

private:
    rclcpp_action::Server<PanTilt>::SharedPtr action_server;

    std::mutex action_mutex;
    std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> active_goal;
    rclcpp::Time last_goal_time;

    // Params moved to ServoParams (see settings/servo_params.hpp) — kept here
    // via composition for backward compat. New code should use PanTiltController
    // which owns ServoParams directly.
    std::unique_ptr<ServoParams> servo_params_;

};

#endif // PAN_TILT_ACTION_SERVER_HPP
