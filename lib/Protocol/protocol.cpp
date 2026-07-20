#include <string.h>
#include "protocol.h"
#include <Arduino.h>

uint8_t calculateChecksum(const uint8_t* data, uint8_t len){
    uint8_t checksum = 0;
    for (uint8_t i = 0; i < len; i++){
        checksum ^= data[i];
    }
    return checksum;
}

void wheelReceiverFeed(WheelReceiver &receiver, uint8_t incomingByte){
    switch (receiver.state){
        case WAIT_START:
            if (incomingByte == PROTOCOL_START_BYTE){
                receiver.state = READ_CMD_ID;
            }
            break;
        case READ_CMD_ID: //อันนี้เค้าเพิ่มเข้าไปเพื่อที่จะแยกให้มันอ่าน ระหว่าง ล้อกับ แขน
            if (incomingByte == CMD_WHEEL){
                receiver.state = READ_LEN;
            } else {
                receiver.state = WAIT_START;
            }
            break;
        case READ_LEN:
            receiver.expectedLen = incomingByte;
            receiver.bufferIndex = 0;
            if (receiver.expectedLen == WHEEL_CMD_LEN){
                receiver.state = READ_PAYLOAD;
            } else {
                receiver.state = WAIT_START;
            }
            break;

        case READ_PAYLOAD:
            receiver.buffer[receiver.bufferIndex] = incomingByte;
            receiver.bufferIndex++;
            if (receiver.bufferIndex >= receiver.expectedLen){
                receiver.state = READ_CHECKSUM;
            }
            break;

        case READ_CHECKSUM: {
            uint8_t expectedChecksum = calculateChecksum(receiver.buffer, receiver.expectedLen);
            if (incomingByte == expectedChecksum) {
                memcpy(&receiver.lastCommand, receiver.buffer, sizeof(WheelCommand));
                receiver.hasNewCommand = true;
                receiver.lastReceivedTime = millis();
            }
            receiver.state = WAIT_START;
            break;
        }
    }
}

void sendWheelCommand(HardwareSerial &port, float vx, float vy, float omega){
    WheelCommand cmd;
    cmd.vx = vx;
    cmd.vy = vy;
    cmd.omega = omega;

    uint8_t payload[WHEEL_CMD_LEN];
    memcpy(payload, &cmd, WHEEL_CMD_LEN);

    uint8_t checksum = calculateChecksum(payload, WHEEL_CMD_LEN);

    port.write(PROTOCOL_START_BYTE);
    port.write(CMD_WHEEL);
    port.write(WHEEL_CMD_LEN);
    port.write(payload, WHEEL_CMD_LEN);
    port.write(checksum);
}

void armReceiverFeed(ArmReceiver &receiver, uint8_t incomingByte){
    switch (receiver.state){
        case WAIT_START:
            if (incomingByte == PROTOCOL_START_BYTE){
                receiver.state = READ_CMD_ID;
            }
            break;
        case READ_CMD_ID:
            if(incomingByte == CMD_ARM){
                receiver.state = READ_LEN;
            } else {
                receiver.state = WAIT_START;
            }
            break;
        case READ_LEN:
            receiver.expectedLen = incomingByte;
            receiver.bufferIndex = 0;
            if (receiver.expectedLen == ARM_CMD_LEN){
                receiver.state = READ_PAYLOAD;
            } else {
                receiver.state = WAIT_START;
            }
            break;
        case READ_PAYLOAD:
            receiver.buffer[receiver.bufferIndex] = incomingByte;
            receiver.bufferIndex++;
            if (receiver.bufferIndex >= receiver.expectedLen){
                receiver.state = READ_CHECKSUM;
            }
            break;
        case READ_CHECKSUM: {
            uint8_t expectedChecksum = calculateChecksum(receiver.buffer, receiver.expectedLen);
            if (incomingByte == expectedChecksum) {
                memcpy(&receiver.lastCommand, receiver.buffer, sizeof(ArmCommand));
                receiver.hasNewCommand = true;
                receiver.lastReceivedTime = millis();
            }
            receiver.state = WAIT_START;
            break;
        }
    }
}

void sendArmCommand(HardwareSerial &port, int16_t lift_pwm, int16_t arm_pwm, int16_t box_pwm, uint16_t button_states){
    ArmCommand cmd;
    cmd.lift_pwm = lift_pwm;
    cmd.arm_pwm = arm_pwm;
    cmd.box_pwm = box_pwm;
    cmd.button_states = button_states;

    uint8_t payload[ARM_CMD_LEN];
    memcpy(payload, &cmd, ARM_CMD_LEN);

    uint8_t checksum = calculateChecksum(payload, ARM_CMD_LEN);

    port.write(PROTOCOL_START_BYTE);
    port.write(CMD_ARM); 
    port.write(ARM_CMD_LEN);
    port.write(payload, ARM_CMD_LEN);
    port.write(checksum);
}