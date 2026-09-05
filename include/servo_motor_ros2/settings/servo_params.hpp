#ifndef SERVO_PARAMS_HPP
#define SERVO_PARAMS_HPP

#include <rclcpp/rclcpp.hpp>
#include <std_cout/std_cout.hpp>

class ServoParams {
public:
    explicit ServoParams(rclcpp::Node & node);

public:
    // servo init pwm (from original ServoParams)
    int m_vertical_init_pwm_value{0};
    int m_horizontal_init_pwm_value{0};
    int m_pwm_min{50};
    int m_pwm_max{600};

    double m_pan_angle{0.0};
    double m_tilt_angle{0.0};
    double m_pan_min{-90.0};
    double m_pan_max{90.0};
    double m_tilt_min{-45.0};
    double m_tilt_max{45.0};
    double m_max_deg_per_sec{60.0};
    double m_watchdog_timeout{0.5};


private:
    rclcpp::Node & node_;
    StdCout m_sc;
};

#endif
