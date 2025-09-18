#ifndef FEELIXEFFECT_H
#define FEELIXEFFECT_H

#include <Arduino.h>

#define MAX_NR_OF_COPIES  20
#define VAL_NOT_SET -12345


struct df {
    float x;
    float y;
};

struct db {
    bool x;
    bool y;
    float middleline_y;
};

struct dir {
    bool cw;
    bool ccw;
};


enum Effect_type {
    INDEPENDENT  = 0, 
    DEPENDENT    = 1,
    NOTSET       = -12345 
};

enum Control_type {
    POSITION        = 3, 
    TORQUE          = 2,
    VELOCITY        = 1,
    VELOCITY_ANGLE  = 4,
    MOVE_TO         = 5,
    UNDEFINED       = -12345   //not yet known or invalid state
};

struct EffectConfig_s {
    int data_size;
    float angle;
    float quality;
    Effect_type effect_type;
    Control_type control_type;
};





class FeelixEffect {

    public:
        FeelixEffect(EffectConfig_s effect, float d[]);

        bool isHapticEffectActive(float angle_deg, float position, int8_t cw, int range);
        int isVelocityEffectActive(float angle_rad, long time);

        float getValueAtPointer(float value, uint8_t step, uint8_t offset);
        float getArrayPointerValue(float position, float angle_deg, uint16_t range);
        float getPointerValueVelocityEffect(long ms);

        float getEffectVoltage(float value);  
        float getVelocityOverTime(float value);
        float getAngleOverTime(float value);

        void mirrorVertical(float data_input[], int size);
        void mirrorHorizontal(float data_input[], int size);

        void play(bool play, long time = millis());
        void enable();
        void disable();

        bool isPlaying();
        bool isEnabled();
        
        long start_time;
        float start_angle;

        bool infinite;
        float angle;
        dir direction;
        df position;
        df scale;
        db mirror;
        Control_type control_type;
        bool playing;
        bool enabled; 
        
    private: 
        
        float* data;
        int data_size;
        Effect_type effect_type; 
        float quality;  
};






#endif
