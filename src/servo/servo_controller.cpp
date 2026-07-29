#include "servo_motor_ros2/servo/servo_controller.hpp"

ServoController::ServoController() : Node("servo_controller_node"), servoGpioHorizontal(0), servoGpioVertical(1) {
    RCLCPP_INFO(this->get_logger(), "servo_controller_node init");

    this->sub_servo_controll = this->create_subscription<std_msgs::msg::Int16MultiArray>(
                                    "servo_control", 1,
                                    std::bind(&ServoController::servoControlCb, this,
                                    std::placeholders::_1));

    this->sub_cam_status = this->create_subscription<std_msgs::msg::Int16>(
                                    "camera_status", 1,
                                    std::bind(&ServoController::cameraStatusCb, this,
                                    std::placeholders::_1));

}


void ServoController::servoControlCb(const std_msgs::msg::Int16MultiArray& msg) {
    int size = msg.data.size();
    // index 0 의 value 로 type 확인
    int type = msg.data[0];
    int direction = msg.data[1];
    bool result = false;
    
    m_sc.info("array size:", size);
    m_sc.info("servo_msg first index- type:", type);
    
    if(size > 2) {
        m_sc.error("size exceded - size:", size);
        return;
    }

    if(type == MotorPos::UP_N_DOWN) {
        // instance 1
        // ROS_INFO("UP_N_DOWN... received data... : %d", direction);
        result = this->servoGpioVertical.adjustPwmValue(direction);
        if(result) {
            this->servoGpioVertical.moveServo();
        }

    } else if(type == MotorPos::SIDE_TO_SIDE) {
        // instance 2
        // ROS_INFO("SIDE_TO_SIDE... received data... : %d", direction);
        result = this->servoGpioHorizontal.adjustPwmValue(direction);
        if(result) {
            this->servoGpioHorizontal.moveServo();
        }

    } else if(type == MotorPos::RESET) {
        result = this->servoGpioHorizontal.adjustPwmValue(direction); //편의상 하나의 instance(모터)만 체크
        bool result_vertical = this->servoGpioVertical.adjustPwmValue(direction);
        if(result && result_vertical) {
            this->servoGpioHorizontal.moveServo();
            this->servoGpioVertical.moveServo();
        }

    } else {
        RCLCPP_ERROR(this->get_logger(), "type -", type, "Not allowed.");
    }
    // result false는 수행하는 것 없음    
}

void ServoController::cameraStatusCb(const std_msgs::msg::Int16& cam_msg) {
    ///?????
    
    if(cam_msg.data == 0) { // stopped
        this->servoGpioHorizontal.setLastPwmValue();
        this->servoGpioHorizontal.directSetValue(100);
        this->servoGpioHorizontal.moveServo();
        m_sc.warnDev("camera turn to the right");

    } else if(cam_msg.data == 1) { //start
        this->servoGpioHorizontal.directSetValue(this->servoGpioHorizontal.getLastPwmValue()); //get default if it's frist time
        this->servoGpioHorizontal.moveServo();
        m_sc.warnDev("camera moved to the default/last position");
    }
}