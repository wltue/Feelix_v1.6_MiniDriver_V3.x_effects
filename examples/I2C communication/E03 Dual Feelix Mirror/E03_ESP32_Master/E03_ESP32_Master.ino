/*
  Feelix example code package 'E03 Dual Feelix Mirror'
  'E03_ESP32_Master.ino'
  Version 20250918
  Created by: a.v.oosterhout@tue.nl 2025/2026

  Example code to use an ESP32 as a I2C passthrough for
  a leader and a follower Feelix.

  Upload this 'E03_ESP32_Master.ino' code to ESP32 Master controller.
  Upload the 'E03_Feelix_Slave_0x70_Leader.ino' code to Feelix controller board 'LEADER'.
  Upload the 'E03_Feelix_Slave_0x71.ino' code to Feelix controller board 'FOLLOWER'.

  Arduino Hardware setup: DOIT ESP32 DEVKIT V1
  More info: https://docs.feelix.xyz/uploading-files/setting-up-esp32

  Always keep Feelix_MS_package.h same for Master and Slave.

  Warning: Uses a modified library of SerialTransfer
  https://github.com/tommag/SerialTransfer/tree/i2c-request

*/

#include <Arduino.h>
#include <Wire.h>

// no motor control in the ESP32
// Includes are needed for e.g. adapter SerialTransfer and MotionControlType
// #include <Feelix.h>

#include <SimpleFOC.h>

#include "Feelix_MS_package.h"
#include "src/SerialTransfer/I2CTransfer.h"

/* Defines */

// Debug to virtual comm port Enable (true) or Disable (false)
#define DEBUG true

// I2C Address to the Leader and Follower
// !needs to be similar to slave address specified in the Slave!
#define I2C_FEELIX_LEADER_ADDRESS I2C_SLAVE_0_ADDRESS
#define I2C_FEELIX_FOLLOWER_ADDRESS I2C_SLAVE_1_ADDRESS

// Define the I2C speed
#define I2C_SPEED I2C_SPEED_LOW

// I2C library instance
I2CTransfer instance_SerialTransfer;

// DOIT ESP32 DEVKIT V1 specific I2C pins
#define ESP32_SCL 22
#define ESP32_SDA 21

/* Variables */

bool bool_i2c_sendRecieve;

/* Functions */

// Function for requesting data from the Slave
void requestData(void)
{
  // Construct the recieved data stucture
  instance_SerialTransfer.rxObj(struct_Feelix_Comm_Slave_Return);

  // Print optional debug data to virtual comm port
  if (DEBUG)

  {
    Serial.print("Recieved |");

    Serial.print(" ");
    Serial.print("MessageCount:");
    Serial.print(struct_Feelix_Comm_Slave_Return.MessageCount);

    Serial.print(" ");
    Serial.print("angle:");
    Serial.print(struct_Feelix_Comm_Slave_Return.angle);

    Serial.print(" ");
    Serial.print("velocity:");
    Serial.print(struct_Feelix_Comm_Slave_Return.velocity);

    Serial.println();
  }
}

// Function to Store the requested data from Slave
void storeRequestData(
    uint8_t slaveAddress)
{

  struct_SlaveDeviceParameters[slaveAddress].angle =
      struct_Feelix_Comm_Slave_Return.angle;

  struct_SlaveDeviceParameters[slaveAddress].velocity =
      struct_Feelix_Comm_Slave_Return.velocity;
}

// Function for requesting data from the Slave
uint8_t slaveRequestDeviceParameters(
    uint8_t slaveAddress)
{
  uint8_t variable_return_SerialTransfer;

  // Send I2C data to Slave: Request data via I2C
  // actual data processed in functionCallBack_requestData()
  variable_return_SerialTransfer = instance_SerialTransfer.requestDatum(
      sizeof(struct_Feelix_Comm_Slave_Return), // len
      slaveAddress);

  return (variable_return_SerialTransfer);
}

// Function to set the slave velocity via I2C
uint8_t slaveSetTarget(
    uint8_t slaveAddress,
    float variable_angle)
{
  uint8_t variable_return_SerialTransfer = 0;

  struct_Feelix_Comm_Master_Transmit.Command_Float =
      variable_angle;
  struct_Feelix_Comm_Master_Transmit.MessageCount++;

  variable_return_SerialTransfer = instance_SerialTransfer.sendDatum(
      struct_Feelix_Comm_Master_Transmit,          // Pointer to the object to be copied to the transmit buffer
      define_sendDatum_target,                     // The packet 8-bit identifier (Slave callbacks)
      slaveAddress,                                // I2C address to the device the packet will be transmitted to
      sizeof(struct_Feelix_Comm_Master_Transmit)); // Number of bytes of the object "val" to transmit

  return (variable_return_SerialTransfer);
}

