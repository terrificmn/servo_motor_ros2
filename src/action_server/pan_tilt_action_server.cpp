#include "servo_motor_ros2/action_server/pan_tilt_action_server.hpp"

PanTiltActionServer::PanTiltActionServer() : Node("pan_tilt_action_server") {
    servo_params_ = std::make_unique<ServoParams>(*this);

    action_server = rclcpp_action::create_server<PanTilt>(
        this,
        "pan_tilt",
        std::bind(&PanTiltActionServer::handleGoal, this, std::placeholders::_1,
    std::placeholders::_2),
        std::bind(&PanTiltActionServer::handleCancel, this, std::placeholders::_1),
        std::bind(&PanTiltActionServer::handleAccepted, this, std::placeholders::_1)
    );

    RCLCPP_INFO(this->get_logger(), "pan_tilt action server ready");

}

rclcpp_action::GoalResponse PanTiltActionServer::handleGoal(
    const rclcpp_action::GoalUUID &,
    std::shared_ptr<const PanTilt::Goal> goal) {
    // Just sanity-clamp speeds; always accept - new goals are meant to preempt old ones
    (void)goal;
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse PanTiltActionServer::handleCancel(
    const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>>) {
    return rclcpp_action::CancelResponse::ACCEPT;
}

void PanTiltActionServer::handleAccepted(
    const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle) {
    std::lock_guard<std::mutex> lock(action_mutex);

    // A new goal arriving means the old one is superseded (preempted).
    // rclcpp_action does NOT auto-abort the previous goal for you - do it explicitly.
    if (this->active_goal && this->active_goal->is_active()) {
        auto result = std::make_shared<PanTilt::Result>();
        result->final_pan_angle = servo_params_->m_pan_angle;
        result->final_tilt_angle = servo_params_->m_tilt_angle;
        result->stop_reason = "preempted";
        this->active_goal->abort(result);
    }

    this->active_goal = goal_handle;
    this->last_goal_time = this->now();

    // Kick off (or restart) the control loop thread for this goal
    std::thread{std::bind(&PanTiltActionServer::executeLoop, this, goal_handle)}.detach();
}

  // ---- Control loop: ramps position while goal is active, self-stops via watchdog ----

void PanTiltActionServer::executeLoop(
    const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle) {
    const auto goal = goal_handle->get_goal();
    const double pan_speed = std::clamp(static_cast<double>(goal->pan_speed), -1.0, 1.0);
    const double tilt_speed = std::clamp(static_cast<double>(goal->tilt_speed), -1.0, 1.0);

    auto feedback = std::make_shared<PanTilt::Feedback>();
    rclcpp::Rate loop_rate(20.0); // 20 Hz control loop
    const double dt = 1.0 / 20.0;

    {
        std::lock_guard<std::mutex> lock(action_mutex);
        this->last_goal_time = this->now();
    }

    while (rclcpp::ok()) {
        if (goal_handle->is_canceling()) {
            auto result = std::make_shared<PanTilt::Result>();
            {
                std::lock_guard<std::mutex> lock(action_mutex);
                result->final_pan_angle = servo_params_->m_pan_angle;
                result->final_tilt_angle = servo_params_->m_tilt_angle;
            }
            result->stop_reason = "canceled";
            goal_handle->canceled(result);
            return;
        }

      // If this goal handle is no longer the active one, it's been preempted -
      // handleAccepted() already aborted it, so just exit quietly.
        {
            std::lock_guard<std::mutex> lock(action_mutex);
            if (this->active_goal != goal_handle) {
                return;
            }
        }

      // Watchdog: if the client stopped refreshing this goal (no new goal sent
      // recently, e.g. button released and no explicit cancel arrived), stop.
        double since_last_goal;
        {
            std::lock_guard<std::mutex> lock(action_mutex);
            since_last_goal = (this->now() - this->last_goal_time).seconds();
        }
        if (since_last_goal > servo_params_->m_watchdog_timeout) {
            auto result = std::make_shared<PanTilt::Result>();
            {
                std::lock_guard<std::mutex> lock(action_mutex);
                result->final_pan_angle = servo_params_->m_pan_angle;
                result->final_tilt_angle = servo_params_->m_tilt_angle;
            }
            result->stop_reason = "watchdog_timeout";
            goal_handle->succeed(result);
            RCLCPP_INFO(this->get_logger(), "watchdog timeout - stopping motor");
            return;
        }

      // ---- Ramp position and write to hardware ----
        {
            std::lock_guard<std::mutex> lock(action_mutex);
            servo_params_->m_pan_angle = std::clamp(servo_params_->m_pan_angle + pan_speed *
        servo_params_->m_max_deg_per_sec * dt, servo_params_->m_pan_min, servo_params_->m_pan_max);
            servo_params_->m_tilt_angle = std::clamp(servo_params_->m_tilt_angle + tilt_speed *
        servo_params_->m_max_deg_per_sec * dt, servo_params_->m_tilt_min,
        servo_params_->m_tilt_max);
            this->writeServoPwm(servo_params_->m_pan_angle, servo_params_->m_tilt_angle);

            feedback->current_pan_angle = servo_params_->m_pan_angle;
            feedback->current_tilt_angle = servo_params_->m_tilt_angle;
        }
        goal_handle->publish_feedback(feedback);

        loop_rate.sleep();
    }
}

  // ---- Hardware write - replace with your existing PWM logic ----
void PanTiltActionServer::writeServoPwm(double pan_deg, double tilt_deg) {
    // TODO: plug in your existing PWM write calls here, e.g.:
    // pan_pwm_.setAngle(pan_deg);
    // tilt_pwm_.setAngle(tilt_deg);
    RCLCPP_DEBUG(this->get_logger(), "pwm write pan=%.1f tilt=%.1f", pan_deg, tilt_deg);
}