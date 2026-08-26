#ifndef PAN_TILT_ACTION_SERVER_HPP
#define PAN_TILT_ACTION_SERVER_HPP

#include <memory>
#include <mutex>
#include <chrono>
#include <algorithm>

#include <rclcpp/rclcpp.hpp>
#include <rclcpp_action/rclcpp_action.hpp>
#include <pan_tilt_interfaces/action/pan_tilt.hpp>

using PanTilt = pan_tilt_interfaces::action::PanTilt;

class PanTiltActionServer : public rclcpp::Node {
public:
    PanTiltActionServer();

    rclcpp_action::GoalResponse handleGoal(const rclcpp_action::GoalUUID &,
                                                            std::shared_ptr<const PanTilt::Goal> goal);

    rclcpp_action::CancelResponse handleCancel(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>>);

    void handleAccepted(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle);
    void executeLoop(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle);

    void writeServoPwm(double pan_deg, double tilt_deg);
    

private:
    rclcpp_action::Server<PanTilt>::SharedPtr action_server;

    std::mutex action_mutex;
    std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> active_goal;
    rclcpp::Time last_goal_time;

    double m_pan_angle{0.0};
    double m_tilt_angle{0.0};
    double m_pan_min, m_pan_max, m_tilt_min, m_tilt_max;
    double m_max_deg_per_sec;
    double m_watchdog_timeout;
    
};

#endif // PAN_TILT_ACTION_SERVER_HPP