#ifndef COMMANDS_h
#define COMMANDS_h



#define GET_ANGLE           0x001      // Get angle
#define GET_VELOCITY        0x002      // Get velocity

#define SET_CNTRL_TYPE      0x003
#define SET_TARGET          0x004

#define SET_PID_ANGLE_P     0x0A1
#define SET_PID_ANGLE_I     0x0A2 
#define SET_PID_ANGLE_D     0x0A3 

#define SET_PID_VEL_P       0x0F1
#define SET_PID_VEL_I       0x0F2 
#define SET_PID_VEL_D       0x0F3

#define PLAY_EFFECT         0x331      // start velocity effect
#define STOP_EFFECT         0x335      // stop velocity effect

#define ENABLE_EFFECT       0x338      // start velocity effect
#define DISABLE_EFFECT      0x341      // stop velocity effect

#define ENABLE_ALL_EFFECTS  0x346      // start velocity effect
#define DISABLE_ALL_EFFECTS 0x352      // stop velocity effect

#define SCALE_X             0x0C1
#define SCALE_Y             0x0C2

#define DIRECTION_CW        0x0D1
#define DIRECTION_CCW       0x0D2




#endif