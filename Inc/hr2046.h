#pragma once
void HR2046_Init(void);
int HR2046_Step(void);
// +/-1 changes page. Values >=2 identify a released output button.
#define TOUCH_OUTPUT 2
int lcdTouchTarget(int x, int y);
