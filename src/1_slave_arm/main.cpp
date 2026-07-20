#include <Arduino.h>
#include <protocol.h>
#include <motor.h> 

#include "config_arm.h"

Motor motorBox(MotorBox_A, MotorBox_B);
Motor motorArm(MotorArm_A, MotorArm_B);
Motor motorLift(MotorLift_A, MotorLift_B);

ArmReceiver armReceiver;
unsigned long prev_command_time = 0;
#define ARM_CMD_TIMEOUT_MS 300 

void setup() {
    Serial.begin(115200); 
    Serial1.begin(115200); 

    pinMode(LimitSW_Box_Front, INPUT_PULLUP);
    pinMode(LimitSW_Box_Back, INPUT_PULLUP);
    pinMode(LimitSW_Arm_Front, INPUT_PULLUP);
    pinMode(LimitSW_Arm_Back, INPUT_PULLUP);
    pinMode(LimitSW_Lift_Up, INPUT_PULLUP);
    pinMode(LimitSW_Lift_Down, INPUT_PULLUP);

    motorBox.run(0);
    motorArm.run(0);
    motorLift.run(0);
}

void ArmControl() {
    int16_t req_lift_pwm = armReceiver.lastCommand.lift_pwm;
    int16_t req_arm_pwm  = armReceiver.lastCommand.arm_pwm;
    int16_t req_box_pwm  = armReceiver.lastCommand.box_pwm;
    uint16_t buttons     = armReceiver.lastCommand.button_states; 

    // ลิฟท์
    if (req_lift_pwm > 0 && digitalRead(LimitSW_Lift_Up) == LOW) req_lift_pwm = 0;
    if (req_lift_pwm < 0 && digitalRead(LimitSW_Lift_Down) == LOW) req_lift_pwm = 0;
    motorLift.run(req_lift_pwm);

    // อาวุธ
    if (req_arm_pwm > 0 && digitalRead(LimitSW_Arm_Front) == LOW) req_arm_pwm = 0;
    if (req_arm_pwm < 0 && digitalRead(LimitSW_Arm_Back) == LOW) req_arm_pwm = 0;
    motorArm.run(req_arm_pwm);

    // กล่อง
    if (req_box_pwm > 0 && digitalRead(LimitSW_Box_Front) == LOW) req_box_pwm = 0;
    if (req_box_pwm < 0 && digitalRead(LimitSW_Box_Back) == LOW) req_box_pwm = 0;
    motorBox.run(req_box_pwm);
}

void loop() {
    while (Serial1.available() > 0) {
        uint8_t incomingByte = Serial1.read();
        armReceiverFeed(armReceiver, incomingByte);
    }

    if (armReceiver.hasNewCommand) {
        prev_command_time = millis(); 
        ArmControl();          
        armReceiver.hasNewCommand = false; 
    }

    if (millis() - prev_command_time > ARM_CMD_TIMEOUT_MS) {
        motorBox.run(0);
        motorArm.run(0);
        motorLift.run(0);
    }
}