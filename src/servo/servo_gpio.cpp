#include "servo_motor_ros2/servo/servo_gpio.hpp"

ServoGpio::ServoGpio(int which_motor_) : m_which_motor(which_motor_) {
#ifndef SIMULATE_HARDWARE
    int setup_res = wiringPiSetupGpio();
    if(setup_res == -1) m_sc.error("WiringPi setup failed");
#else
    m_sc.info("motor:", which_motor_, "simulating ServoGpio init");
#endif
}

ServoGpio::~ServoGpio() {}


bool ServoGpio::adjustPwmValue(int direction) {
    // make pwm_value by direction
    
    //reset
    if(direction == Movement::RESET_MOVEMENT) {
        this->pwm_value = this->MAX_LIMIT / 2;
        return true;
    }
    
    if(direction == Movement::SUBSTRACT_MOVEMENT ) {
        this->pwm_value -= this->ONE_MOVEMENT;
    } else if(direction == Movement::ADD_MOVEMENT) {
        this->pwm_value += this->ONE_MOVEMENT;
    } else if(direction == Movement::RESET_MOVEMENT) {
        this->pwm_value = MAX_LIMIT / 2;
    } else {
        // ROS_ERROR("Wrong value!");
        return false;
    }

    // limitation of mim / max
    if(this->pwm_value < this->MIN_LIMIT) {
        // ROS_ERROR("minimum limit has been reached!");
        this->pwm_value += ONE_MOVEMENT; // restore the data right before
        return false;
    } else if(this->pwm_value > this->MAX_LIMIT) {
        // ROS_ERROR("maximum limit has been reached!");
        this->pwm_value -= ONE_MOVEMENT;
        return false;
    }

    // ROS_WARN("pwm value is %d. Motor's direction is %d", this->pwm_value, direction);
    return true;
}

void ServoGpio::directSetValue(int value_) {
    this->pwm_value = value_;
}

void ServoGpio::setLastPwmValue() {
    this->last_pwm_value = this->pwm_value;
}

int ServoGpio::getLastPwmValue() {
    return this->last_pwm_value;
}

bool ServoGpio::moveServo() {

#ifndef SIMULATE_HARDWARE
    pwmWrite(this->servo_pin_this, this->pwm_value);
    // ROS_WARN("seleted pin number: %d, Real pwmWrite executed,,, pwm_value: %d", this->servo_pin_this, this->pwm_value);
    
    delay(500);

#else
    m_sc.info("simulating moveServo(), servo_pin_this:", this->servo_pin_this, "pwm_value:", this->pwm_value);
#endif

    return true;
}