// Function to set the slave MotionControlType via I2C
uint8_t slaveSetMotionControlType(
    uint8_t slaveAddress,
    MotionControlType variable_MotionControlType_function)
{
  uint8_t variable_return_SerialTransfer = 0;

  struct_Feelix_Comm_Master_Transmit.Command_Byte = (uint8_t)
      variable_MotionControlType_function;

  struct_Feelix_Comm_Master_Transmit.MessageCount++;

  variable_return_SerialTransfer = instance_SerialTransfer.sendDatum(
      struct_Feelix_Comm_Master_Transmit,          // Pointer to the object to be copied to the transmit buffer
      define_sendDatum_motionControlType,          // The packet 8-bit identifier (Slave callbacks)
      slaveAddress,                                // I2C address to the device the packet will be transmitted to
      sizeof(struct_Feelix_Comm_Master_Transmit)); // Number of bytes of the object "val" to transmit

  return (variable_return_SerialTransfer);
}

void slaveDeviceParameters(
    uint8_t slaveAddress)
{
  uint8_t variable_printSlaveNumber =
      (slaveAddress - I2C_SLAVE_0_ADDRESS);

  Serial.print((String) "SlaveDeviceParameters[" + variable_printSlaveNumber + "]");
  Serial.print(" angle:");
  Serial.print(struct_SlaveDeviceParameters[variable_printSlaveNumber].angle);
  Serial.print(" velocity:");
  Serial.print(struct_SlaveDeviceParameters[variable_printSlaveNumber].velocity);
  Serial.print(" motorVoltage:");
  Serial.print(struct_SlaveDeviceParameters[variable_printSlaveNumber].motorVoltage);
  Serial.print(" status:");
  Serial.print(struct_SlaveDeviceParameters[variable_printSlaveNumber].status);
  Serial.println();
}

/* Callback functions */

const functionPtr callbackArr[] =
    {callBack_requestData_slave0,
     callBack_requestData_slave1,
     callBack_requestData_slave2};

// Callback Request Data recieved for Slave 0 (packetID)
void callBack_requestData_slave0()
{
  if (DEBUG)
  {
    Serial.print("Slave 0 ");
  }

  requestData();
  storeRequestData(0);

  // Switch between to sending data to slave follower in main loop after receiving data from slave leader
  bool_i2c_sendRecieve = false;
}

// Callback Request Data recieved for Slave 1 (packetID)
void callBack_requestData_slave1()
{
  if (DEBUG)
  {
    Serial.print("Slave 1 ");
  }

  requestData();
  storeRequestData(1);
}

// Callback Request Data recieved for Slave 2 (packetID)
void callBack_requestData_slave2()
{
  if (DEBUG)
  {
    Serial.print("Slave 2 ");
  }

  requestData();
  storeRequestData(2);
}

// Arduino setup
void setup()
{
  delay(1000);

  // Init virtual USB comm port
  Serial.begin(115200);

  // Init I2C specific for ESP32
  Wire1.begin(ESP32_SDA, ESP32_SCL);
  Wire1.setClock(I2C_SPEED);

  // Init SerialTransfer library Callback
  configST config;
  config.debug = true;
  config.callbacks = callbackArr;
  config.callbacksLen = sizeof(callbackArr) / sizeof(functionPtr);

  // Init SerialTransfer library on WireX
  instance_SerialTransfer.begin(
      Wire1,
      config);

  // bool_MotionControlType_velocity_angle = true;
  bool_i2c_sendRecieve = true; // Send first
}

// Arduino loop
void loop()
{
  /* Local Vars */

  const uint8_t loop_interval_fast = 10;
  static uint8_t loop_count_fast = 0;

  const uint16_t loop_interval_slow = 2000;
  static uint16_t loop_count_slow = 0;

  uint8_t variable_return_SerialTransfer;
  float variable_newAngle = 0;

  /* Fast timing, non blocking code  */

  if (loop_count_fast++ > loop_interval_fast)
  {
    loop_count_fast = 0;

    // I2C: or Send data to Slave or Request Data from Slave
    if (bool_i2c_sendRecieve)
    {
      /* PACKET #1 Request struct_Feelix_Comm_Slave_Return from Leader */

      // Get the angle from the Leader
      // Request data from Slave via I2C
      variable_return_SerialTransfer =
          slaveRequestDeviceParameters(
              I2C_FEELIX_LEADER_ADDRESS);
    }
    else
    {
      /* PACKET #2: Send struct_Feelix_Comm_Master_Transmit package to Follower */

      // Scale the leader angle
      variable_newAngle =
          struct_SlaveDeviceParameters[0].angle;

      // Send new target to Slave via I2C
      variable_return_SerialTransfer =
          slaveSetTarget(
              I2C_FEELIX_FOLLOWER_ADDRESS,
              variable_newAngle);

      // toggle to request recieve
      bool_i2c_sendRecieve = true;
    }
  }

  /* Slow timing, non blocking code */

  // If statement for functions within the loop that need to be called less frequently.
  // Adapt frequency by changing loop_interval variable
  // E.g. for printing values and reading sensors;
  if (loop_count_slow++ > loop_interval_slow)
  {
    loop_count_slow = 0;

    // Print optional debug data to virtual comm port
    if (DEBUG)
    {
      slaveDeviceParameters(I2C_FEELIX_LEADER_ADDRESS - I2C_SLAVE_0_ADDRESS);
      Serial.println();
    }
  }

  delay(1);
}