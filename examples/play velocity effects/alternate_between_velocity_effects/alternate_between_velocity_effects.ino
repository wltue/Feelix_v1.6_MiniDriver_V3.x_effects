/* This library is developed to play exported effects from Feelix.
   The library builds on the SimpleFOC library (Copyright (c) 2020 Antun Skuric)
   Documentation about the library is available at https://docs.feelix.xyz/hardware-support/arduino-library-documentation
  
   Feelix example code package 'alternate_between_velocity_effects.ino'
   Version 20250905
   Created by: a.v.oosterhout@tue.nl 2025/2026

   Example code to loop through two different velocity effects, 
   after both effects have been played, the motor will return to the start position.
   
   Upload this 'alternate_between_velocity_effects.ino' code to Feelix controller board. 
 */

#include <Feelix.h>

/* initialize Feelix */
Feelix feelix = Feelix();

/* initialize velocity effects */ 
EffectConfig_s velocity_effect_config { 
    .data_size = 39,
    .angle = 1900.0,
    .quality = 50,
    .effect_type = Effect_type::NOTSET,
    .control_type = Control_type::VELOCITY
};

float data_velocity_effect[] = {0.4, 0.421930712, 0.629039512, 0.894060032, 0.710566161, 0.779037123, 0.799908945, 0.760426118, 0.641906967, 0.440053119, 0.173911728, -0.112390448, -0.369818486, -0.568972266, -0.702936269, -0.776986255, -0.799999625, -0.769220739, -0.667949720, -0.488878603, -0.241135732, 0.036209555, 0.285494146, 0.466127080, 0.568262685, 0.599999234, 0.577934856, 0.505729440, 0.377929191, 0.200979469, 0.002474856, -0.175598100, -0.304512257, -0.377294017, -0.399998069, -0.370054414, -0.289393446, -0.166375320, -0.0};
FeelixEffect velocity_effect = FeelixEffect(velocity_effect_config, data_velocity_effect);


EffectConfig_s velocity_effect_2_config { 
	.data_size = 136,
	.angle = 4052.561625866797,
	.quality = 30,
	.effect_type = Effect_type::NOTSET,
	.control_type = Control_type::VELOCITY
 };

float data_velocity_effect_2[] = {0.000331546, 0.013593381, 0.026855215, 0.040117050, 0.053378885, 0.066640719, 0.079902554, 0.093164389, 0.106426223, 0.119798573, 0.133060408, 0.146322242, 0.159584077, 0.172845912, 0.186107746, 0.199369581, 0.212631416, 0.225893250, 0.239265600, 0.252527435, 0.265789270, 0.279051104, 0.292312939, 0.305574774, 0.318836608, 0.332098443, 0.345470793, 0.358732628, 0.371994462, 0.385256297, 0.398518132, 0.411779966, 0.425041801, 0.438303636, 0.451565470, 0.464937820, 0.478199655, 0.491461490, 0.504723324, 0.517985159, 0.531246994, 0.544508828, 0.557770663, 0.571143013, 0.584404848, 0.597666682, 0.610928517, 0.624190352, 0.637452186, 0.650714021, 0.663975856, 0.677237690, 0.690610040, 0.703871875, 0.717133710, 0.730395544, 0.743657379, 0.756919214, 0.770181048, 0.783442883, 0.796815233, 0.810077067, 0.823338902, 0.836600737, 0.849862571, 0.863124406, 0.876386241, 0.889648075, 0.902909910, 0.916282260, 0.929544095, 0.942805929, 0.956067764, 0.969329599, 0.982591433, 0.995853268, 0.921020732, 0.807432571, 0.693844411, 0.579368843, 0.465780682, 0.352192521, 0.237716953, 0.124128793, 0.010540632, -0.103934936, -0.217523097, -0.331998665, -0.445586826, -0.559174986, -0.673650554, -0.787238715, -0.900826876, -0.985527893, -0.877412743, -0.768446292, -0.659479841, -0.551364691, -0.442398240, -0.333431789, -0.225316639, -0.116350188, -0.008235037, 0.100731413, 0.209697864, 0.317813015, 0.426779466, 0.535745916, 0.542494893, 0.401926855, 0.260293908, 0.118660960, -0.021907078, -0.163540026, -0.305172974, -0.346485406, -0.186382026, -0.026082911, 0.133847969, 0.294164315, 0.454962288, 0.583598570, 0.406403319, 0.229556966, 0.053517742, -0.123909036, -0.299584892, -0.310343753, -0.102568957, 0.105205838, 0.312980634, 0.520755429, 0.499755271, 0.336260890, 0.173959900, 0.010465520};
FeelixEffect velocity_effect_2 = FeelixEffect(velocity_effect_2_config, data_velocity_effect_2);


uint8_t active_effect = 0;
const float start_position = 0.0;

bool slow = false;


void setup() 
{
  Serial.begin(115200);

  delay(100);

  feelix.init();
}

/* callback function that is called when the velocity effect has completed */
void callback() 
{
  /* reset speed limit to 22.0 rad/s (default) */
  feelix.setVelocityLimit(22.0);

  active_effect += 1;

  /* stop velocity effects */
  velocity_effect.play(false);
  velocity_effect_2.play(false);

  /* toggle between slow and fast effects */
  velocity_effect.scale.y = slow ? 0.5 : 2.0;
  velocity_effect_2.scale.y = slow ? 0.5 : 2.0;
}

void loop() 
{
  /* variables to print sensor data without interrupting the loop */
  const uint16_t loop_interval = 500;
  static uint16_t loop_count = 0;

  /* read angle, velocity and direction
   * this function needs to update at a high frequency without interruptions */
  feelix.run();

  /* functions within the loop that need to be called less frequently: 
   * adapt frequency with loop_interval
   * E.g. for printing values and reading sensors;
   */
  if (loop_count++ > loop_interval) {
    loop_count = 0;

    feelix.blinkStatusLED();

    /* print angle and velocity (values are updated in feelix.run()) */
    Serial.println((String) "angle: " + feelix.angle + 
                            "\tvelocity: " + feelix.velocity + 
                            "\ttemp: " + feelix.temperature + 
                            "\tdriver voltage: " + feelix.driverVoltage +
                            "\tactive effect: " + active_effect);
  }

  if (active_effect == 0) {

    /* start velocity_effect, only executed when effect is not playing */
    velocity_effect.play(true, (long) feelix.current_time);
    
    /* play velocity effect, call every loop to update values based on new angle */
    feelix.playVelocityEffect(velocity_effect, callback);
    
    /* function to write the values of the effects to the motor */
    feelix.move_feelix();

  } else if (active_effect == 1) {

    /* start velocity_effect_2, only executed when effect is not playing */
    velocity_effect_2.play(true, (long) feelix.current_time);
   
    /* play velocity effect, call every loop to update values based on new angle */
    feelix.playVelocityEffect(velocity_effect_2, callback);
    
    /* function to write the values of the effects to the motor */
    feelix.move_feelix();

  } else {
    /* limit speed to 10.0 rad/s when moving back to zero position */
    feelix.setVelocityLimit(10.0);
    /* move back to start position */
    feelix.move_feelix(start_position, MotionControlType::angle);

    /* reset active effect when position has been reached.
       alternate between slow and fast every sequence
     */
    if (feelix.angle >= start_position - 0.01 && feelix.angle <= start_position + 0.01) {
      active_effect = 0;
      slow = !slow;
    }
  }
}
