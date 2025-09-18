/* This library is developed to play exported effects from Feelix.
   The library builds on the SimpleFOC library (Copyright (c) 2020 Antun Skuric)
   Documentation about the library is available at https://docs.feelix.xyz/hardware-support/arduino-library-documentation

   Feelix example code package 'motor.ino'
   Version 20250905
   Created by: a.v.oosterhout@tue.nl 2025/2026

   Example code to test whether the motor is working correctly.
   The motor will move CCW with a 4.0 rad/s velocity.
   
   Upload this 'motor.ino' code to Feelix controller board.
 */

#include <Feelix.h>

/* initialize Feelix */
Feelix feelix = Feelix();

/* velocity of the motor */
float target_velocity = 4.0;



void setup() 
{
  Serial.begin(115200);

  feelix.init();

  /* change the rotational direction of the sensor in relation to the motor */
  feelix.sensor_dir = Direction::CCW; 
    
  delay(100);
}



void loop() 
{    
  /* variables to read data and sensors without interrupting the loop */
  const uint16_t loop_interval = 500;
  static uint16_t loop_count = 0;

  /* read angle, velocity and direction
   * this function needs to update at a high frequency */
  feelix.run();

  /* functions within the loop that need to be called less frequently: 
   * adapt frequency with loop_interval
   * E.g. for printing values and reading sensors;
   */
  if (loop_count++ > loop_interval) {
    loop_count = 0;

    feelix.blinkStatusLED();
    /* print angle and velocity */
    Serial.println((String) "Angle: " + feelix.angle + 
                            "\tAngleDeg: " + feelix.angleDeg + 
                            "\tVelocity: " + feelix.velocity);
  }
  
  /* move motor with target velocity */
  feelix.move_feelix(target_velocity, MotionControlType::velocity);
}



