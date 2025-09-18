/*
  Feelix example code package 'E03 Dual Feelix Mirror'
  'E03_Feelix_Slave_0x71_Follower.ino'
  Version 20250918
  Created by: a.v.oosterhout@tue.nl 2025/2026

  Example code to use an ESP32 as a I2C passthrough for
  a leader and a follower Feelix.

  Upload this 'E03_Feelix_Slave_0x71_Follower.ino' code to Feelix controller board 'FOLLOWER'.
  Upload the 'E03_Feelix_Slave_0x70.ino' code to Feelix controller board 'LEADER'.
  Upload the 'E03_ESP32_Master.ino' code to ESP32 Master controller.

  Arduino Hardware setup: Generic F401RETx
  More info: https://docs.feelix.xyz/uploading-files/setting-up-stm32

  Always keep Feelix_MS_package.h same for Master and Slave.

  Warning: Uses a modified library of SerialTransfer
  https://github.com/tommag/SerialTransfer/tree/i2c-request
*/

#include <Feelix.h>
#include "Feelix_MS_package.h"

// Debug to virtual comm port Enable (true) or Disable (false)
#define DEBUG true

// Define the Slave Address:
// !needs to be similar to slave address specified in Master code!
#define I2C_FEELIX_FOLLOWER_ADDRESS I2C_SLAVE_1_ADDRESS

/* Initialize Feelix */
Feelix feelix = Feelix();

float variable_target = 0.0;

/* Functions */

// Function print Recieved package data from the Master
void printRecievedPackage()
{
  if (DEBUG)
  {
    Serial.print("Recieved |");

    Serial.print(" ");
    Serial.print("MessageCount:");
    Serial.print(struct_Feelix_Comm_Master_Transmit.MessageCount);

    Serial.print(" ");
    Serial.print("Command_Byte:");
    Serial.print(struct_Feelix_Comm_Master_Transmit.Command_Byte);

    Serial.print(" ");
    Serial.print("Command_Int:");
    Serial.print(struct_Feelix_Comm_Master_Transmit.Command_Int);

    Serial.print(" ");
    Serial.print("Command_Float:");
    Serial.print(struct_Feelix_Comm_Master_Transmit.Command_Float);

    Serial.println();
  }
}

/* Callback functions */

// Supplied as a reference - persistent allocation required.
const functionPtr callbackArr[] =
    {callBack_PacketID_0,
     callBack_PacketID_1};

// Master Recieved callback: PacketID 0: set FOC Motion Control Type
void callBack_PacketID_0()
{
  // handle fast! Dont insert blocking or delaying code here

  // store data request
  uint16_t recSize = 0;
  recSize =
      feelix.transfer.rxObj(
          struct_Feelix_Comm_Master_Transmit,
          recSize);

  // Optional Print debug info
  printRecievedPackage();

  feelix.bldc->controller =
      (MotionControlType)struct_Feelix_Comm_Master_Transmit.Command_Byte;

  // Optional Print debug info
  if (DEBUG)
  {
    Serial.println((String) "PacketID_0: struct_Feelix_Comm_Master_Transmit.Command_Byte" +
                   struct_Feelix_Comm_Master_Transmit.Command_Byte);
  }

  feelix.toggleLED(STM32_LED_ORANGE);
}

// Master Recieve callback: PacketID 1: set FOC target variable (float)
void callBack_PacketID_1()
{
  // handle fast! Dont insert blocking or delaying code here

  // store data request
  uint16_t recSize = 0;
  recSize =
      feelix.transfer.rxObj(
          struct_Feelix_Comm_Master_Transmit,
          recSize);

  // Optional Print debug info
  printRecievedPackage();

  variable_target =
      struct_Feelix_Comm_Master_Transmit.Command_Float;

  // Optional Print debug info
  if (DEBUG)
  {
    Serial.println((String) "PacketID_1: variable_target " + variable_target);
  }

  // toggle orange LED when data is coming in
  feelix.toggleLED(STM32_LED_ORANGE);
}

// Return data to Master on Master recieve request
void callback_I2C_Request()
{
  struct_Feelix_Comm_Slave_Return.MessageCount++;

  // return send to master
  feelix.transfer.replyWithDatum(
      struct_Feelix_Comm_Slave_Return,                    // data struct
      (I2C_FEELIX_FOLLOWER_ADDRESS - I2C_SLAVE_0_ADDRESS) // packetID indicating slave ID to master
  );
}

// Arduino setup
void setup()
{
  // Some startup delay
  delay(250);

  // Init Virtual USB Com port
  Serial.begin(115200);

  // Init callback settings I2C communication
  feelix.config.debug = DEBUG;
  feelix.config.callbacks = callbackArr;
  feelix.config.callbacksLen = sizeof(callbackArr) / sizeof(functionPtr);

  // Initialize Feelix as SLAVE for two way communication
  feelix.init(
      State::I2C_SLAVE,
      I2C_FEELIX_FOLLOWER_ADDRESS);

  // Bind request handler
  // Handler fires when Master requests data to the Slave
  feelix.onRequestI2C(&callback_I2C_Request);

  // directly set motion control type of the simpleFOC bldc controller
  // https://docs.simplefoc.com/closed_loop_motion_control
  feelix.bldc->controller =
      MotionControlType::angle;
}

// Arduino loop
void loop()
{
  const uint16_t loop_interval = 2000;
  static uint16_t loop_count = 0;

  // Read angle, velocity and direction from FOC drivers
  // this function needs to update at a high frequency
  feelix.run();

  // Store angle in I2C package
  struct_Feelix_Comm_Slave_Return.angle =
      feelix.angle;

  // Store velocity e in I2C package
  struct_Feelix_Comm_Slave_Return.velocity =
      feelix.velocity;

  // If statement for functions within the loop that need to be called less frequently.
  // Adapt frequency by changing loop_interval variable
  // E.g. for printing values and reading sensors;
  if (loop_count++ > loop_interval)
  {
    loop_count = 0;

    feelix.blinkStatusLED();

    // Print angle and velocity
    if (DEBUG)
    {
      Serial.println((String) "Angle: " + feelix.angle +
                     "\tAngleDeg: " + feelix.angleDeg +
                     "\tVelocity:" + feelix.velocity);
    }
  }

  /* move the motor at target velocity */
  feelix.move_feelix(variable_target, MotionControlType::angle);
}