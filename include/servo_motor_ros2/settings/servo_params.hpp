#ifndef SERVO_PARAMS_HPP
#define SERVO_PARAMS_HPP

#include <rclcpp/rclcpp.hpp>
#include <std_cout/std_cout.hpp>
#include "servo_motor_ros2/servo/servo_controller.hpp"

class ServoParams {
public:
    ServoParams(std::shared_ptr<ServoController> servoControllerNode);


public:
    int vertical_init_pwm_value;
    int horizontal_init_pwm_value;

private:
    StdCout m_sc;
};

#endif