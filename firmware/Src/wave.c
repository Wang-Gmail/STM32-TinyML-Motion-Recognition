#include "wave.h"
#include "lcd.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

// 波形参数 - 单通道全屏显示使用
#define WAVE_POINTS  280
#define WAVE_X_MIN   20
#define WAVE_Y_MIN   48     // 从Line2开始，留出Line1显示数据
#define WAVE_Y_MAX   240    // 到屏幕底部
#define WAVE_HEIGHT  (WAVE_Y_MAX - WAVE_Y_MIN)
#define WAVE_STEP    4      // 单通道模式：每次更新波形向前移动的步长（越大移动越快）

// 六轴模式波形步长参数
#define WAVE_STEP_ALL 4     // 六轴模式：每次更新波形向前移动的步长

// 波形缓存 - 原有单通道显示用
static float wave_buf[WAVE_POINTS];
static u8 last_y[WAVE_POINTS];
static uint8_t current_channel = WAVE_AX;
static uint8_t first_draw = 1;

// 六通道波形缓存
static float wave_buf_all[6][WAVE_POINTS_PER_AREA];
static u8 last_y_all[6][WAVE_POINTS_PER_AREA];
static uint8_t first_draw_all[6] = {1, 1, 1, 1, 1, 1};

// 区域信息结构体
typedef struct {
    u16 x_min;
    u16 x_max;
    u8 y_min;
    u8 y_max;
    u8 height;
    u16 width;
} WaveArea_t;

// 区域配置
static const WaveArea_t wave_areas[6] = {
    {WAVE_AX_X_MIN, WAVE_AX_X_MAX, WAVE_AX_Y_MIN, WAVE_AX_Y_MAX, WAVE_AX_HEIGHT, WAVE_AX_WIDTH}, // AX
    {WAVE_AY_X_MIN, WAVE_AY_X_MAX, WAVE_AY_Y_MIN, WAVE_AY_Y_MAX, WAVE_AY_HEIGHT, WAVE_AY_WIDTH}, // AY
    {WAVE_AZ_X_MIN, WAVE_AZ_X_MAX, WAVE_AZ_Y_MIN, WAVE_AZ_Y_MAX, WAVE_AZ_HEIGHT, WAVE_AZ_WIDTH}, // AZ
    {WAVE_GX_X_MIN, WAVE_GX_X_MAX, WAVE_GX_Y_MIN, WAVE_GX_Y_MAX, WAVE_GX_HEIGHT, WAVE_GX_WIDTH}, // GX
    {WAVE_GY_X_MIN, WAVE_GY_X_MAX, WAVE_GY_Y_MIN, WAVE_GY_Y_MAX, WAVE_GY_HEIGHT, WAVE_GY_WIDTH}, // GY
    {WAVE_GZ_X_MIN, WAVE_GZ_X_MAX, WAVE_GZ_Y_MIN, WAVE_GZ_Y_MAX, WAVE_GZ_HEIGHT, WAVE_GZ_WIDTH}  // GZ
};

// 画一个点
void LCD_DrawPoint(u8 x, u16 y, u16 color)
{
    LCD_SetCursor(x, y);
    LCD_WriteRAM_Prepare();
    LCD_WriteRAM(color);
}

