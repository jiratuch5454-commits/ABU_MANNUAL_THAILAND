#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <Arduino.h>

#define PROTOCOL_START_BYTE 0xAA
#define WHEEL_CMD_LEN sizeof(WheelCommand)
// #define SERVO_CMD_LEN sizeof(ServoCommand)
#define SENSOR_LINK_BUFFER_SIZE sizeof(ServoCommand)
#define ARM_CMD_LEN sizeof(ArmCommand)
#define CMD_WHEEL 0x01
#define CMD_ARM   0x02
// #define CMD_SERVO 0x01

struct WheelCommand{
    float vx;
    float vy;
    float omega;
};

struct WheelFrame{
    uint8_t start;
    uint8_t len;
    WheelCommand payload;
    uint8_t checksum;
};

struct ArmCommand {
    int16_t lift_pwm;
    int16_t arm_pwm;
    int16_t box_pwm;
    uint16_t button_states;
};

enum ParserState{
    WAIT_START,
    READ_CMD_ID,
    READ_LEN,
    READ_PAYLOAD,
    READ_CHECKSUM
};

struct WheelReceiver{
    ParserState state = WAIT_START;
    uint8_t buffer[sizeof(WheelCommand)];
    uint8_t bufferIndex = 0;
    uint8_t expectedLen = 0;
    WheelCommand lastCommand;
    bool hasNewCommand = false;
    unsigned long lastReceivedTime = 0;
};

struct ArmReceiver{
    ParserState state = WAIT_START;
    uint8_t buffer[sizeof(ArmCommand)];
    uint8_t bufferIndex = 0;
    uint8_t expectedLen = 0;
    ArmCommand lastCommand;
    bool hasNewCommand = false;
    unsigned long lastReceivedTime = 0;
};

uint8_t calculateChecksum(const uint8_t* data, uint8_t len);
// สำหรับ ล้อ 
void wheelReceiverFeed(WheelReceiver &receiver, uint8_t incomingByte);
void sendWheelCommand(HardwareSerial &port, float vx, float vy, float omega);
// สำหรับ แขน
void armReceiverFeed(ArmReceiver &receiver, uint8_t incomingByte);
void sendArmCommand(HardwareSerial &port, int16_t lift_pwm, int16_t arm_pwm, int16_t box_pwm, uint16_t button_states);

#endif