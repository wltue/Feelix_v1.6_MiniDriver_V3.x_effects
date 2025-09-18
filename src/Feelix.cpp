#include <Feelix.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>


#define _VEL_LIMIT_PROTECTION  700.0


bool PROCESSING = false;

uint16_t CURRENT_ARRAY_INDEX = 0;
bool BREAK_LOOP = false;

    /* initialize motor */
BLDCMotor _bldc = BLDCMotor(7);

DRV8316Driver6PWM _driver =
    DRV8316Driver6PWM(
        STM32_INHA,
        STM32_INLA,
        STM32_INHB,
        STM32_INLB,
        STM32_INHC,
        STM32_INLC,
        STM32_SPI1_CS_DRV,
        false);

MagneticSensorSPI _sensor = MagneticSensorSPI(AS5147_SPI, STM32_SPI3_CS_ENC);


  
Feelix::Feelix() {
    bldc = &_bldc;
    sensor = &_sensor;
    driver = &_driver;
    control_type = Control_type::UNDEFINED;
    range = 360;
    start_time_main = VAL_NOT_SET;
    sensor_dir = Direction::CW;
    sensor_offset = 0;
}


void Feelix::resetVariables() {
    target = 0.0;
    voltage = 0.0;
    control_type = Control_type::UNDEFINED;        
}

void Feelix::resetTime() {
    start_time_main = millis();
}


void Feelix::run() {
    
    angle = getAngle();

    if (control_type != Control_type::MOVE_TO) {
        resetVariables();    
    } 

    if (start_time_main != (unsigned long) VAL_NOT_SET) {
        current_time = millis() - start_time_main;    
    } else {
        current_time = millis();
    }

    readTemperature();
}


float Feelix::getAngle() {
  sensor->update();
//   angle = sensor->getAngle() * sensor_dir + sensor_offset; //(180 / 3.14159);
//   velocity = sensor->getVelocity() * sensor_dir;
  angle = bldc->shaftAngle() * sensor_dir * transmissionFactor + sensor_offset; //(180 / 3.14159);
  velocity = bldc->shaftVelocity() * sensor_dir;
  angleDeg = getAngleDeg();
  rotation_dir = getDirection();
  return angle;
}


float Feelix::getAngleDeg() {
  angleDeg = angle * _PI_DEG;
  return angleDeg;
}


void Feelix::move_feelix(float targetValue, MotionControlType controlType) {
    bldc->loopFOC();

    if (targetValue == VAL_NOT_SET) {

        switch(control_type) {
            case Control_type::MOVE_TO:  {
            
                bldc->controller = MotionControlType::angle;            
                //bldc->move(target * sensor_dir); 
                bldc->move(target * sensor_dir - sensor_offset); 
            }
            break;
            case Control_type::POSITION: {
                driver->voltage_limit = voltage;
                bldc->controller = MotionControlType::angle;
                //bldc->move(angle + (target * sensor_dir));
                bldc->move(bldc->shaft_angle + (target * (1.0 / transmissionFactor) * sensor_dir) - sensor_offset);
            }
            break;

            case Control_type::TORQUE:  {
                bldc->controller = MotionControlType::torque;
                bldc->move(target * sensor_dir);
            } 
            break;

            case Control_type::VELOCITY:  {
                bldc->controller = MotionControlType::velocity;
                bldc->move(target * sensor_dir); 
            }
            break;

            case Control_type::VELOCITY_ANGLE:  {
                bldc->controller = MotionControlType::angle;
                //bldc->move(target * sensor_dir + sensor_offset);
                bldc->move(bldc->shaft_angle + (target * (1.0 / transmissionFactor) * sensor_dir) - sensor_offset);
            } 
            break;

            default: {
                bldc->controller = MotionControlType::torque;
                bldc->move(0.0);
            }
        }

    } else {

        bldc->controller = controlType;

        switch(controlType) {
            case (MotionControlType::torque || MotionControlType::velocity): {
                bldc->move(targetValue * sensor_dir);
            }
            break;    
            case MotionControlType::angle: {
                bldc->move((targetValue * (1.0 / transmissionFactor) * sensor_dir) - sensor_offset);
            }
            break; 
            default: {
                bldc->controller = MotionControlType::torque;
                bldc->move(0.0);
            }       
        }
        
    }
    return;
    
}




void Feelix::setTarget(float _angleDeg) {
    bldc->controller = MotionControlType::angle;
    target = _angleDeg * _DEG_PI;
}


void Feelix::setRange(float rangeMin, float rangeMax, bool updateStartPos) {
    if (updateStartPos) {
        sensor_offset = rangeMin * _DEG_PI;
        start_pos = 0.0;
        range = rangeMax - rangeMin;
    } else {
        start_pos = rangeMin;
        range = rangeMax;
    }
}


void Feelix::setVoltageLimit(float limit) {
    bldc->voltage_limit = limit;
    driver->voltage_limit = limit;
    if (driver->voltage_power_supply < limit) {
        driver->voltage_power_supply = limit;
    }
    
}

void Feelix::setVelocityLimit(float limit) {
    bldc->velocity_limit = limit;
}


