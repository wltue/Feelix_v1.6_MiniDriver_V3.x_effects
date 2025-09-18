#include "Effect.h"

#include <Arduino.h>
#include <math.h>       /* fmod */





FeelixEffect::FeelixEffect(EffectConfig_s effect, float d[]) {

    delay(100);

    data_size = effect.data_size;
    angle = effect.angle;
    effect_type = effect.effect_type;
    control_type = effect.control_type;
    quality = (float) effect.quality;

    data = new float[data_size]; 

    for (int i = 0; i < data_size; i++) {
        data[i] = d[i]; 
    }
    
    direction.cw = true;
    direction.ccw = true;
    infinite = false;
    position.x = 0.0;
    position.y = 0.0;
    scale.x = 1.0;
    scale.y = 1.0;
    mirror.x = 0;
    mirror.y = 0;
    mirror.middleline_y = 0.0;
    start_angle = VAL_NOT_SET;
    start_time = VAL_NOT_SET;
    enabled = true;
    playing = false;
}




void FeelixEffect::play(bool play, long time) {
    if (play && !playing) {
        enable();
        start_time = time;
        playing = true;
    } else if (!play && playing) {
        disable();
        start_time = VAL_NOT_SET;
        start_angle = VAL_NOT_SET;
        playing = false;
    }
}


void FeelixEffect::enable() {
    enabled = true;
}

void FeelixEffect::disable() {
    enabled = false;
}

bool FeelixEffect::isPlaying() {
    return playing;
}

bool FeelixEffect::isEnabled() {
    return enabled;
}



float FeelixEffect::getValueAtPointer(float value, uint8_t step, uint8_t offset) {
    float dX = value - floor(value);
    int index = (floor(value) * step) + offset;

    float value_1 = data[index];
    float value_2 = data[index + step];

    return ((value_2 - value_1) * dX) + value_1;
}



static float getInfiniteAngle(float angle, float range) {
    angle = fmod(angle, range); 
    if (angle < 0.0) {
        angle += range;
    }
    return angle;
}



bool FeelixEffect::isHapticEffectActive(float angle_deg, float pos, int8_t cw, int range) {

    if ((cw == 1 && !direction.cw) || (cw == -1 && !direction.ccw)) {  return false; }

    if (effect_type == Effect_type::INDEPENDENT) { return true; } 

    if (infinite) { angle_deg = getInfiniteAngle(angle_deg, range * scale.x); }

    return angle_deg >= pos && angle_deg <= pos + (angle * scale.x) ? true : false;
}



int FeelixEffect::isVelocityEffectActive(float angle_rad, long time) {
    if (start_time != VAL_NOT_SET) {

        if (start_angle == VAL_NOT_SET) {
            start_angle = angle_rad;
        }

        if (infinite) { return 1; } 
        
        if (time >= start_time && time <= (start_time + (long) (angle * scale.x))) {
            return 1;
        } else {
            start_angle = VAL_NOT_SET;
            if (time > (start_time + (long) (angle * scale.x))) {
                start_time = VAL_NOT_SET;
                return 2;
            }
            return 0;
        }
    } 
    return 0;
}

float FeelixEffect::getArrayPointerValue(float position, float angle_deg, uint16_t range) {
    if (infinite) { angle_deg = getInfiniteAngle(angle_deg, range * scale.x); }

    float multiply = control_type == Control_type::POSITION ? 2.0 : 1.0;
    float angle_ptr_offset = ((angle_deg - position) * (1.0 / scale.x) / quality); 

    if (effect_type == Effect_type::INDEPENDENT) {
    
        if (angle_ptr_offset < 0.0) { angle_ptr_offset = 0; }
        else if (angle_ptr_offset > (data_size / multiply) - 1) { angle_ptr_offset = (data_size / multiply) - 1; }
    } else {
        if (angle_ptr_offset < 0.0) { angle_ptr_offset *= -1; }
    }
    
    return angle_ptr_offset;
}

static long getInfiniteTime(long ms, float duration) {
    ms %= (long) duration; 
    if (ms < 0) {
        ms += (long) duration;
    }
    return ms;
}

float FeelixEffect::getPointerValueVelocityEffect(long ms) {

    if (infinite) { 
        ms = getInfiniteTime(ms - start_time, angle * scale.x); 
    } else {
        ms -= start_time;
    }

    float offset = (float) ms * (1.0 / scale.x) / quality; 

    return offset;
}

float FeelixEffect::getEffectVoltage(float value) {
    return value * scale.y + position.y;
}


float FeelixEffect::getVelocityOverTime(float value) {
    return value * scale.y + position.y;
}


float FeelixEffect::getAngleOverTime(float value) {
    return (value * scale.y + position.y) + start_angle;
}


void FeelixEffect::mirrorVertical(float data_input[], int size) {
  for (int i = 0; i < size; i++) {
    data[i] = data_input[size - 1 - i];
  }
}

void FeelixEffect::mirrorHorizontal(float data_input[], int size) {
  for (int i = 0; i < size; i++) {
    data[i] = 0.0 - data_input[i];
    if (control_type == Control_type::POSITION) {
        data[i] += 1;
    }
  }
}
