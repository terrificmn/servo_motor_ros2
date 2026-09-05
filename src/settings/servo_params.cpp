#include "servo_motor_ros2/settings/servo_params.hpp"

ServoParams::ServoParams(rclcpp::Node & node) : node_(node) {
    RCLCPP_INFO(node_.get_logger(), "servoParams init");

    node_.declare_parameter<int>("vertical_init_pwm_value", 0);
    node_.declare_parameter<int>("horizontal_init_pwm_value", 0);
    node_.declare_parameter<int>("pwm_min", 0);
    node_.declare_parameter<int>("pwm_max", 0);

    node_.declare_parameter<double>("pan_min_deg", -90.0);
    node_.declare_parameter<double>("pan_max_deg", 90.0);
    node_.declare_parameter<double>("tilt_min_deg", -45.0);
    node_.declare_parameter<double>("tilt_max_deg", 45.0);
    node_.declare_parameter<double>("max_deg_per_sec", 60.0);   // how fast it ramps
    node_.declare_parameter<double>("watchdog_timeout_sec", 0.5); // stop if goal not refreshed

    m_vertical_init_pwm_value = node_.get_parameter("vertical_init_pwm_value").as_int();
    m_horizontal_init_pwm_value = node_.get_parameter("horizontal_init_pwm_value").as_int();
    ///default check
    if(m_vertical_init_pwm_value < 90 || m_vertical_init_pwm_value > 660) {
        m_vertical_init_pwm_value = 330;
        m_sc.warn("m_vertical_init_pwm_value has been changed to the default: 330");
    }
    if(m_horizontal_init_pwm_value < 90 || m_horizontal_init_pwm_value > 660) {
        m_horizontal_init_pwm_value = 330;
        m_sc.warn("m_horizontal_init_pwm_value has been changed to the default: 330");
    }
    
    m_pwm_min = node_.get_parameter("pwm_min").as_int();
    m_pwm_max = node_.get_parameter("pwm_max").as_int();
    m_pan_min = node_.get_parameter("pan_min_deg").as_double();
    m_pan_max = node_.get_parameter("pan_max_deg").as_double();
    m_tilt_min = node_.get_parameter("tilt_min_deg").as_double();
    m_tilt_max = node_.get_parameter("tilt_max_deg").as_double();
    m_max_deg_per_sec = node_.get_parameter("max_deg_per_sec").as_double();
    m_watchdog_timeout = node_.get_parameter("watchdog_timeout_sec").as_double();

    m_sc.info(" vertical_init_pwm_value:", m_vertical_init_pwm_value, "\n",
                "horizontal_init_pwm_value:", m_horizontal_init_pwm_value, "\n",
                "pwm_min:", m_pwm_min, ", pwm_max:", m_pwm_max, "\n",
                "pan_min:", m_pan_min, ", pan_max:", m_pan_max, "\n",
                "tilt_min:", m_tilt_min, ", tilt_max:", m_tilt_max, "\n",
                "max_deg_per_sec:", m_max_deg_per_sec, "\n",
                "watchdog_timeout_sec:", m_watchdog_timeout);
}
