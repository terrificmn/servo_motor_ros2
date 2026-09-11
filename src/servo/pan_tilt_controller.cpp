#include "servo_motor_ros2/servo/pan_tilt_controller.hpp"
#include <cmath>

PanTiltController::PanTiltController(): Node("pan_tilt_controller"),
                                        servoGpioHorizontal(0),
                                        servoGpioVertical(1) {
    //
    RCLCPP_INFO(this->get_logger(), "pan_tilt_controller init");

    // ServoParams owns pan/tilt limits and state (moved from PanTiltActionServer)
    servo_params_ = std::make_unique<ServoParams>(*this);

    // Initialize hardware to params (consistent with original ServoParams intent)
    if (servo_params_->m_horizontal_init_pwm_value != 0) {
        /// move init postion
        servoGpioHorizontal.directSetValue(servo_params_->m_horizontal_init_pwm_value);
        servoGpioHorizontal.moveServo();
        m_sc.info("pwmWrite:", servo_params_->m_horizontal_init_pwm_value, "for the first time.");
    }
    if (servo_params_->m_vertical_init_pwm_value != 0) {
        /// move init postion
        servoGpioVertical.directSetValue(servo_params_->m_vertical_init_pwm_value);
        servoGpioVertical.moveServo();
        m_sc.info("pwmWrite:", servo_params_->m_vertical_init_pwm_value, "for the first time.");
    }

    // Callback groups for MultiThreadedExecutor: isolate subs vs action
    cbg_subs_ = this->create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);
    cbg_action_ = this->create_callback_group(rclcpp::CallbackGroupType::MutuallyExclusive);

    rclcpp::SubscriptionOptions sub_opts;
    sub_opts.callback_group = cbg_subs_;

    this->sub_servo_controll = this->create_subscription<std_msgs::msg::Int16MultiArray>(
        "servo_control", 1,
        std::bind(&PanTiltController::servoControlCb, this, std::placeholders::_1),
        sub_opts);

    this->sub_cam_status = this->create_subscription<std_msgs::msg::Int16>(
        "camera_status", 1,
        std::bind(&PanTiltController::cameraStatusCb, this, std::placeholders::_1),
        sub_opts);

    // Publisher to signal camera node (REQUEST_TO_STOP=0, REQUEST_TO_START=1, NOW_IN_CONTROLL=2)
    // Topic name `camera_trigger` matches pub_cam_trigger intent; change to `camera_status`
    // if camera_pub_cpp_ros2 subscribes there instead.
    this->pub_cam_trigger = this->create_publisher<std_msgs::msg::Int16>("camera_trigger", 10);

    // Note: rclcpp_action::create_server group param isolates action callbacks from subs
    action_server_ = rclcpp_action::create_server<PanTilt>(
        this,
        "pan_tilt",
        std::bind(&PanTiltController::handleGoal, this, std::placeholders::_1,
    std::placeholders::_2),
        std::bind(&PanTiltController::handleCancel, this, std::placeholders::_1),
        std::bind(&PanTiltController::handleAccepted, this, std::placeholders::_1),
        rcl_action_server_get_default_options(),
        cbg_action_);

    RCLCPP_INFO(this->get_logger(), "pan_tilt action server ready (merged controller)");
}

// ---- Action callbacks (from pan_tilt_action_server.cpp) ----

rclcpp_action::GoalResponse PanTiltController::handleGoal(const rclcpp_action::GoalUUID &,
                                                            std::shared_ptr<const PanTilt::Goal> goal) {
    // Just sanity-clamp speeds; always accept - new goals are meant to preempt old ones
    (void)goal;
    return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
}

rclcpp_action::CancelResponse PanTiltController::handleCancel(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>>) {
    return rclcpp_action::CancelResponse::ACCEPT;
}