// 画线（两点之间，支持任意方向）
void LCD_DrawLine2(u8 x1, u16 y1, u8 x2, u16 y2, u16 color)
{
    int dx = abs((int)x2 - (int)x1);
    int dy = abs((int)y2 - (int)y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    int e2;
    
    while(1)
    {
        LCD_DrawPoint(x1, y1, color);
        
        if(x1 == x2 && y1 == y2) break;
        
        e2 = 2 * err;
        if(e2 > -dy)
        {
            err -= dy;
            x1 += sx;
        }
        if(e2 < dx)
        {
            err += dx;
            y1 += sy;
        }
    }
}

// 初始化
void Wave_Init(void)
{
    uint16_t i;
    u8 mid_y = (WAVE_Y_MIN + WAVE_Y_MAX) / 2;
    
    for(i = 0; i < WAVE_POINTS; i++)
    {
        wave_buf[i] = 0;
        last_y[i] = mid_y;
    }
    first_draw = 1;
}

// 初始化所有通道
void Wave_InitAll(void)
{
    uint16_t i, ch;
    
    for(ch = 0; ch < 6; ch++)
    {
        u8 mid_y = (wave_areas[ch].y_min + wave_areas[ch].y_max) / 2;
        
        for(i = 0; i < WAVE_POINTS_PER_AREA; i++)
        {
            wave_buf_all[ch][i] = 0;
            last_y_all[ch][i] = mid_y;
        }
        first_draw_all[ch] = 1;
    }
    
//    // 显示通道名称标签
//    u8 label_buf[20];
//    sprintf((char*)label_buf, "Ax      Gx");
//    LCD_DisplayStringLine(Line3, label_buf);
//    sprintf((char*)label_buf, "Ay      Gy");
//    LCD_DisplayStringLine(Line5, label_buf);
//    sprintf((char*)label_buf, "Az      Gz");
//    LCD_DisplayStringLine(Line7, label_buf);
}

// 设置通道
void Wave_SetChannel(uint8_t ch)
{
    if(ch <= WAVE_GZ)
    {
        current_channel = ch;
        Wave_Init();
    }
}

// 获取当前通道
uint8_t Wave_GetChannel(void)
{
    return current_channel;
}

// 数据映射到Y坐标（屏幕X方向）- 原有函数
static u8 DataToY(float data, float min_val, float max_val)
{
    if(data > max_val) data = max_val;
    if(data < min_val) data = min_val;
    
    float ratio = (data - min_val) / (max_val - min_val);
    u8 y = WAVE_Y_MAX - (u8)(ratio * WAVE_HEIGHT);
    
    return y;
}

// 数据映射到指定区域的Y坐标（方法三：扩大映射范围使波形变宽）
static u8 DataToYArea(float data, float min_val, float max_val, const WaveArea_t *area)
{
    // 扩大数据范围以减少波形尖锐度
    // 对于加速度计数据（范围较小），扩大范围因子
    if(fabs(max_val) <= 10.0f) { // 加速度计范围判断
        // 扩大加速度计数据范围，使变化更平缓
        float expanded_min = min_val * 1.5f; // 扩大到原来的1.5倍
        float expanded_max = max_val * 1.5f;
        
        if(data > expanded_max) data = expanded_max;
        if(data < expanded_min) data = expanded_min;
        
        float ratio = (data - expanded_min) / (expanded_max - expanded_min);
        // 使用85%的区域高度，提高波形占比
        u8 y = area->y_max - (u8)(ratio * (area->height * 0.85f) + area->height * 0.075f);
        
        return y;
    }
    else { // 陀螺仪数据
        // 陀螺仪数据范围已经很大，使用相对压缩的方式
        float compressed_min = min_val * 0.8f; // 略微缩小范围
        float compressed_max = max_val * 0.8f;
        
        if(data > compressed_max) data = compressed_max;
        if(data < compressed_min) data = compressed_min;
        
        float ratio = (data - compressed_min) / (compressed_max - compressed_min);
        // 使用90%的区域高度，提高波形占比
        u8 y = area->y_max - (u8)(ratio * (area->height * 0.9f) + area->height * 0.05f);
        
        return y;
    }
}

// 更新波形 - 单通道全屏显示函数（优化版）
void Wave_Update(MPU6050_t *data)
{
    uint16_t i;
    float new_data;
    float min_val, max_val;
    float smoothed_data;
    u8 new_y[WAVE_POINTS];

    // 根据通道选择数据和范围（调整范围以控制波形占比）
    switch(current_channel)
    {
        case WAVE_AX:
            new_data = data->Ax;
            min_val = -4.0; max_val = 4.0;  // 波形占据约75%区域
            break;
        case WAVE_AY:
            new_data = data->Ay;
            min_val = -4.0; max_val = 4.0;  // 波形占据约75%区域
            break;
        case WAVE_AZ:
            new_data = data->Az;
            min_val = -4.0; max_val = 4.0;  // 波形占据约75%区域
            break;
        case WAVE_GX:
            new_data = data->Gx;
            min_val = -500.0; max_val = 500.0;  // 波形占据约75%区域
            break;
        case WAVE_GY:
            new_data = data->Gy;
            min_val = -500.0; max_val = 500.0;  // 波形占据约75%区域
            break;
        case WAVE_GZ:
            new_data = data->Gz;
            min_val = -500.0; max_val = 500.0;  // 波形占据约75%区域
            break;
        default:
            return;
    }

    // 应用移动平均滤波，平滑数据减少尖刺
    // 使用当前值和最近几个历史值的加权平均
    if(WAVE_POINTS >= 4)
    {
        // 加强滤波效果，使用更多历史数据
        smoothed_data = (new_data * 4.0f +
                        wave_buf[WAVE_POINTS - 1] * 3.0f +
                        wave_buf[WAVE_POINTS - 2] * 2.0f +
                        wave_buf[WAVE_POINTS - 3] * 1.0f) / 10.0f;
    }
    else
    {
        smoothed_data = new_data;
    }

    // 保存上一个数据点用于插值
    float last_data = wave_buf[WAVE_POINTS - 1];

    // 数组左移WAVE_STEP个位置，加快波形滚动速度
    for(i = 0; i < WAVE_POINTS - WAVE_STEP; i++)
    {
        wave_buf[i] = wave_buf[i + WAVE_STEP];
    }

    // 使用线性插值填充末尾WAVE_STEP个位置，使波形更加光滑
    // 在last_data和smoothed_data之间进行线性插值
    for(i = 0; i < WAVE_STEP; i++)
    {
        float ratio = (float)(i + 1) / (float)(WAVE_STEP + 1);
        wave_buf[WAVE_POINTS - WAVE_STEP + i] = last_data + (smoothed_data - last_data) * ratio;
    }

    // 计算新的Y坐标
    for(i = 0; i < WAVE_POINTS; i++)
    {
        new_y[i] = DataToY(wave_buf[i], min_val, max_val);
    }

    // 对Y坐标进行平滑处理，消除锯齿效果
    // 使用简单的3点平均平滑
    u8 smoothed_y[WAVE_POINTS];
    smoothed_y[0] = new_y[0];  // 第一个点保持不变
    for(i = 1; i < WAVE_POINTS - 1; i++)
    {
        // 使用相邻3个点的平均值
        smoothed_y[i] = (new_y[i-1] + new_y[i] * 2 + new_y[i+1]) / 4;
    }
    smoothed_y[WAVE_POINTS - 1] = new_y[WAVE_POINTS - 1];  // 最后一个点保持不变

    // 使用平滑后的Y坐标
    for(i = 0; i < WAVE_POINTS; i++)
    {
        new_y[i] = smoothed_y[i];
    }

    // 擦除旧线，画新线
    for(i = 0; i < WAVE_POINTS - 1; i++)
    {
        u16 x1 = WAVE_X_MIN + i;
        u16 x2 = WAVE_X_MIN + i + 1;

        // 擦除旧线段（白色）
        if(!first_draw)
        {
            LCD_DrawLine2(last_y[i], x1, last_y[i + 1], x2, White);
        }

        // 画新线段（黑色）
        LCD_DrawLine2(new_y[i], x1, new_y[i + 1], x2, Black);
    }

    // 保存当前Y坐标
    for(i = 0; i < WAVE_POINTS; i++)
    {
        last_y[i] = new_y[i];
    }

    first_draw = 0;

    // 绘制数据=0位置的绿色参考线
    u8 zero_y = DataToY(0.0, min_val, max_val);
    for(i = 0; i < WAVE_POINTS - 1; i++)
    {
        u16 x = WAVE_X_MIN + i;
        LCD_DrawPoint(zero_y, x, Red);
    }

    // 不再显示"Wave:Ax"，数据显示已在main.c中的Line1处理
}

// 更新所有通道波形
void Wave_UpdateAll(MPU6050_t *data)
{
    uint16_t i, ch;
    float new_data[6];
    float min_val[6], max_val[6];
    u8 new_y[6][WAVE_POINTS_PER_AREA];
    float smoothed_data[6];
    
    // 设置六个通道的数据和范围
    new_data[WAVE_AX] = data->Ax;
    new_data[WAVE_AY] = data->Ay;
    new_data[WAVE_AZ] = data->Az;
    new_data[WAVE_GX] = data->Gx;
    new_data[WAVE_GY] = data->Gy;
    new_data[WAVE_GZ] = data->Gz;
    
    // 加速度计范围
    min_val[WAVE_AX] = min_val[WAVE_AY] = min_val[WAVE_AZ] = -1.0;
    max_val[WAVE_AX] = max_val[WAVE_AY] = max_val[WAVE_AZ] = 1.0;
    
    // 陀螺仪范围
    min_val[WAVE_GX] = min_val[WAVE_GY] = min_val[WAVE_GZ] = -125.0;
    max_val[WAVE_GX] = max_val[WAVE_GY] = max_val[WAVE_GZ] = 125.0;
    
    // 对每个通道进行处理
    for(ch = 0; ch < 6; ch++)
    {
        // 应用增强的移动平均滤波，使用更多历史数据平滑波形
        if(WAVE_POINTS_PER_AREA >= 4)
        {
            smoothed_data[ch] = (new_data[ch] * 4.0f +
                                wave_buf_all[ch][WAVE_POINTS_PER_AREA - 1] * 3.0f +
                                wave_buf_all[ch][WAVE_POINTS_PER_AREA - 2] * 2.0f +
                                wave_buf_all[ch][WAVE_POINTS_PER_AREA - 3] * 1.0f) / 10.0f;
        }
        else
        {
            smoothed_data[ch] = new_data[ch];
        }

        // 保存上一个数据点用于线性插值
        float last_data = wave_buf_all[ch][WAVE_POINTS_PER_AREA - 1];

        // 数组左移WAVE_STEP_ALL个位置，加快波形滚动速度
        for(i = 0; i < WAVE_POINTS_PER_AREA - WAVE_STEP_ALL; i++)
        {
            wave_buf_all[ch][i] = wave_buf_all[ch][i + WAVE_STEP_ALL];
        }

        // 使用线性插值填充末尾WAVE_STEP_ALL个位置，使波形光滑过渡
        for(i = 0; i < WAVE_STEP_ALL; i++)
        {
            float ratio = (float)(i + 1) / (float)(WAVE_STEP_ALL + 1);
            wave_buf_all[ch][WAVE_POINTS_PER_AREA - WAVE_STEP_ALL + i] =
                last_data + (smoothed_data[ch] - last_data) * ratio;
        }

        // 计算新的Y坐标
        for(i = 0; i < WAVE_POINTS_PER_AREA; i++)
        {
            new_y[ch][i] = DataToYArea(wave_buf_all[ch][i], min_val[ch], max_val[ch], &wave_areas[ch]);
        }

        // 对Y坐标进行平滑处理，消除锯齿效果
        u8 smoothed_y[WAVE_POINTS_PER_AREA];
        smoothed_y[0] = new_y[ch][0];
        for(i = 1; i < WAVE_POINTS_PER_AREA - 1; i++)
        {
            smoothed_y[i] = (new_y[ch][i-1] + new_y[ch][i] * 2 + new_y[ch][i+1]) / 4;
        }
        smoothed_y[WAVE_POINTS_PER_AREA - 1] = new_y[ch][WAVE_POINTS_PER_AREA - 1];

        // 使用平滑后的Y坐标
        for(i = 0; i < WAVE_POINTS_PER_AREA; i++)
        {
            new_y[ch][i] = smoothed_y[i];
        }
        
        // 对于第一次绘制，不需要擦除
        if(first_draw_all[ch])
        {
            // 首次绘制，直接画线
            for(i = 0; i < WAVE_POINTS_PER_AREA - 1; i++)
            {
                u16 x1 = wave_areas[ch].x_min + i;
                u16 x2 = wave_areas[ch].x_min + i + 1;
                LCD_DrawLine2(new_y[ch][i], x1, new_y[ch][i + 1], x2, Black);
            }
        }
        else
        {
            // 使用逐像素擦除方式替代LCD_Fill函数
            // 擦除旧线
            for(i = 0; i < WAVE_POINTS_PER_AREA - 1; i++)
            {
                u16 x1 = wave_areas[ch].x_min + i;
                u16 x2 = wave_areas[ch].x_min + i + 1;
                
                // 擦除旧线段（白色）
                LCD_DrawLine2(last_y_all[ch][i], x1, last_y_all[ch][i + 1], x2, White);
            }
            
            // 画新线
            for(i = 0; i < WAVE_POINTS_PER_AREA - 1; i++)
            {
                u16 x1 = wave_areas[ch].x_min + i;
                u16 x2 = wave_areas[ch].x_min + i + 1;
                
                // 画新线段（黑色）
                LCD_DrawLine2(new_y[ch][i], x1, new_y[ch][i + 1], x2, Black);
            }
        }
        
        // 保存当前Y坐标
        for(i = 0; i < WAVE_POINTS_PER_AREA; i++)
        {
            last_y_all[ch][i] = new_y[ch][i];
        }

        first_draw_all[ch] = 0;
    }
}

// 波形切换函数
void Switch_Wave_Channel(void)
{
    uint8_t ch = Wave_GetChannel();
    ch++;
    if(ch > WAVE_GZ) ch = WAVE_AX;
    Wave_SetChannel(ch);
    LCD_Clear(White);
}






