#include <rclcpp/rclcpp.hpp>
#include <std_cout/std_cout.hpp>
#include "servo_motor_ros2/servo/servo_controller.hpp"

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);

    StdCout sc_test;
    sc_test.good("Hello!");

    std::shared_ptr<ServoController> servoController = std::make_shared<ServoController>();
    // CameraParams cameraParams(cameraNode);

    rclcpp::spin(servoController);

    rclcpp::shutdown();
    return 0;
}

