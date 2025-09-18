/* This library is developed to play exported effects from Feelix.
   The library builds on the SimpleFOC library (Copyright (c) 2020 Antun Skuric)
   Documentation about the library is available at https://docs.feelix.xyz/hardware-support/arduino-library-documentation

   Feelix example code package 'sensor.ino'
   Version 20250905
   Created by: a.v.oosterhout@tue.nl 2025/2026

   Example code to test whether the encoder is working correctly.
   Rotate the motor and check whether the values in the serial monitor are being updated.
   
   Upload this 'sensor.ino' code to Feelix controller board.
 */

#include <Feelix.h>

/* initialize Feelix */
Feelix feelix = Feelix();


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

  if (loop_count++ > loop_interval) {
    loop_count = 0;

    /* print angle and velocity */
    Serial.println((String) "Angle: " + feelix.angle + 
                            "\tAngleDeg: " + feelix.angleDeg +
                            "\tVelocity: " + feelix.velocity);
  }

  delay(1);
}


