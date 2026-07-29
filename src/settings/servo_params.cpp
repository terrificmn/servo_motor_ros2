#include "servo_motor_ros2/settings/servo_params.hpp"

ServoParams::ServoParams() : Node("servo_params_node") {
    RCLCPP_INFO(this->get_logger(), "servoParams init");

    this->declare_parameter<int>("vertical_init_pwm_value", 0);
    this->declare_parameter<int>("horizontal_init_pwm_value", 0);

    this->vertical_init_pwm_value = this->get_parameter("vertical_init_pwm_value").as_int();
    this->horizontal_init_pwm_value = this->get_parameter("horizontal_init_pwm_value").as_int();

    m_sc.info("vertical_init_pwm_value:", this->vertical_init_pwm_value);
    m_sc.info("horizontal_init_pwm_value:", this->horizontal_init_pwm_value);

    /// FYI: parameter callback 미정
}