void Feelix::playHapticEffectAtAngle(FeelixEffect effect, float angle_deg) {

    if (constrain_range && (angleDeg <= (start_pos) || angleDeg > ((start_pos + range)))) {
        resetVariables();
    } else {
        if (effect.enabled && effect.isHapticEffectActive(angle * _PI_DEG, angle_deg, rotation_dir, range - start_pos)) {
        
            switch(effect.control_type) {
                case Control_type::POSITION: 
                    if (control_type == Control_type::UNDEFINED || control_type == Control_type::POSITION) {
                        control_type = Control_type::POSITION;
                        float value = effect.getArrayPointerValue(angle_deg, angle * _PI_DEG, (range - start_pos));
                        target += effect.getValueAtPointer(value, 2, 0) * effect.scale.x + effect.position.x;
                        voltage += (effect.getEffectVoltage(effect.getValueAtPointer(value, 2, 1)) * driver->voltage_power_supply); 
                    }                 
                    break;

                case Control_type::TORQUE: 
                    if (control_type == Control_type::UNDEFINED || control_type == Control_type::TORQUE) {
                        control_type = Control_type::TORQUE;
                        float value = effect.getArrayPointerValue(angle_deg, angle * _PI_DEG, (range - start_pos));
                        target += (effect.getEffectVoltage(effect.getValueAtPointer(value, 1, 0)) * driver->voltage_power_supply); 
                        driver->voltage_limit = driver->voltage_power_supply;
                    }
                    break;    

                default:
                return;        
            }
        }
    }
}






void Feelix::playVelocityEffect(FeelixEffect effect, void (*callback)()) {
    
    if (constrain_range && (angleDeg <= start_pos || angleDeg > (start_pos + range))) {
        resetVariables();
    } else {
        if (effect.enabled) {
            int isVelocityActive = effect.isVelocityEffectActive(angle, current_time);

            if (isVelocityActive == 1) {
        
                switch(effect.control_type) {
                    case Control_type::VELOCITY: 
                        if (control_type == Control_type::UNDEFINED || control_type == Control_type::VELOCITY) {
                            control_type = effect.control_type;
                            float value = effect.getPointerValueVelocityEffect(current_time);
                            target = (effect.getVelocityOverTime(effect.getValueAtPointer(value, 1, 0)) * bldc->velocity_limit); 
                            driver->voltage_limit = driver->voltage_power_supply;
                        }
                        break;

                    case Control_type::VELOCITY_ANGLE: 
                        if (control_type == Control_type::UNDEFINED || control_type == Control_type::VELOCITY_ANGLE) {
                            control_type = effect.control_type;
                        float value = effect.getPointerValueVelocityEffect(current_time);
                        target = effect.getAngleOverTime(effect.getValueAtPointer(value, 1, 0)); 
                        driver->voltage_limit = driver->voltage_power_supply;
                    }
                    break;   

                    default:
                        return;          
                }
            } else if (isVelocityActive == 2) {   
                effect.playing = false; 
                (*callback)(); 
            }
            return;
        } 
        return;
    }
}


void Feelix::stop() {
    resetVariables();  
    bldc->controller = MotionControlType::torque;
    move_feelix();
}





Direction Feelix::getDirection() {

    return velocity > 0.0 ? Direction::CW : velocity < 0.0 ? Direction::CCW : Direction::UNKNOWN;
}



void Feelix::blinkStatusLED() {
    if (millis() - last_blink_time_pink > BLINK_INTERVAL) {
        last_blink_time_pink = millis();
        PINK_LED_STATE = !PINK_LED_STATE;  

        if (PINK_LED_STATE) {
            digitalWrite(STM32_LED_PINK, LOW);  
        } else if (!PINK_LED_STATE) {
            digitalWrite(STM32_LED_PINK, HIGH);  
        }
    }
}


void Feelix::toggleLED(uint8_t TOGGLE_LED) {

    if (TOGGLE_LED == STM32_LED_ORANGE) {
        ORANGE_LED_STATE = !ORANGE_LED_STATE;
        digitalWrite(TOGGLE_LED, ORANGE_LED_STATE ? HIGH : LOW);  
    } else if (TOGGLE_LED == STM32_LED_ORANGE) {
        PINK_LED_STATE = !PINK_LED_STATE;
        digitalWrite(TOGGLE_LED, PINK_LED_STATE ? HIGH : LOW);
    }  
      
}





void Feelix::readTemperature() {


    if (millis() - last_temp_read_time > TEMP_READ_INTERVAL) {
        last_temp_read_time = millis();

        temperature = temperatureSensor->getTemperature();
        driverVoltage = calculateDriverVoltage();

        if (temperature > 65.0) {   
            bldc->move(0.0);
            digitalWrite(STM32_LED_ORANGE, HIGH); 

            Serial.println((String) "Feelix shut down due to high temperature " + temperature); 
        } 
    }
}




float Feelix::calculateDriverVoltage() {
  return (((float)(analogRead(STM32_Vm_b_adc) + 8)) * 0.00732421875);
}


