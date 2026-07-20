#include <Arduino.h>
#include <ps5Controller.h>
#include <protocol.h>
#include <relay.h>
#include <PS5Input.h>

#include "config_esp32.h"

PS5Input joyInput(MAC_PS5_WHITE);

struct CmdVel {
    float valX = 0.000;
    float valY = 0.000;
    float valW = 0.000;
};

CmdVel velocity;

const int ARM_SP_N = 255;
const int ARM_SP_SL = 120;
const int ARM_SP_VSL = 80;

const int BOX_SP_N = 255;
const int BOX_SP_SL = 120;
const int BOX_SP_VSL = 80;

const int LIFT_SP_N = 255;
const int LIFT_SP_SL = 120;
const int LIFT_SP_VSL = 80;

const float wheel_SP_N = 1.000;
const float wheel_SP_SL = 0.600;
const float wheel_SP_VSL = 0.300;

int16_t master_lift_pwm = 0;
int16_t master_arm_pwm = 0;
int16_t master_box_pwm = 0;

Relay relay1(Relay1);
Relay relay2(Relay2);
Relay relay3(Relay3);
Relay relay4(Relay4);
Relay relay5(Relay5);
Relay relay6(Relay6);

HardwareSerial WheelSerial(1);
HardwareSerial ArmSerial(2);

unsigned long prev_wheel_send_time = 0;

void updateControl(){
    if (ps5.isConnected()){
        int arm_speed;
        int box_speed;
        int lift_speed;
        float wheel_speed;

        if (ps5.L2()) {
            wheel_speed = wheel_SP_VSL;
            arm_speed = ARM_SP_VSL;
            box_speed = BOX_SP_VSL;
            lift_speed = LIFT_SP_VSL;
        } else if (ps5.R2()) {
            wheel_speed = wheel_SP_SL;
            arm_speed = ARM_SP_SL;
            box_speed = BOX_SP_SL;
            lift_speed = LIFT_SP_SL;
        } else {
            wheel_speed = wheel_SP_N;
            arm_speed = ARM_SP_N;
            box_speed = BOX_SP_N;
            lift_speed = LIFT_SP_N;
        }

        float x = 0.000;
        float y = 0.000;
        float w = 0.000;

        if (ps5.Up())    x += wheel_speed;
        if (ps5.Down())  x -= wheel_speed;
        if (ps5.Right()) y += wheel_speed;
        if (ps5.Left())  y -= wheel_speed;

        if (ps5.R1()) w += wheel_speed;
        if (ps5.L1()) w -= wheel_speed;

        velocity.valX = x;
        velocity.valY = y;
        velocity.valW = w;

        int left_y = ps5.LStickY();
        int right_y = ps5.RStickY();
        bool is_touchpad_pressed = ps5.Touchpad();

        if (abs(left_y) < 15) left_y = 0;
        if (abs(right_y) < 15) right_y = 0;

        master_arm_pwm = map(left_y, -128, 127, -arm_speed, arm_speed);

        if (is_touchpad_pressed) {
            master_lift_pwm = map(right_y, -128, 127, -lift_speed, lift_speed);
            master_box_pwm = 0; 
        } else {
            master_box_pwm = map(right_y, -128, 127, -box_speed, box_speed);
            master_lift_pwm = 0;
        }
        
    } else {
        velocity.valX = 0; velocity.valY = 0; velocity.valW = 0;
        master_lift_pwm = 0; master_arm_pwm = 0; master_box_pwm = 0;
    }
}
void digitalControl(){
    if (!ps5.isConnected()) return;
    if (joyInput.wasPressed(PS5Input::Cross)) {
        relay1.toggle();
    } 
    if (joyInput.isPressed(PS5Input::Square)) {
        relay2.write(0);
    } else {
        relay2.write(1);
    }
    if (joyInput.wasPressed(PS5Input::Circle)) {
        relay3.toggle();
    }
    if (joyInput.wasPressed(PS5Input::Triangle)) {
        relay4.toggle();
    }
    if (joyInput.wasPressed(PS5Input::Options)) {
        relay5.toggle();
    }
    if (joyInput.wasPressed(PS5Input::Share)) {
        relay6.toggle();
    }
}

void setup(){
    Serial.begin(115200);
    joyInput.begin();

    WheelSerial.begin(WHEEL_UART_BAUD, SERIAL_8N1, WHEEL_UART_RX, WHEEL_UART_TX);
    ArmSerial.begin(ARM_UART_BAUD, SERIAL_8N1, ARM_UART_RX, ARM_UART_TX);
}

void loop() {
    unsigned long now = millis();
    if ((now - prev_wheel_send_time) >= (1000 / COMMAND_RATE)) {
        prev_wheel_send_time = now;

        joyInput.update();

        updateControl();
        sendWheelCommand(WheelSerial, velocity.valX, velocity.valY, velocity.valW);
        sendArmCommand(ArmSerial, master_lift_pwm, master_arm_pwm, master_box_pwm, 0);
        digitalControl();
    }
}
