#pragma once
void HR2046_Init(void);
int HR2046_Step(void);
// +/-1 changes page. Values >=2 identify a released output button.
#define TOUCH_OUTPUT 2
int lcdTouchTarget(int x, int y);
#define TOUCH_PK 200
#define TOUCH_TIMER 220
#define TOUCH_THERM 240
#define TOUCH_PK_HOLD 260
#define TOUCH_CAL_START 300
#define TOUCH_CAL_POINT 301
int touchCanCalibrate(void);
void touchMap(int *x,int *y);
#define TOUCH_PWM 280
void lcdPwmSlide(int i,int x,int phase);
#define TOUCH_FAV 150
