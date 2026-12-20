#ifndef __WAVE_H
#define __WAVE_H

#include "lcd.h"
#include "mpu6050_soft.h"

// 波形显示通道
#define WAVE_AX  0
#define WAVE_AY  1
#define WAVE_AZ  2
#define WAVE_GX  3
#define WAVE_GY  4
#define WAVE_GZ  5

// Ax区域定义 (Y:48-96, X:0-140)
#define WAVE_AX_X_MIN  185
#define WAVE_AX_X_MAX  320
#define WAVE_AX_Y_MIN  48
#define WAVE_AX_Y_MAX  96
#define WAVE_AX_HEIGHT (WAVE_AX_Y_MAX - WAVE_AX_Y_MIN)
#define WAVE_AX_WIDTH  (WAVE_AX_X_MAX - WAVE_AX_X_MIN)

// Gx区域定义 (Y:48-96, X:145-320)
#define WAVE_GX_X_MIN  0
#define WAVE_GX_X_MAX  175
#define WAVE_GX_Y_MIN  48
#define WAVE_GX_Y_MAX  96
#define WAVE_GX_HEIGHT (WAVE_GX_Y_MAX - WAVE_GX_Y_MIN)
#define WAVE_GX_WIDTH  (WAVE_GX_X_MAX - WAVE_GX_X_MIN)

// Ay区域定义 (Y:120-168, X:0-140)
#define WAVE_AY_X_MIN  185
#define WAVE_AY_X_MAX  320
#define WAVE_AY_Y_MIN  120
#define WAVE_AY_Y_MAX  168
#define WAVE_AY_HEIGHT (WAVE_AY_Y_MAX - WAVE_AY_Y_MIN)
#define WAVE_AY_WIDTH  (WAVE_AY_X_MAX - WAVE_AY_X_MIN)

// Gy区域定义 (Y:120-168, X:145-320)
#define WAVE_GY_X_MIN  0
#define WAVE_GY_X_MAX  175
#define WAVE_GY_Y_MIN  120
#define WAVE_GY_Y_MAX  168
#define WAVE_GY_HEIGHT (WAVE_GY_Y_MAX - WAVE_GY_Y_MIN)
#define WAVE_GY_WIDTH  (WAVE_GY_X_MAX - WAVE_GY_X_MIN)

// Az区域定义 (Y:192-240, X:0-140)
#define WAVE_AZ_X_MIN  185
#define WAVE_AZ_X_MAX  320
#define WAVE_AZ_Y_MIN  192
#define WAVE_AZ_Y_MAX  240
#define WAVE_AZ_HEIGHT (WAVE_AZ_Y_MAX - WAVE_AZ_Y_MIN)
#define WAVE_AZ_WIDTH  (WAVE_AZ_X_MAX - WAVE_AZ_X_MIN)

// Gz区域定义 (Y:192-240, X:145-320)
#define WAVE_GZ_X_MIN  0
#define WAVE_GZ_X_MAX  175
#define WAVE_GZ_Y_MIN  192
#define WAVE_GZ_Y_MAX  240
#define WAVE_GZ_HEIGHT (WAVE_GZ_Y_MAX - WAVE_GZ_Y_MIN)
#define WAVE_GZ_WIDTH  (WAVE_GZ_X_MAX - WAVE_GZ_X_MIN)

// 每个区域的点数
#define WAVE_POINTS_PER_AREA 140

void Wave_Init(void);
void Wave_Update(MPU6050_t *data);
void Wave_SetChannel(uint8_t ch);
uint8_t Wave_GetChannel(void);
void Switch_Wave_Channel(void);
void Wave_UpdateAll(MPU6050_t *data);
void Wave_InitAll(void);

#endif
