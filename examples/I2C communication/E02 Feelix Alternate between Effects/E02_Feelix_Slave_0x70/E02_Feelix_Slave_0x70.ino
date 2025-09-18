/*
    Feelix example code package '02 Feelix Alternate between Effects'
    'E02_Feelix_Slave_0x70.ino'
    Version 20250918
    Created by: a.v.oosterhout@tue.nl 2025/2026

    Example code to send analog sensor data and select Feelix effects
    with a ESP32 Master board to one Slave Feelix through I2C communication.

    Upload this 'E02_Feelix_Slave_0x70.ino' code to Feelix controller board.
    Upload the 'E02_ESP32_Master.ino' code to ESP32 Master controller.

    Arduino Hardware setup: Generic F401RETx
    More info: https://docs.feelix.xyz/uploading-files/setting-up-stm32

    Always keep Feelix_MS_package.h same for Master and Slaves.

    Warning: Uses a modified library of SerialTransfer
    https://github.com/tommag/SerialTransfer/tree/i2c-request
*/

#include <Feelix.h>
#include "Feelix_MS_package.h"

// Debug to virtual comm port Enable (true) or Disable (false)
#define DEBUG true

// Define the Slave Address:
// !needs to be similar to slave address specified in Master code!
#define I2C_SLAVE_ADDRESS I2C_SLAVE_0_ADDRESS

// Initialize Feelix
Feelix feelix = Feelix();

float variable_target;

/* Feelix effect */

// The mode is can be updated based on sensor values or through I2C communication
int8_t variable_feelixEffectMode;

// Variables to trigger different effects
const float start_position = 0.0;
bool target_position_reached = false;
const float target_position = 360.0;

// initialize effects
EffectConfig_s velocity_effect_config{
    .data_size = 39,
    .angle = 1900.0,
    .quality = 50,
    .effect_type = Effect_type::NOTSET,
    .control_type = Control_type::VELOCITY};

float data_velocity_effect[] = {0.4, 0.421930712, 0.629039512, 0.894060032, 0.710566161, 0.779037123, 0.799908945, 0.760426118, 0.641906967, 0.440053119, 0.173911728, -0.112390448, -0.369818486, -0.568972266, -0.702936269, -0.776986255, -0.799999625, -0.769220739, -0.667949720, -0.488878603, -0.241135732, 0.036209555, 0.285494146, 0.466127080, 0.568262685, 0.599999234, 0.577934856, 0.505729440, 0.377929191, 0.200979469, 0.002474856, -0.175598100, -0.304512257, -0.377294017, -0.399998069, -0.370054414, -0.289393446, -0.166375320, -0.0};
FeelixEffect velocity_effect = FeelixEffect(velocity_effect_config, data_velocity_effect);


EffectConfig_s bump_lib_config{
    .data_size = 50,
    .angle = 120,
    .quality = 5,
    .effect_type = Effect_type::DEPENDENT,
    .control_type = Control_type::POSITION};

float data_bump_lib[] = {-0.362436362, 0.0, -0.397558113, 0.033985398, -0.408459434, 0.098711278, -0.411726022, 0.185617770, -0.404538423, 0.291391915, -0.391106777, 0.401909030, -0.365721557, 0.507018542, -0.331792067, 0.598503590, -0.286210671, 0.673098857, -0.225562147, 0.731067431, -0.162736664, 0.769335491, -0.093687112, 0.791970201, 0.0, 0.799975852, 0.074476836, 0.794125305, 0.153987833, 0.774500160, 0.227520262, 0.738558340, 0.287550988, 0.684574980, 0.335574763, 0.612022316, 0.368372644, 0.524378006, 0.388518506, 0.419997326, 0.399189361, 0.309056731, 0.401174143, 0.203858632, 0.398715347, 0.111885261, 0.388449477, 0.043303258, 0.358331666, 0.002202121};
FeelixEffect bump_lib = FeelixEffect(bump_lib_config, data_bump_lib);


EffectConfig_s zigzag_spring_config{
    .data_size = 6,
    .angle = 100,
    .quality = 20,
    .effect_type = Effect_type::INDEPENDENT,
    .control_type = Control_type::TORQUE};

float data_zigzag_spring[] = {1.0, 0.4, 0.8, 0.2, 0.6, 0.0};
FeelixEffect zigzag_spring = FeelixEffect(zigzag_spring_config, data_zigzag_spring);

// Mirrored copy of the effect 
FeelixEffect zigzag_spring_mirrored = FeelixEffect(zigzag_spring_config, data_zigzag_spring);


/* Functions */

// Function print Recieved package data from the Master
void printRecievedPackage()
{
    if (DEBUG && false)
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
     callBack_PacketID_1,
     callBack_PacketID_2};

