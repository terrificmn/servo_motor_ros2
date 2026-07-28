#include "servo_motor_ros2/servo/servo_controller.hpp"

ServoController::ServoController() : Node("servo_controller_node"), servoGpioHorizontal(0), servoGpioVertical(1) {
    RCLCPP_INFO(this->get_logger(), "servo_controller_node init");

    this->sub_servo_controll = this->create_subscription<std_msgs::msg::Int16>(
                                    "servo_control", 1,
                                    std::bind(&ServoController::servoControlCb, this,
                                    std::placeholders::_1));

    this->sub_cam_status = this->create_subscription<std_msgs::msg::Int16>(
                                    "camera_status", 1,
                                    std::bind(&ServoController::cameraStatusCb, this,
                                    std::placeholders::_1));

}


void ServoController::servoControlCb(const std_msgs::msg::Int16& msg) {

}

void ServoController::cameraStatusCb(const std_msgs::msg::Int16& msg) {

}