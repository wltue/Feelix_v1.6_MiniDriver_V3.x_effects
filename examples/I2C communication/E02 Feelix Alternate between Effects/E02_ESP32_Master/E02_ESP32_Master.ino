/*
  Feelix example code package 'E02 Feelix Alternate between Effects'
  'E02_ESP32_Master.ino'
  Version 20250918
  Created by: a.v.oosterhout@tue.nl 2025/2026

  Example code to send analog sensor data and select Feelix effects
  with a ESP32 Master board to one Slave Feelix through I2C communication.

  Upload this 'E02_ESP32_Master.ino' code to ESP32 Master controller.
  Upload the 'E02_Feelix_Slave_0x70.ino' code to Feelix controller board.

  Arduino Hardware setup: DOIT ESP32 DEVKIT V1
  More info: https://docs.feelix.xyz/uploading-files/setting-up-esp32

  Always keep Feelix_MS_package.h same for Master and Slaves.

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

// I2C Address to the slave
// !needs to be similar to slave address specified in the Slave!
#define I2C_SLAVE_ADDRESS I2C_SLAVE_0_ADDRESS

// Define the I2C speed
#define I2C_SPEED I2C_SPEED_LOW

// I2C library instance
I2CTransfer instance_SerialTransfer;

// DOIT ESP32 DEVKIT V1 specific I2C pins
#define ESP32_SCL 22
#define ESP32_SDA 21

// DOIT ESP32 DEVKIT V1 specific sensor pin
#define ESP32_SENSOR A6

// DOIT ESP32 BOOT Switch
#define ESP32_BOOT 0

/* Variables */

uint16_t variable_sensorInput;
bool bool_i2c_sendRecieve;
uint8_t variable_feelixEffectNumber;
bool bool_sendFeelixEffectNumber;

/* Functions */

// Function for requesting data from the Slave
void requestData(void)
{
  // Construct the recieved data stucture
  instance_SerialTransfer.rxObj(struct_Feelix_Comm_Slave_Return);

  // Print optional debug data to virtual comm port
  if (DEBUG && false)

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
    float variable_velocity)
{
  uint8_t variable_return_SerialTransfer = 0;

  struct_Feelix_Comm_Master_Transmit.Command_Float =
      variable_velocity;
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

// Function to set the slave MotionControlType via I2C
uint8_t slaveSetFeelixEffectNumber(
    uint8_t slaveAddress,
    uint8_t variable_FeelixEffectNumber)
{
  uint8_t variable_return_SerialTransfer = 0;

  struct_Feelix_Comm_Master_Transmit.Command_Byte = (uint8_t)
      variable_FeelixEffectNumber;

  struct_Feelix_Comm_Master_Transmit.MessageCount++;

  variable_return_SerialTransfer = instance_SerialTransfer.sendDatum(
      struct_Feelix_Comm_Master_Transmit,          // Pointer to the object to be copied to the transmit buffer
      define_SendDatum_effectNumber,               // The packet 8-bit identifier (Slave callbacks)
      slaveAddress,                                // I2C address to the device the packet will be transmitted to
      sizeof(struct_Feelix_Comm_Master_Transmit)); // Number of bytes of the object "val" to transmit

  return (variable_return_SerialTransfer);
}

void printSlaveDeviceParameters(
    uint8_t slaveAddress)
{
  uint8_t variable_printSlaveNumber;

  variable_printSlaveNumber =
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
  if (false)
  {
    Serial.print("Slave 0 ");
  }

  requestData();
  storeRequestData(0);
}

// Callback Request Data recieved for Slave 1 (packetID)
void callBack_requestData_slave1()
{
  if (false)
  {
    Serial.print("Slave 1 ");
  }

  requestData();
  storeRequestData(1);
}

// Callback Request Data recieved for Slave 2 (packetID)
void callBack_requestData_slave2()
{
  if (false)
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

  // Init Analog input
  variable_sensorInput =
      analogRead(ESP32_SENSOR);

  // Init Boot Switch
  pinMode(ESP32_BOOT, INPUT);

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

  // Send I2C data first to slave
  bool_i2c_sendRecieve = true;
}

// Arduino loop
void loop()
{
  /* Local Vars */

  const uint16_t loop_interval_fast = 10;
  static uint16_t loop_count_fast = 0;

  const uint16_t loop_interval_slow = 2000;
  static uint16_t loop_count_slow = 0;

  uint8_t variable_return_SerialTransfer;
  float variable_newTarget = 0;

  /* Fast timing, non blocking code  */

  if (loop_count_fast++ > loop_interval_fast)
  {
    loop_count_fast = 0;

    variable_sensorInput =
        analogRead(ESP32_SENSOR);

    // I2C: or Send data to Slave or Request Data from Slave
    if (bool_i2c_sendRecieve)
    {
      /* Send feelixEffectNumber or update the target value */

      if (bool_sendFeelixEffectNumber)
      {
        /* PACKET #1: Send struct_Feelix_Comm_Master_Transmit package to Slave */

        // Send feelixEffectNumber to Slave via I2C
        variable_return_SerialTransfer =
            slaveSetFeelixEffectNumber(
                I2C_SLAVE_ADDRESS,
                variable_feelixEffectNumber);

        Serial.println("Send slaveSetFeelixEffectNumber changed");

        // Stop sending the Feelix Effect Number
        bool_sendFeelixEffectNumber = false;

        // Do an other send in the next cycle for the target variable
        bool_i2c_sendRecieve = true;
      }
      else
      {
        /* PACKET #1: Send struct_Feelix_Comm_Master_Transmit package to Slave */

        // Optional Scaling of the analog value
        variable_newTarget =
            ((float)variable_sensorInput / 1);

        // Send new target to Slave via I2C
        variable_return_SerialTransfer =
            slaveSetTarget(
                I2C_SLAVE_ADDRESS,
                variable_newTarget);

        // Toggle to request recieve
        bool_i2c_sendRecieve = false;
      }
    }
    else
    {
      /* PACKET #2 Request struct_Feelix_Comm_Slave_Return from Slave */

      // Request data from Slave via I2C
      variable_return_SerialTransfer =
          slaveRequestDeviceParameters(
              I2C_SLAVE_ADDRESS);

      // toggle to send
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

    // BOOT Switch handeling
    if (digitalRead(ESP32_BOOT) == LOW)
    {
      Serial.print("ESP32_BOOT button:");

      if (variable_feelixEffectNumber == 1)
      {
        variable_feelixEffectNumber = 2;
        Serial.println("feelix effect 2");
      }
      else
      {
        variable_feelixEffectNumber = 1;
        Serial.println("feelix effect 2");
      }

      bool_sendFeelixEffectNumber = true;
    }

    // Print optional debug data to virtual comm port
    if (DEBUG)
    {
      Serial.print(" variable_sensorInput:");
      Serial.print(variable_sensorInput);
      Serial.println();

      Serial.print("PACKET#1 [slaveSetTarget] ");
      Serial.print("Send I2C to slave: 0x");
      Serial.print(I2C_SLAVE_ADDRESS, HEX);
      Serial.print(" New Velocity:");
      Serial.print(variable_newTarget);
      Serial.println();

      Serial.print("PACKET#2 [slaveRequestDeviceParameters] ");
      Serial.print("Request I2C to Slave: 0x");
      Serial.print(I2C_SLAVE_ADDRESS, HEX);
      Serial.print(" Request Number of payload bytes received:");
      Serial.print(variable_return_SerialTransfer);
      Serial.println();

      printSlaveDeviceParameters(I2C_SLAVE_ADDRESS);

      Serial.println();
    }
  }

  delay(1);
}