#include <rclcpp/rclcpp.hpp>
#include <std_cout/std_cout.hpp>
#include "servo_motor_ros2/servo/servo_controller.hpp"
#include "servo_motor_ros2/settings/servo_params.hpp"

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);

    StdCout sc_test;
    sc_test.good("Hello!");

    ServoParams servoParams;
    std::shared_ptr<ServoController> servoController = std::make_shared<ServoController>();

    rclcpp::spin(servoController);

    rclcpp::shutdown();
    return 0;
}

