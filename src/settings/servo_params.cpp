#include "servo_motor_ros2/settings/servo_params.hpp"

ServoParams::ServoParams(rclcpp::Node & node) : node_(node) {
    RCLCPP_INFO(node_.get_logger(), "servoParams init");

    ///TODO: servo 파라미터 적용하기
    node_.declare_parameter<int>("vertical_init_pwm_value", 0);
    node_.declare_parameter<int>("horizontal_init_pwm_value", 0);

    this->vertical_init_pwm_value = node_.get_parameter("vertical_init_pwm_value").as_int();
    this->horizontal_init_pwm_value = node_.get_parameter("horizontal_init_pwm_value").as_int();

    m_sc.info("vertical_init_pwm_value:", this->vertical_init_pwm_value);
    m_sc.info("horizontal_init_pwm_value:", this->horizontal_init_pwm_value);

    node_.declare_parameter<double>("pan_min_deg", -90.0);
    node_.declare_parameter<double>("pan_max_deg", 90.0);
    node_.declare_parameter<double>("tilt_min_deg", -45.0);
    node_.declare_parameter<double>("tilt_max_deg", 45.0);
    node_.declare_parameter<double>("max_deg_per_sec", 60.0);   // how fast it ramps
    node_.declare_parameter<double>("watchdog_timeout_sec", 0.5); // stop if goal not refreshed

    m_pan_min = node_.get_parameter("pan_min_deg").as_double();
    m_pan_max = node_.get_parameter("pan_max_deg").as_double();
    m_tilt_min = node_.get_parameter("tilt_min_deg").as_double();
    m_tilt_max = node_.get_parameter("tilt_max_deg").as_double();
    m_max_deg_per_sec = node_.get_parameter("max_deg_per_sec").as_double();
    m_watchdog_timeout = node_.get_parameter("watchdog_timeout_sec").as_double();

    m_sc.info("pan_min:", m_pan_min, "pan_max:", m_pan_max,
              "tilt_min:", m_tilt_min, "tilt_max:", m_tilt_max,
              "max_deg_per_sec:", m_max_deg_per_sec,
              "watchdog_timeout_sec:", m_watchdog_timeout);
}
