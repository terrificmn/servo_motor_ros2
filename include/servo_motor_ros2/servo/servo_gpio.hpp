#ifndef SERVO_GPIO_HPP
#define SERVO_GPIO_HPP

// Only include the actual header if we are NOT simulating on PC
#ifndef SIMULATE_HARDWARE
  #include <wiringPi.h>
#endif

#include <std_cout/std_cout.hpp>

enum MotorPos {
    RESET=-1, UP_N_DOWN, SIDE_TO_SIDE
};

enum Movement {
    SUBSTRACT_MOVEMENT=-1, RESET_MOVEMENT=0, ADD_MOVEMENT
};


class ServoGpio {
public:
    ServoGpio(int which_motor_);
    ~ServoGpio();

    bool adjustPwmValue(int direction, const int& pwm_min_value, const int& pwm_max_value);
    void directSetValue(int value_);
    void setLastPwmValue();
    int getLastPwmValue();
    bool moveServo();

protected:
    int last_pwm_value = 330; //default

private:
    int m_which_motor;

    const int SERVO_SIDE_TO_SIDE_PIN = 146;   /// pin 32
    const int SERVO_UPDONW_PIN = 150; // pin 33  150
    const int ONE_MOVEMENT = 20;
    int pwm_value = 330;
    int servo_pin_this;

    StdCout m_sc;

};

#endif //SERVO_GPIO_HPP
