// test git

#ifndef Feelix_h
#define Feelix_h


#include <FeelixConfig.h>


enum State {
    NO_COMMUNICATION  = 0, 
    SPI_MASTER        = 1,
    SPI_SLAVE         = 2,
    I2C_MASTER        = 3,
    I2C_SLAVE         = 4,
};

enum I2C_SPEED {
  STANDARD_MODE   = 100000,
  FAST_MODE       = 400000
};

enum SPI_SPEED {
  SPI_STANDARD_MODE   = 100000,
  SPI_FAST_MODE       = 400000
};


class Feelix
{
  public:

    Feelix();

    void init(State _state = State::NO_COMMUNICATION, uint8_t I2C_ADDRESS = 0x70);
    
    void setI2C_CLK(I2C_SPEED i2c_speed);
    void setSPI_CLK(SPI_SPEED spi_speed);


    void move_feelix(float targetValue = VAL_NOT_SET, MotionControlType controlType = MotionControlType::torque);
    void setTarget(float _angleDeg);
    //void move_to(float position, float speed, float threshold = 0.2);


    void run();
    void playHapticEffectAtAngle(FeelixEffect effect, float angleDeg);
    void playVelocityEffect(FeelixEffect effect, void (*callback)() = NULL);
    void stop();

    //bool isMoving();
    void setRange(float rangeMin, float rangeMax, bool updateStartPos = true);
    void setVoltageLimit(float limit);
    void setVelocityLimit(float limit);
    void resetTime();
    


    BLDCMotor* bldc;
    DRV8316Driver6PWM* driver;
    MagneticSensorSPI* sensor;

    float angle;
    float angleDeg;
    float angle_precision_threshold;
    Direction sensor_dir;
    Direction rotation_dir;
    float sensor_offset = 0.0;
    float velocity = 0.0;

    float target = 0.0;
    float voltage = 0.0;

    float range = 360.0;
    float start_pos = 0.0;
    bool constrain_range = false;

    unsigned long current_time = 0;
    unsigned long start_time_main = VAL_NOT_SET;
    
    float transmissionFactor = 1.0;  // teeth driven gear / teeth driving gear

    //bool MOVING = false;
    float driverVoltage = 0.0;

    State state = State::NO_COMMUNICATION;
    uint8_t address;
    I2CTransfer transfer;
    configST config;
    void onRequestI2C(void (*handler)());

    void blinkStatusLED();
    void toggleLED(uint8_t LED);

    long last_blink_time_pink;
    long last_blink_time_orange;
    bool PINK_LED_STATE = 0;
    bool ORANGE_LED_STATE = 0;

    float temperature;
    
  private: 

    float getAngle();
    float getAngleDeg();
    Direction getDirection();

    void initSPI_EXT();
    void initI2C_EXT();
    void DRV_SPI_initialize();

    LM75* temperatureSensor;
    void readTemperature(); 
    float calculateDriverVoltage();
    void resetVariables();
    long last_temp_read_time;
    Control_type control_type = Control_type::UNDEFINED;   
    
    I2C_SPEED I2C_CLK_FREQUENCY = I2C_SPEED::STANDARD_MODE;
    SPI_SPEED SPI_CLK_FREQUENCY = SPI_SPEED::SPI_FAST_MODE; 

};




#endif
