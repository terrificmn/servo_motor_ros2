#include <rclcpp/rclcpp.hpp>
#include <std_cout/std_cout.hpp>
#include "servo_motor_ros2/servo/pan_tilt_controller.hpp"

int main(int argc, char *argv[]) {
    rclcpp::init(argc, argv);

    StdCout sc_test;
    sc_test.good("Hello!");

    auto controller = std::make_shared<PanTiltController>();

    // MultiThreadedExecutor so action server (rclcpp_action) and legacy
    // subscriptions (servo_control, camera_status) run concurrently.
    // PanTiltController uses MutuallyExclusive callback groups + detached
    // executeLoop thread; spinner threads prevent head-of-line blocking
    // especially with ServoGpio::moveServo() delay on real hardware.
    rclcpp::executors::MultiThreadedExecutor exec;
    exec.add_node(controller);
    exec.spin();

    rclcpp::shutdown();
    return 0;
}
