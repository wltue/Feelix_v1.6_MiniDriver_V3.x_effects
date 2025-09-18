/* This library is developed to play exported effects from Feelix.
   The library builds on the SimpleFOC library (Copyright (c) 2020 Antun Skuric)
   Documentation about the library is available at https://docs.feelix.xyz/hardware-support/arduino-library-documentation

   Feelix example code package 'play_haptic_effect.ino'
   Version 20250905
   Created by: a.v.oosterhout@tue.nl 2025/2026

   Example code to play haptic effects, 
   two opposing spring effects will make the motor always want to move back to the center.
   
   Upload this 'play_haptic_effect.ino' code to Feelix controller board. 
 */

#include <Feelix.h>

/* initialize Feelix */
Feelix feelix = Feelix();


/* initialize Effect */ 
EffectConfig_s zigzag_spring_config { 
	.data_size = 6,
	.angle = 100,
	.quality = 20,
	.effect_type = Effect_type::INDEPENDENT,
	.control_type = Control_type::TORQUE
 };

float data_zigzag_spring[] = {1.0, 0.4, 0.8, 0.2, 0.6, 0.0};
FeelixEffect zigzag_spring = FeelixEffect(zigzag_spring_config, data_zigzag_spring);

/* mirrored copy of the effect */
float data_zigzag_spring_mirrored[] = {1.0, 0.4, 0.8, 0.2, 0.6, 0.0};
FeelixEffect zigzag_spring_mirrored = FeelixEffect(zigzag_spring_config, data_zigzag_spring_mirrored);



void setup() 
{
  Serial.begin(115200);
 
  /* default: feelix.init(zero_electric_angle = 0.0, sensor_direction = Direction::UNKNOWN); 
   * fill out values from microcontroller setting window to skip motor calibration.
   */
  feelix.init();

  /* change the rotational direction of the sensor in relation to the motor */
  feelix.sensor_dir = Direction::CCW;

  /* move spring effect down to create inverse effect */
  zigzag_spring_mirrored.position.y = -1.0;

  delay(100);
}


void loop() {

  /* variables to read data and sensors without interrupting the loop */
  const uint16_t loop_interval = 500;
  static uint16_t loop_count = 0;

  /* read angle, velocity and direction
   * this function needs to update at a high frequency without interruptions */
  feelix.run();

  /* functions within the loop that need to be called less frequently: adapt frequency with loop_interval
   * E.g. for printing values and reading sensors;
   */
  if (loop_count++ > loop_interval) {
    loop_count = 0;

    /* blink pink LED */
    feelix.blinkStatusLED();

    /* print angle and velocity (values are updated in feelix.run()) */
    Serial.println((String) "angleDeg: " + feelix.angleDeg + 
                            "\tvelocity: " + feelix.velocity + 
                            "\ttemp: " + feelix.temperature + 
                            "\tdriver voltage: " + feelix.driverVoltage);
  }

  /* example of a haptic effect (function needs to run every loop in order to be played): 
     zigzag_spring positioned between x1:80 and x2:180 degrees 
     zigzag_spring_mirrored positioned between x1:180 and x2:280 degrees */

  feelix.playHapticEffectAtAngle(zigzag_spring, 80.0);
  feelix.playHapticEffectAtAngle(zigzag_spring_mirrored, 180.0);
  
  /* function to write the values of the effects to the motor */
  feelix.move_feelix();
}
