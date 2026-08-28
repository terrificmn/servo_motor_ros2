cmake_minimum_required(VERSION 3.8)
project(servo_motor_ros2)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_action REQUIRED)
find_package(std_cout REQUIRED)
find_package(std_msgs REQUIRED)
find_package(pan_tilt_interfaces REQUIRED)

include_directories(
  include
)

add_executable(${PROJECT_NAME}_node
  src/main.cpp
  src/servo/pan_tilt_controller.cpp
  src/servo/servo_gpio.cpp
  src/settings/servo_params.cpp
)

ament_target_dependencies(${PROJECT_NAME}_node
  rclcpp
  rclcpp_action
  std_msgs
  pan_tilt_interfaces
  ament_index_cpp
)

# Check if we are compiling on the Single Board Computer (ARM) or PC (x86_64)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64")
  message(STATUS "Building on x86_64 PC: Mocking WiringPi hardware calls.")
  # Define a macro so your C++ code knows it is running on a PC
  target_compile_definitions(${PROJECT_NAME}_node PRIVATE SIMULATE_HARDWARE)

  target_include_directories(${PROJECT_NAME}_node PRIVATE
    ${STD_COUT_INCLUDE_DIR}
  )

  target_link_libraries(${PROJECT_NAME}_node
    rclcpp::rclcpp
    ${STD_COUT_LIBRARIES}
  )

else()

  find_path(WIRINGPI_INCLUDE_DIRS
    NAMES wiringPi.h
    # PATHS /usr/local/share/gpio_lib_c_rk3399
    PATHS /usr/local/include /usr/include
  )
  # set(WIRINGPI_LIBRARIES /usr/local/share/gpio_lib_c_rk3399/wiringPi.h)
  find_library(WIRINGPI_LIBRARIES NAMES wiringPi
    PATHS /usr/local/lib /usr/lib
  )
  target_include_directories(${PROJECT_NAME}_node PRIVATE
    ${STD_COUT_INCLUDE_DIR}
    ${WIRINGPI_INCLUDE_DIRS}
    # wiringPi
  )

  target_link_libraries(${PROJECT_NAME}_node
    rclcpp::rclcpp
    ${STD_COUT_LIBRARIES}
    # wiringPi
    ${WIRINGPI_LIBRARIES}
  )

endif()

install(TARGETS
  ${PROJECT_NAME}_node
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY params launch 
  DESTINATION share/${PROJECT_NAME}
)

# install(DIRECTORY include/
#   DESTINATION include/
# )


if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  # the following line skips the linter which checks for copyrights
  # comment the line when a copyright and license is added to all source files
  set(ament_cmake_copyright_FOUND TRUE)
  # the following line skips cpplint (only works in a git repo)
  # comment the line when this package is in a git repo and when
  # a copyright and license is added to all source files
  set(ament_cmake_cpplint_FOUND TRUE)
  # Use 4-space indent (repo local uncrustify.cfg) instead of default 2-space
  # ament_code_style_0_78.cfg: exclude default uncrustify and add custom one
  list(APPEND AMENT_LINT_AUTO_EXCLUDE ament_cmake_uncrustify)
  ament_lint_auto_find_test_dependencies()
  find_package(ament_cmake_uncrustify REQUIRED)
  ament_uncrustify(CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/uncrustify.cfg")
endif()

ament_package()