// Master Recieved callback: PacketID 0: set FOC Motion Control Type
// define_sendDatum_motionControlType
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
        Serial.print(
            (String) "PacketID_0: struct_Feelix_Comm_Master_Transmit.Command_Byte" +
            struct_Feelix_Comm_Master_Transmit.Command_Byte);
        Serial.println();
    }

    feelix.toggleLED(STM32_LED_ORANGE);
}

// Master Recieve callback: PacketID 1: set FOC target variable (float)
// define_sendDatum_target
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
    if (DEBUG && false)
    {
        Serial.print(
            (String) "PacketID_1: variable_target" +
            variable_target);
        Serial.println();
    }

    updateFeelixEffectScale(variable_target);

    // toggle orange LED when data is coming in
    feelix.toggleLED(STM32_LED_ORANGE);
}

// Master Recieve callback: PacketID 2: set Feelix Effect
// define_SendDatum_effectNumber
void callBack_PacketID_2()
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

    // Change Feelix Effect mode
    if (variable_feelixEffectMode == 0)
    {
        if (DEBUG)
        {
            Serial.println("Mode 1");
        }
        variable_feelixEffectMode = 1;
    }
    else
    {
        // start effect when mode = 1
        // and Feelix has reached the effect start position and the effect is not playing
        if (DEBUG)
        {
            Serial.println("Mode 0");
        }
        variable_feelixEffectMode = 0;
    }
}

// Return data to Master on Master recieve request
void callback_I2C_Request()
{
    struct_Feelix_Comm_Slave_Return.MessageCount++;

    // return send to master
    feelix.transfer.replyWithDatum(
        struct_Feelix_Comm_Slave_Return,          // data struct
        (I2C_SLAVE_ADDRESS - I2C_SLAVE_0_ADDRESS) // packetID
    );
}

void updateFeelixEffectScale(int potmeter)
{
    uint8_t scale = map(potmeter, 0, 4096, 0, 100);

    bump_lib.scale.y = (float)scale / 100;
    velocity_effect.scale.y = (float)scale / 100;
}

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

    /* Copy zero_electric_angle and sensor_direction from the microcontroller settings window
     * in Feelix to avoid performing motor calibration.
     * Set variables before feelix.init() as this function will start the calibration when values are unknown.
     */
    // feelix.bldc->sensor_direction = Direction::CCW;
    // feelix.bldc->zero_electric_angle = 1.7134552001953125;

    // Initialize Feelix as SLAVE for two way communication
    feelix.init(
        State::I2C_SLAVE,
        I2C_SLAVE_ADDRESS);

    // Change the rotational direction of the sensor in relation to the motor
    feelix.sensor_dir = Direction::CCW;

    // Bind request handler
    // Handler fires when Master requests data to the Slave
    feelix.onRequestI2C(&callback_I2C_Request);
  
    velocity_effect.infinite = true;
    zigzag_spring_mirrored.position.y = -1.0;

    variable_target = 0.0;
    variable_feelixEffectMode = 0;
}

void loop()
{
    const uint16_t loop_interval = 2000;
    static uint16_t loop_count = 0;

    /* read angle, velocity and direction
     * this function needs to update at a high frequency without interruptions */
    feelix.run();

    /* functions within the loop that need to be called less frequently:
     * adapt frequency with loop_interval
     * E.g. for printing values and reading sensors;
     */
    if (loop_count++ > loop_interval)
    {
        loop_count = 0;

        feelix.blinkStatusLED();
        // feelix.readTemperature();

        /* print angle and velocity (values are updated in feelix.run()
         * and feelix.move_feelix()) */
        Serial.println((String) 
            "angleDeg: " + feelix.angleDeg + 
            "\tvelocity: " + feelix.velocity + 
            "\ttemp: " + feelix.temperature + 
            "\tdriver voltage: " + feelix.driverVoltage + 
            "\t" + variable_feelixEffectMode);
    }

    if (variable_feelixEffectMode == 0)
    {
        /* play haptic effect,
         * this function should be called each loop to update the target value
         * based on motor position
         * the effect (bump_lib) will be played every 120 degrees from 0 - 360
         */

        //turn off velocity effect
        if (velocity_effect.isPlaying())
        {
            velocity_effect.play(false);
        }

        for (int i = 0; i < 3; i++)
        {
            feelix.playHapticEffectAtAngle(bump_lib, i * 120);
        }

        feelix.playHapticEffectAtAngle(zigzag_spring, -100.0);
        feelix.playHapticEffectAtAngle(zigzag_spring_mirrored, 360.0);
    }

    if (variable_feelixEffectMode == 1)
    {
        /* play velocity effect, call every loop to update values based on new angle
         * when end position is reached, the move_back function will be called.
         * replace with your own callback function or remove callback (optional).
         */

  
        velocity_effect.play(true, feelix.current_time);
        
        feelix.playVelocityEffect(velocity_effect);
    }

    // function to write the values of the effects to the motor
    feelix.move_feelix();
}
