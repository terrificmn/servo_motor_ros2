#include "servo_motor_ros2/settings/servo_params.hpp"

ServoParams::ServoParams() : Node("servo_params_node") {
    RCLCPP_INFO(this->get_logger(), "servoParams init");

    ///TODO: servo 파라미터 적용하기
    this->declare_parameter<int>("vertical_init_pwm_value", 0);
    this->declare_parameter<int>("horizontal_init_pwm_value", 0);

    this->vertical_init_pwm_value = this->get_parameter("vertical_init_pwm_value").as_int();
    this->horizontal_init_pwm_value = this->get_parameter("horizontal_init_pwm_value").as_int();

    m_sc.info("vertical_init_pwm_value:", this->vertical_init_pwm_value);
    m_sc.info("horizontal_init_pwm_value:", this->horizontal_init_pwm_value);

    /// FYI: TODO: parameter callback 최근 패키지 참고


    ///TODO: action 파라미터 적용하기
    this->declare_parameter<double>("pan_min_deg", -90.0);
    this->declare_parameter<double>("pan_max_deg", 90.0);
    this->declare_parameter<double>("tilt_min_deg", -45.0);
    this->declare_parameter<double>("tilt_max_deg", 45.0);
    this->declare_parameter<double>("max_deg_per_sec", 60.0);   // how fast it ramps
    this->declare_parameter<double>("watchdog_timeout_sec", 0.5); // stop if goal not refreshed

    /// TODO: member variable or struct
    // pan_min_ = this->get_parameter("pan_min_deg").as_double();
    // pan_max_ = this->get_parameter("pan_max_deg").as_double();
    // tilt_min_ = this->get_parameter("tilt_min_deg").as_double();
    // tilt_max_ = this->get_parameter("tilt_max_deg").as_double();
    // max_deg_per_sec_ = this->get_parameter("max_deg_per_sec").as_double();
    // watchdog_timeout_ = this->get_parameter("watchdog_timeout_sec").as_double();

    
}