void PanTiltController::handleAccepted(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle) {
    {
        std::lock_guard<std::mutex> lock(action_mutex_);
        // A new goal arriving means the old one is superseded (preempted).
        // rclcpp_action does NOT auto-abort the previous goal for you - do it explicitly.
        if (this->active_goal_ && this->active_goal_->is_active()) {
            auto result = std::make_shared<PanTilt::Result>();
            result->final_pan_angle = servo_params_->m_pan_angle;
            result->final_tilt_angle = servo_params_->m_tilt_angle;
            result->stop_reason = "preempted";
            this->active_goal_->abort(result);
        }

        this->active_goal_ = goal_handle;
        this->last_goal_time_ = this->now();
    } // release action_mutex_ before publishing to avoid holding lock during RMW

    // Publish NOW_IN_CONTROLL (2) to camera node when action is accepted.
    // Publisher is thread-safe; guard against nullptr if initialization failed.
    if(this->pub_cam_trigger) {
        std_msgs::msg::Int16 msg;
        ///FYI: REQUEST_TO_STOP=0, REQUEST_TO_START=1, NOW_IN_CONTROLL=2 defined in the camera_pub_cpp_ros2 node
        ///FYI: Here only publishing to request NOW_IN_CONTROLL for camera Not servo motor.
        ///currently, there is no feedback for the camera. camera_status is separately treated.
        /// There is a cameraStatusCb function which is almost not used. This node does nothing with camera status.
        msg.data = 2;
        this->pub_cam_trigger->publish(msg);
        RCLCPP_INFO(this->get_logger(), "published camera_trigger NOW_IN_CONTROLL (2) on goal accepted");
    } else {
        RCLCPP_ERROR(this->get_logger(), "pub_cam_trigger is null - publisher not initialized, cannot publish NOW_IN_CONTROLL");
    }

    // Kick off (or restart) the control loop thread for this goal
    std::thread{std::bind(&PanTiltController::executeLoop, this, goal_handle)}.detach();
}

