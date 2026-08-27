#ifndef SERVO_CONTROLLER_HPP
#define SERVO_CONTROLLER_HPP

#include <rclcpp/rclcpp.hpp>
#include <std_msgs/msg/int16.hpp>
#include <std_msgs/msg/int16_multi_array.hpp>
#include <std_cout/std_cout.hpp>

#include "servo_motor_ros2/servo/servo_gpio.hpp"

class ServoController : public rclcpp::Node {
public:
    ServoController();
    void servoControlCb(const std_msgs::msg::Int16MultiArray & msg);
    void cameraStatusCb(const std_msgs::msg::Int16 & cma_msg);

private:
    rclcpp::Subscription<std_msgs::msg::Int16MultiArray>::SharedPtr sub_servo_controll;
    rclcpp::Subscription<std_msgs::msg::Int16>::SharedPtr sub_cam_status;

    ServoGpio servoGpioHorizontal;
    ServoGpio servoGpioVertical;

    StdCout m_sc;
};

#endif // SERVO_CONTROLLER_HPP
