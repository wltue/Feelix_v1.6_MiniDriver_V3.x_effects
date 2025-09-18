/* This library is developed to play exported effects from Feelix.
   The library builds on the SimpleFOC library (Copyright (c) 2020 Antun Skuric)
   Documentation about the library is available at https://docs.feelix.xyz/hardware-support/arduino-library-documentation

   Feelix example code package 'play_combined_velocity_haptic_effect.ino'
   Version 20250905
   Created by: a.v.oosterhout@tue.nl 2025/2026

   Example code starts with a series of haptic effects, when rotating 360 degrees, the velocity effect will start playing.
   When the velocity effect is done, the motor will return to the start position, playing haptic effects.
   
   Upload this 'play_combined_velocity_haptic_effect.ino' code to Feelix controller board. 
 */


#include <Feelix.h>

/* initialize Feelix */
Feelix feelix = Feelix();

/* the mode is can be updated based on sensor values or through I2C communication */
int8_t mode = 0; 

/* variables to trigger different effects */
const float start_position = 0.0;
bool target_position_reached = false;
const float target_position = 360.0;


/* initialize effects */ 
EffectConfig_s velocity_effect_config { 
	.data_size = 39,
	.angle = 1900.0,
	.quality = 50,
	.effect_type = Effect_type::NOTSET,
	.control_type = Control_type::VELOCITY
};

float data_velocity_effect[] = {0.4, 0.421930712, 0.629039512, 0.894060032, 0.710566161, 0.779037123, 0.799908945, 0.760426118, 0.641906967, 0.440053119, 0.173911728, -0.112390448, -0.369818486, -0.568972266, -0.702936269, -0.776986255, -0.799999625, -0.769220739, -0.667949720, -0.488878603, -0.241135732, 0.036209555, 0.285494146, 0.466127080, 0.568262685, 0.599999234, 0.577934856, 0.505729440, 0.377929191, 0.200979469, 0.002474856, -0.175598100, -0.304512257, -0.377294017, -0.399998069, -0.370054414, -0.289393446, -0.166375320, -0.0};
FeelixEffect velocity_effect = FeelixEffect(velocity_effect_config, data_velocity_effect);
 

EffectConfig_s barrier_lib_config { 
	.data_size = 2,
	.angle = 20,
	.quality = 20,
	.effect_type = Effect_type::INDEPENDENT,
	.control_type = Control_type::TORQUE
 };

float data_barrier_lib[] = {1.0, 0.0};
FeelixEffect barrier_lib = FeelixEffect(barrier_lib_config, data_barrier_lib);


EffectConfig_s bump_lib_config { 
	.data_size = 50,
	.angle = 120,
	.quality = 5,
	.effect_type = Effect_type::DEPENDENT,
	.control_type = Control_type::POSITION
 };

float data_bump_lib[] = {-0.362436362, 0.0, -0.397558113, 0.033985398, -0.408459434, 0.098711278, -0.411726022, 0.185617770, -0.404538423, 0.291391915, -0.391106777, 0.401909030, -0.365721557, 0.507018542, -0.331792067, 0.598503590, -0.286210671, 0.673098857, -0.225562147, 0.731067431, -0.162736664, 0.769335491, -0.093687112, 0.791970201, 0.0, 0.799975852, 0.074476836, 0.794125305, 0.153987833, 0.774500160, 0.227520262, 0.738558340, 0.287550988, 0.684574980, 0.335574763, 0.612022316, 0.368372644, 0.524378006, 0.388518506, 0.419997326, 0.399189361, 0.309056731, 0.401174143, 0.203858632, 0.398715347, 0.111885261, 0.388449477, 0.043303258, 0.358331666, 0.002202121};
FeelixEffect bump_lib = FeelixEffect(bump_lib_config, data_bump_lib);


void setup() 
{
  Serial.begin(115200);

  feelix.init();
  /* change the rotational direction of the sensor in relation to the motor */
  feelix.sensor_dir = Direction::CCW; 
    
  delay(100);
}

void move_back() 
{
  /* stop effect */
  velocity_effect.play(false);
  /* reset target position reached to wait till user reaches target again to start velocity effect by changing to mode 1 */
  target_position_reached = false;
  mode = 2;
}

void loop() 
{
  /* variables to read data and sensors without interrupting the loop */
  const uint16_t loop_interval = 500;
  static uint16_t loop_count = 0;

  /* read angle, velocity, direction, and motor temperature
   * this function needs to update at a high frequency without interruptions */
  feelix.run();

  /* functions within the loop that need to be called less frequently: adapt frequency with loop_interval
   * E.g. for printing values and reading sensors;
   */
  if (loop_count++ > loop_interval) {
    loop_count = 0;

    feelix.blinkStatusLED(); 

    /* print angle and velocity (values are updated in feelix.run()) */
    Serial.println((String) "angleDeg: " + feelix.angleDeg + 
                            "\tvelocity: " + feelix.velocity + 
                            "\ttemp: " + feelix.temperature + 
                            "\tdriver voltage: " + feelix.driverVoltage + 
                            "\tmode: " + mode);
  
  }
  
  
  if (mode == 0) {    
    // this function will only be activated when the effect is not playing and the motor has reached the start position

    /* play haptic bumb effect between every 120 degrees for one rotation */
    for (int i = 0; i < 3; i++) {
      feelix.playHapticEffectAtAngle(bump_lib, i * 120);
    }

    /* play haptic barrier effect between -20 and 0 degrees */
    feelix.playHapticEffectAtAngle(barrier_lib, -20);
    
    /* function to write the values of the effects to the motor */
    feelix.move_feelix();
    
    /* getAngleDeg returns angle in degrees */
    if (feelix.angleDeg >= target_position && !target_position_reached) {
      target_position_reached = true;
      /* set mode to 1 to switch to velocity effect */
      mode = 1;
    }

  } else if (mode == 1) { 
    
    /* start effect when mode = 1 and Feelix has reached the effect start position and the effect is not playing */

    velocity_effect.play(true, (long) feelix.current_time);
    
    /* play velocity effect, call every loop to update values based on new angle
     * when end position is reached, the move_back function will be called. 
     * replace with your own callback function or remove callback (optional).
     */
    feelix.playVelocityEffect(velocity_effect, move_back);

    /* function to write the values of the effects to the motor */
    feelix.move_feelix();
    
  } else if (mode == 2) {

    /* move motor to start position using motion control type angle */
    feelix.move_feelix(start_position, MotionControlType::angle);

    /* when start position is reached, change mode to restart haptic effects */
    if (feelix.angle >= start_position - 0.01 && feelix.angle <= start_position + 0.01) {
      mode = 0;
    }
  }
}