// ---- Control loop: ramps position while goal is active, self-stops via watchdog ----
void PanTiltController::executeLoop(const std::shared_ptr<rclcpp_action::ServerGoalHandle<PanTilt>> goal_handle) {
    const auto goal = goal_handle->get_goal();
    const double pan_speed = std::clamp(static_cast<double>(goal->pan_speed), -1.0, 1.0);
    const double tilt_speed = std::clamp(static_cast<double>(goal->tilt_speed), -1.0, 1.0);

    auto feedback = std::make_shared<PanTilt::Feedback>();
    rclcpp::Rate loop_rate(20.0); // 20 Hz control loop
    const double dt = 1.0 / 20.0;

    {
        std::lock_guard<std::mutex> lock(action_mutex_);
        this->last_goal_time_ = this->now();
    }

    while (rclcpp::ok()) {
        if (goal_handle->is_canceling()) {
            auto result = std::make_shared<PanTilt::Result>();
            {
                std::lock_guard<std::mutex> lock(action_mutex_);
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
            std::lock_guard<std::mutex> lock(action_mutex_);
            if (this->active_goal_ != goal_handle) {
                return;
            }
        }

        // Watchdog: if the client stopped refreshing this goal (no new goal sent
        // recently, e.g. button released and no explicit cancel arrived), stop.
        double since_last_goal;
        {
            std::lock_guard<std::mutex> lock(action_mutex_);
            since_last_goal = (this->now() - this->last_goal_time_).seconds();
        }
        if (since_last_goal > servo_params_->m_watchdog_timeout) {
            auto result = std::make_shared<PanTilt::Result>();
            {
                std::lock_guard<std::mutex> lock(action_mutex_);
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
            std::lock_guard<std::mutex> lock(action_mutex_);
            servo_params_->m_pan_angle = std::clamp(
                servo_params_->m_pan_angle + pan_speed * servo_params_->m_max_deg_per_sec * dt,
                servo_params_->m_pan_min, servo_params_->m_pan_max);
            servo_params_->m_tilt_angle = std::clamp(
                servo_params_->m_tilt_angle + tilt_speed * servo_params_->m_max_deg_per_sec * dt,
                servo_params_->m_tilt_min, servo_params_->m_tilt_max);
            this->writeServoPwm(servo_params_->m_pan_angle, servo_params_->m_tilt_angle);

            feedback->current_pan_angle = servo_params_->m_pan_angle;
            feedback->current_tilt_angle = servo_params_->m_tilt_angle;
        }
        goal_handle->publish_feedback(feedback);

        loop_rate.sleep();
    }
}

int PanTiltController::angleToPwm(double angle_deg, double min_deg, double max_deg) {
    // Linear map angle [min_deg, max_deg] -> PWM [90, 660] (see servo_gpio.hpp:41-42)
    // Clamp input, then interpolate. Center 330 corresponds to 0 deg when range symmetric.
    int PWM_MIN = this->servo_params_->m_pwm_min;
    int PWM_MAX = this->servo_params_->m_pwm_max;
    
    if (max_deg <= min_deg) {
        return (PWM_MIN + PWM_MAX) / 2;
    }
    double ratio = (angle_deg - min_deg) / (max_deg - min_deg);
    ratio = std::clamp(ratio, 0.0, 1.0);
    return static_cast<int>(std::round(PWM_MIN + ratio * (PWM_MAX - PWM_MIN)));
}

// ---- Hardware write ----

void PanTiltController::writeServoPwm(double pan_deg, double tilt_deg) {
    // Map degrees to PWM and delegate to ServoGpio (protect against concurrent legacy callbacks)
    std::lock_guard<std::mutex> lock(servo_mutex_);
    int pan_pwm = angleToPwm(pan_deg, servo_params_->m_pan_min, servo_params_->m_pan_max);
    int tilt_pwm = angleToPwm(tilt_deg, servo_params_->m_tilt_min, servo_params_->m_tilt_max);

    servoGpioHorizontal.directSetValue(pan_pwm);
    servoGpioHorizontal.moveServo();

    servoGpioVertical.directSetValue(tilt_pwm);
    servoGpioVertical.moveServo();

    RCLCPP_DEBUG(this->get_logger(), "pwm write pan=%.1f tilt=%.1f -> pwm %d %d", pan_deg, tilt_deg,
    pan_pwm, tilt_pwm);
}

// ---- Legacy controller callbacks — pasted from ServoController including comments ----

void PanTiltController::servoControlCb(const std_msgs::msg::Int16MultiArray & msg) {
    int size = msg.data.size();
    // index 0 의 value 로 type 확인
    int type = msg.data[0];
    int direction = msg.data[1];
    bool result = false;
    const int& pwm_min = this->servo_params_->m_pwm_min;
    const int& pwm_max = this->servo_params_->m_pwm_max;

    // m_sc.info("array size:", size);
    m_sc.info("servo_msg first index- type:", type);

    if(size > 2) {
        m_sc.error("size exceded - size:", size);
        return;
    }

    if(type == MotorPos::UP_N_DOWN) {
        // instance 1
        m_sc.info("UP_N_DOWN... received data...", direction);
        {
            std::lock_guard<std::mutex> lock(servo_mutex_);
            result = this->servoGpioVertical.adjustPwmValue(direction, pwm_min, pwm_max);
            if(result) {
                this->servoGpioVertical.moveServo();
            }
        }

    } else if(type == MotorPos::SIDE_TO_SIDE) {
        // instance 2
        m_sc.info("SIDE_TO_SIDE... received data...", direction);
        {
            std::lock_guard<std::mutex> lock(servo_mutex_);
            result = this->servoGpioHorizontal.adjustPwmValue(direction, pwm_min, pwm_max);
            if(result) {
                this->servoGpioHorizontal.moveServo();
            }
        }

    } else if(type == MotorPos::RESET) {
        std::lock_guard<std::mutex> lock(servo_mutex_);
        result = this->servoGpioHorizontal.adjustPwmValue(direction, pwm_min, pwm_max); //편의상 하나의 instance(모터)만 체크
        bool result_vertical = this->servoGpioVertical.adjustPwmValue(direction, pwm_min, pwm_max);
        if(result && result_vertical) {
            this->servoGpioHorizontal.moveServo();
            this->servoGpioVertical.moveServo();
        }

    } else {
        RCLCPP_ERROR(this->get_logger(), "type %d Not allowed.", type);
    }
    // result false는 수행하는 것 없음
}

void PanTiltController::cameraStatusCb(const std_msgs::msg::Int16 & cam_msg) {
    ///FYI: Here, just print some logs. Camera status will be used and monitored by web.
    if(cam_msg.data == 0) { // stopped or timeout
        //// this->servoGpioHorizontal.setLastPwmValue();
        //// this->servoGpioHorizontal.directSetValue(100);
        //// this->servoGpioHorizontal.moveServo();
        // m_sc.info("camera status: (0) stopped");
        if(this->camera_off_flag.exchange(true) == false) {
            this->writeServoPwm(-90.0, 0.0);
            this->camera_on_flag = false;
            m_sc.good("camera stopped. now it's moved to the last position:");
        }

    } else if(cam_msg.data == 1) { //start (active)
        //// this->servoGpioHorizontal.directSetValue(this->servoGpioHorizontal.getLastPwmValue()); //get default if it's frist time
        //// this->servoGpioHorizontal.moveServo();
        //// m_sc.warnDev("camera moved to the default/last position");
        // m_sc.info("camera status: (1) received a start-call");
        if(this->camera_on_flag.exchange(true) == false) {
            this->writeServoPwm(0.0, 0.0);
            this->camera_off_flag = false;
            m_sc.good("camera started. Now it's moved to the start position:");
        }
    
    } else if(cam_msg.data == 2) { //running
        // this->servoGpioHorizontal.directSetValue(this->servoGpioHorizontal.getLastPwmValue()); //get default if it's frist time
        // this->servoGpioHorizontal.moveServo();
        // m_sc.warnDev("camera moved to the default/last position");
        // m_sc.info("camera status: (2) running.");
    
    } else if(cam_msg.data == 3) { //inactive
        // m_sc.info("camera status: (3) inactive.");
    } else {
        m_sc.info("camera status: unknown status.");
    }
}
