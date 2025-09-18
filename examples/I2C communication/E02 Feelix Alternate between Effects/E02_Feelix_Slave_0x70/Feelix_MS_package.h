/*
  Feelix_MS_package.h
  20250918
  Part of code for Feelix ESP32 I2C communication
  Created by: a.v.oosterhout@tue.nl 2025/2026
  Keep Feelix_MS_package.h same for Master and Slaves
*/

#pragma once

#define I2C_SPEED_LOW 100000
#define I2C_SPEED_HIGH 400000

#define I2C_SLAVE_0_ADDRESS 0x70
#define I2C_SLAVE_1_ADDRESS 0x71
#define I2C_SLAVE_2_ADDRESS 0x72

#define define_sendDatum_motionControlType 0x00
#define define_sendDatum_target 0x01
#define define_SendDatum_effectNumber 0x02

// SlaveDeviceParameters
struct structNamed_SlaveDeviceParameters
{
    float angle;
    float velocity;
    float motorVoltage;
    byte status;
};

structNamed_SlaveDeviceParameters struct_SlaveDeviceParameters[3];

// adapt data structure to your needs make sure maste and slave side is the same

struct __attribute__((packed))
{
    uint8_t MessageCount;

    uint8_t Command_Byte;
    uint16_t Command_Int;
    float Command_Float;

} struct_Feelix_Comm_Master_Transmit;

struct __attribute__((packed))
{
    uint8_t MessageCount;

    float angle;
    float velocity;
    float motorVoltage;
    byte status;

} struct_Feelix_Comm_Slave_Return;
